#pragma once

#include <QObject>
#include <QQmlEngine>
#include <QString>

class QNetworkAccessManager;
class QNetworkReply;

// Отправка списка на сервер: POST, JSON-массив
// [ { "barcode": "...", "quantity": 1, "comment": "..." }, ... ]
// Для https на Android нужен OpenSSL, см. android/README.md
class HttpSender : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON

    // Идёт запрос - кнопку "Отправить" на это время блокируем.
    Q_PROPERTY(bool busy READ busy NOTIFY busyChanged FINAL)
    // Ответ сервера или текст ошибки последнего запроса.
    Q_PROPERTY(QString lastResponse READ lastResponse NOTIFY lastResponseChanged FINAL)
    // Можно ли отправлять: есть адрес и есть что отправлять.
    Q_PROPERTY(bool canSend READ canSend NOTIFY canSendChanged FINAL)

public:
    static HttpSender *instance();
    static HttpSender *create(QQmlEngine *, QJSEngine *);

    bool busy() const;
    QString lastResponse() const;
    bool canSend() const;

    // Отправить текущий список.
    Q_INVOKABLE void send();
    // JSON, который уйдёт на сервер - для отладки и ручной проверки формата.
    Q_INVOKABLE QString previewJson() const;

    // Список в виде JSON-массива [{barcode, quantity, comment}]. Тот же формат
    // пишет FileExporter в файл .json - чтобы он был один на всё приложение.
    static QByteArray buildPayload(bool indented = false);

Q_SIGNALS:
    void busyChanged();
    void lastResponseChanged();
    void canSendChanged();
    void finished(bool ok, const QString &message);

private:
    explicit HttpSender(QObject *parent = nullptr);

    void setBusy(bool busy);
    void setLastResponse(const QString &response);
    void onReplyFinished(QNetworkReply *reply);

    static QByteArray basicAuth(const QString &login, const QString &password);

    QNetworkAccessManager *m_network = nullptr;
    bool m_busy = false;
    QString m_lastResponse;
};
