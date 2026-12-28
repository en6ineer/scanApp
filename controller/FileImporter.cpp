#include "FileImporter.h"

#include "AppSettings.h"
#include "FileExporter.h"

#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSet>
#include <QUrl>
#include <QVariantMap>
#include <algorithm>

#ifdef Q_OS_ANDROID
#include <QCoreApplication>
#include <QJniEnvironment>
#include <QJniObject>
#endif

namespace {
constexpr auto kFileStoreClass = "ru/qtscan/FileStore";
// Больше - это точно не наш список, а память у ТСД небольшая.
constexpr qint64 kMaxFileSize = 32 * 1024 * 1024;

QVariantMap fileEntry(const QString &name, const QString &uri, qint64 modifiedMs, qint64 size)
{
    return {
        {QStringLiteral("name"),     name},
        {QStringLiteral("uri"),      uri},
        {QStringLiteral("modified"), QDateTime::fromMSecsSinceEpoch(modifiedMs)},
        {QStringLiteral("size"),     size}
    };
}
}  // namespace

FileImporter *FileImporter::instance()
{
    static FileImporter importer;
    return &importer;
}

FileImporter *FileImporter::create(QQmlEngine *, QJSEngine *)
{
    FileImporter *importer = instance();
    QJSEngine::setObjectOwnership(importer, QJSEngine::CppOwnership);
    return importer;
}

FileImporter::FileImporter(QObject *parent)
    : QObject(parent)
{
}

QVariantList FileImporter::files() const
{
    return m_files;
}

bool FileImporter::isOurFile(const QString &name)
{
    return name.endsWith(QLatin1String(".csv"), Qt::CaseInsensitive)
           || name.endsWith(QLatin1String(".json"), Qt::CaseInsensitive);
}

// Список файлов

void FileImporter::refresh()
{
    QVariantList found;
    const QString folder = AppSettings::instance()->exportFolder();

    if (folder.startsWith(QLatin1String("content://"))) {
#ifdef Q_OS_ANDROID
        const QJniObject listing = QJniObject::callStaticObjectMethod(
            kFileStoreClass, "list",
            "(Landroid/content/Context;Ljava/lang/String;)Ljava/lang/String;",
            QNativeInterface::QAndroidApplication::context().object(),
            QJniObject::fromString(folder).object<jstring>());
        QJniEnvironment().checkAndClearExceptions();

        const QStringList lines = listing.isValid() ? listing.toString().split(QLatin1Char('\n'), Qt::SkipEmptyParts)
                                                    : QStringList();
        for (const QString &line : lines) {
            const QStringList parts = line.split(QLatin1Char('\t'));
            if (parts.size() < 4 || !isOurFile(parts.at(0)))
                continue;
            found << fileEntry(parts.at(0), parts.at(1), parts.at(2).toLongLong(), parts.at(3).toLongLong());
        }
#endif
    } else {
        // Обычные папки: выбранная или все автоматические.
        QStringList dirs;
        if (!folder.isEmpty())
            dirs << (QUrl(folder).isLocalFile() ? QUrl(folder).toLocalFile() : folder);
        else
            dirs = FileExporter::candidateDirs();

        QSet<QString> seen;
        for (const QString &dir : dirs) {
            const QFileInfoList entries = QDir(dir).entryInfoList(QDir::Files | QDir::Readable);
            for (const QFileInfo &info : entries) {
                if (!isOurFile(info.fileName()) || seen.contains(info.canonicalFilePath()))
                    continue;
                seen.insert(info.canonicalFilePath());
                found << fileEntry(info.fileName(),
                                   QUrl::fromLocalFile(info.absoluteFilePath()).toString(),
                                   info.lastModified().toMSecsSinceEpoch(),
                                   info.size());
            }
        }
    }

    // Новые сверху - обычно открывают последний сохранённый.
    std::sort(found.begin(), found.end(), [](const QVariant &a, const QVariant &b) {
        return a.toMap().value(QStringLiteral("modified")).toDateTime()
               > b.toMap().value(QStringLiteral("modified")).toDateTime();
    });

    m_files = found;
    Q_EMIT filesChanged();
}

// Загрузка

QByteArray FileImporter::readFile(const QString &uri)
{
    if (uri.startsWith(QLatin1String("content://"))) {
#ifdef Q_OS_ANDROID
        QJniEnvironment env;
        const QJniObject result = QJniObject::callStaticObjectMethod(
            kFileStoreClass, "read",
            "(Landroid/content/Context;Ljava/lang/String;)[B",
            QNativeInterface::QAndroidApplication::context().object(),
            QJniObject::fromString(uri).object<jstring>());
        env.checkAndClearExceptions();
        if (!result.isValid())
            return {};

        const auto array = result.object<jbyteArray>();
        const jsize size = env->GetArrayLength(array);
        if (size > kMaxFileSize)
            return {};
        QByteArray data(size, Qt::Uninitialized);
        env->GetByteArrayRegion(array, 0, size, reinterpret_cast<jbyte *>(data.data()));
        return data;
#else
        return {};
#endif
    }

    QFile file(QUrl(uri).isLocalFile() ? QUrl(uri).toLocalFile() : uri);
    if (file.size() > kMaxFileSize || !file.open(QIODevice::ReadOnly))
        return {};
    return file.readAll();
}

