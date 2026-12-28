#pragma once

#include <QObject>
#include <QQmlEngine>
#include <QString>

// CONTROLLER. Приём штрихкодов от службы сканирования ТСД через broadcast.
//
// Как это работает на устройстве: в штатной утилите сканера (на Mertech MovFast
// это "Barcode Utility") режим вывода данных ставится в "Output to broadcast".
// После этого по нажатию аппаратной кнопки сканирования служба рассылает
// системное сообщение со считанным кодом, а приложение его принимает -
// никаких своих горячих клавиш и буфера обмена не нужно.
//
// Java-часть: android/src/ru/qtscan/ScanReceiver.java (сам BroadcastReceiver).
// Здесь - регистрация нативного метода, запуск/остановка приёмника и перенос
// кода из потока Android в поток Qt.
//
// На не-Android платформах available() == false, всё остальное - пустышки,
// чтобы десктопная сборка собиралась и работала.
class ScanBroadcast : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON

    // Приёмник зарегистрирован и ждёт коды.
    Q_PROPERTY(bool listening READ listening NOTIFY listeningChanged FINAL)
    // Поддерживается ли вообще (false на десктопе).
    Q_PROPERTY(bool available READ available CONSTANT FINAL)

    // Диагностика: что именно приехало последним. Видно на странице настроек,
    // по этим полям подбирается правильный ключ на незнакомой модели ТСД.
    Q_PROPERTY(QString lastCode READ lastCode NOTIFY lastReceiveChanged FINAL)
    Q_PROPERTY(QString lastAction READ lastAction NOTIFY lastReceiveChanged FINAL)
    Q_PROPERTY(QString lastKey READ lastKey NOTIFY lastReceiveChanged FINAL)
    Q_PROPERTY(int receivedCount READ receivedCount NOTIFY lastReceiveChanged FINAL)

public:
    static ScanBroadcast *instance();
    static ScanBroadcast *create(QQmlEngine *, QJSEngine *);

    bool listening() const;
    bool available() const;

    QString lastCode() const;
    QString lastAction() const;
    QString lastKey() const;
    int receivedCount() const;

    // Перечитать имена из настроек и перезапустить приёмник.
    // Зовётся при старте и после правки настроек.
    Q_INVOKABLE void restart();
    Q_INVOKABLE void stop();

    // Вызывается из JNI (поток Android) - внутри перебрасывает в поток Qt.
    void deliverFromJava(const QString &code, const QString &action, const QString &key);

Q_SIGNALS:
    void listeningChanged();
    void lastReceiveChanged();
    // Пришёл код. Слушает view/AppShell.qml -> ScanController.submit().
    void barcodeReceived(const QString &code);

private:
    explicit ScanBroadcast(QObject *parent = nullptr);

    void start();

    bool m_listening = false;
    QString m_lastCode;
    QString m_lastAction;
    QString m_lastKey;
    int m_receivedCount = 0;
};
