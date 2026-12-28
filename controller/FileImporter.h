#pragma once

#include <QByteArray>
#include <QObject>
#include <QQmlEngine>
#include <QString>
#include <QVariantList>

#include "ScanStore.h"

// Открытие сохранённых списков (.csv / .json) из папки сохранения.
// Выбранный файл заменяет текущий список целиком
class FileImporter : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON

    // Файлы для экрана: [{ name, uri, modified (Date), size }], новые сверху.
    Q_PROPERTY(QVariantList files READ files NOTIFY filesChanged FINAL)

public:
    static FileImporter *instance();
    static FileImporter *create(QQmlEngine *, QJSEngine *);

    QVariantList files() const;

    // Перечитать папку.
    Q_INVOKABLE void refresh();
    // Загрузить файл в список (текущий список заменяется).
    // true - получилось; подробности - в сигнале finished().
    Q_INVOKABLE bool load(const QString &uri, const QString &name);

Q_SIGNALS:
    void filesChanged();
    void finished(bool ok, const QString &message);

private:
    explicit FileImporter(QObject *parent = nullptr);

    static bool isOurFile(const QString &name);
    static QByteArray readFile(const QString &uri);
    static QVector<ScanStore::Item> parseCsv(const QByteArray &data, bool *ok);
    static QVector<ScanStore::Item> parseJson(const QByteArray &data, bool *ok);
    // Разбить CSV на строки и поля с учётом кавычек (в т.ч. переносов внутри).
    static QList<QStringList> splitCsv(const QString &text, QChar separator);

    QVariantList m_files;
};