bool FileImporter::load(const QString &uri, const QString &name)
{
    const QByteArray data = readFile(uri);
    if (data.isEmpty()) {
        Q_EMIT finished(false, tr("Не удалось прочитать файл %1").arg(name));
        return false;
    }

    bool ok = false;
    const bool json = name.endsWith(QLatin1String(".json"), Qt::CaseInsensitive);
    const QVector<ScanStore::Item> items = json ? parseJson(data, &ok) : parseCsv(data, &ok);

    if (!ok) {
        Q_EMIT finished(false, tr("Файл %1 не похож на список штрихкодов").arg(name));
        return false;
    }
    if (items.isEmpty()) {
        Q_EMIT finished(false, tr("В файле %1 нет ни одного штрихкода").arg(name));
        return false;
    }

    ScanStore *store = ScanStore::instance();
    store->replaceAll(items);
    store->setFile(name, uri);  // "Сохранить" теперь перезапишет этот файл
    Q_EMIT finished(true, tr("Открыт %1: позиций %2").arg(name).arg(store->count()));
    return true;
}

QVector<ScanStore::Item> FileImporter::parseJson(const QByteArray &data, bool *ok)
{
    QVector<ScanStore::Item> items;
    QJsonParseError error;
    const QJsonDocument doc = QJsonDocument::fromJson(data, &error);
    *ok = error.error == QJsonParseError::NoError && doc.isArray();
    if (!*ok)
        return items;

    for (const QJsonValue &value : doc.array()) {
        const QJsonObject object = value.toObject();
        ScanStore::Item item;
        // Мы пишем код строкой; числом его могла записать чужая программа.
        const QJsonValue code = object.value(QStringLiteral("barcode"));
        item.code = code.isString() ? code.toString() : code.toVariant().toString();
        const QJsonValue qty = object.value(QStringLiteral("quantity"));
        item.qty = qty.isUndefined() ? 1 : qty.toVariant().toInt();
        item.comment = object.value(QStringLiteral("comment")).toString();
        items << item;
    }
    return items;
}

QList<QStringList> FileImporter::splitCsv(const QString &text, QChar separator)
{
    QList<QStringList> rows;
    QStringList row;
    QString field;
    bool quoted = false;

    for (int i = 0; i < text.size(); ++i) {
        const QChar ch = text.at(i);
        if (quoted) {
            if (ch == QLatin1Char('"')) {
                if (i + 1 < text.size() && text.at(i + 1) == QLatin1Char('"')) {
                    field += QLatin1Char('"');  // "" внутри кавычек — это одна "
                    ++i;
                } else {
                    quoted = false;
                }
            } else {
                field += ch;
            }
        } else if (ch == QLatin1Char('"') && field.isEmpty()) {
            quoted = true;
        } else if (ch == separator) {
            row << field;
            field.clear();
        } else if (ch == QLatin1Char('\r')) {
            // \r\n - конец строки отработает на \n
        } else if (ch == QLatin1Char('\n')) {
            row << field;
            field.clear();
            rows << row;
            row.clear();
        } else {
            field += ch;
        }
    }
    if (!field.isEmpty() || !row.isEmpty()) {
        row << field;
        rows << row;
    }
    return rows;
}

QVector<ScanStore::Item> FileImporter::parseCsv(const QByteArray &data, bool *ok)
{
    QVector<ScanStore::Item> items;
    QString text = QString::fromUtf8(data);
    if (text.startsWith(QChar(0xFEFF)))
        text.remove(0, 1);

    // Разделитель - по первой строке: какой из двух в ней встречается.
    const QString firstLine = text.left(text.indexOf(QLatin1Char('\n')));
    const QChar separator = firstLine.contains(QLatin1Char(';')) || !firstLine.contains(QLatin1Char(','))
                                ? QLatin1Char(';') : QLatin1Char(',');

    QList<QStringList> rows = splitCsv(text, separator);
    if (rows.isEmpty()) {
        *ok = false;
        return items;
    }

    // Колонки ищем по заголовку; без нашего заголовка - это не наш файл.
    const QStringList header = rows.takeFirst();
    int codeCol = -1, qtyCol = -1, commentCol = -1;
    for (int i = 0; i < header.size(); ++i) {
        const QString title = header.at(i).trimmed();
        if (title.compare(QStringLiteral("Штрихкод"), Qt::CaseInsensitive) == 0)
            codeCol = i;
        else if (title.compare(QStringLiteral("Количество"), Qt::CaseInsensitive) == 0)
            qtyCol = i;
        else if (title.compare(QStringLiteral("Комментарий"), Qt::CaseInsensitive) == 0)
            commentCol = i;
    }
    *ok = codeCol >= 0;
    if (!*ok)
        return items;

    for (const QStringList &row : std::as_const(rows)) {
        if (codeCol >= row.size())
            continue;  // пустая строка в конце файла и т.п.
        ScanStore::Item item;
        item.code = row.at(codeCol);
        if (qtyCol >= 0 && qtyCol < row.size()) {
            bool numberOk = false;
            const int qty = row.at(qtyCol).trimmed().toInt(&numberOk);
            item.qty = numberOk ? qty : 1;
        }
        if (commentCol >= 0 && commentCol < row.size())
            item.comment = row.at(commentCol);
        items << item;
    }
    return items;
}
