#pragma once

#include <QByteArray>
#include <QDateTime>
#include <QObject>
#include <QQmlEngine>
#include <QString>
#include <QStringList>
#include <QUrl>

// Сохранение списка в .csv или .json.
// Если список уже привязан к файлу, перезаписываем его, иначе создаём новый.
// Пишем в выбранную папку, а если она недоступна - в первую из candidateDirs()
class FileExporter : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON

    // Где лежит последний сохранённый файл - в читаемом виде.
    Q_PROPERTY(QString lastPath READ lastPath NOTIFY lastPathChanged FINAL)
    // Выбранная папка в читаемом виде ("Память устройства/Download/Склад").
    Q_PROPERTY(QString folderLabel READ folderLabel NOTIFY folderChanged FINAL)
    // Папка выбрана оператором (а не автоматическая).
    Q_PROPERTY(bool hasCustomFolder READ hasCustomFolder NOTIFY folderChanged FINAL)
    // Пример имени файла с текущими настройками - для подсказки в настройках.
    Q_PROPERTY(QString sampleFileName READ sampleFileName NOTIFY sampleFileNameChanged FINAL)

public:
    static FileExporter *instance();
    static FileExporter *create(QQmlEngine *, QJSEngine *);

    QString lastPath() const;
    QString folderLabel() const;
    bool hasCustomFolder() const;
    QString sampleFileName() const;

    // Сохранить список. Возвращает место сохранения или пустую строку при
    // ошибке; подробности - в сигнале finished().
    Q_INVOKABLE QString exportNow();

    // Папка из FolderDialog. На Android сразу закрепляет право записи в неё.
    Q_INVOKABLE void setFolder(const QUrl &url);
    // Вернуться к автоматическому выбору папки.
    Q_INVOKABLE void resetFolder();

    // Куда пробуем писать автоматически, по порядку предпочтения. Там же
    // FileImporter ищет файлы, если папка не выбрана.
    static QStringList candidateDirs();

Q_SIGNALS:
    void lastPathChanged();
    void folderChanged();
    void sampleFileNameChanged();
    void finished(bool ok, const QString &message, const QString &path);

private:
    explicit FileExporter(QObject *parent = nullptr);

    // Где оказался новый файл: для оператора (where) и для перезаписи (uri).
    struct Written {
        QString where;
        QString uri;
        bool isValid() const { return !uri.isEmpty(); }
    };

    QString fileNameAt(const QDateTime &moment) const;
    QByteArray buildCsv() const;
    QByteArray buildData(bool json) const;

    // Записать новый файл в выбранную оператором папку.
    Written writeToChosenFolder(const QString &name, const QString &mime, const QByteArray &data) const;
    // Записать новый файл в первую доступную из автоматических.
    static Written writeToAutoFolder(const QString &name, const QByteArray &data);
    // Перезаписать уже существующий файл (content:// или file://).
    static bool overwrite(const QString &uri, const QByteArray &data);
    static bool writeLocal(const QString &path, const QByteArray &data);

    // Экранирование по RFC 4180.
    static QString escape(const QString &value, const QString &separator);
    // content://.../tree/primary%3ADownload%2FСклад -> "Память устройства/Download/Склад".
    static QString describeFolder(const QString &folder);

    QString m_lastPath;
};
