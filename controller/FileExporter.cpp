#include "FileExporter.h"

#include "AppSettings.h"
#include "HttpSender.h"
#include "ScanStore.h"

#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QQmlEngine>
#include <QStandardPaths>

#ifdef Q_OS_ANDROID
#include <QCoreApplication>
#include <QJniEnvironment>
#include <QJniObject>
#endif

namespace {
constexpr auto kFileStoreClass = "ru/qtscan/FileStore";

bool isContentUri(const QString &folder)
{
    return folder.startsWith(QLatin1String("content://"));
}
}  // namespace

FileExporter *FileExporter::instance()
{
    static FileExporter exporter;
    return &exporter;
}

FileExporter *FileExporter::create(QQmlEngine *, QJSEngine *)
{
    FileExporter *exporter = instance();
    QJSEngine::setObjectOwnership(exporter, QJSEngine::CppOwnership);
    return exporter;
}

FileExporter::FileExporter(QObject *parent)
    : QObject(parent)
{
    const AppSettings *settings = AppSettings::instance();
    connect(settings, &AppSettings::exportFolderChanged, this, &FileExporter::folderChanged);
    connect(settings, &AppSettings::exportFormatChanged, this, &FileExporter::sampleFileNameChanged);
    connect(settings, &AppSettings::fileNamePrefixChanged, this, &FileExporter::sampleFileNameChanged);
}

QString FileExporter::lastPath() const
{
    return m_lastPath;
}

QString FileExporter::folderLabel() const
{
    const QString folder = AppSettings::instance()->exportFolder();
    if (folder.isEmpty())
        return tr("Автоматически: «Загрузки» или папка приложения");
    return describeFolder(folder);
}

bool FileExporter::hasCustomFolder() const
{
    return !AppSettings::instance()->exportFolder().isEmpty();
}

QString FileExporter::sampleFileName() const
{
    return fileNameAt(QDateTime::currentDateTime());
}

QString FileExporter::fileNameAt(const QDateTime &moment) const
{
    const AppSettings *settings = AppSettings::instance();
    const QString stamp = moment.toString(QStringLiteral("yyyy-MM-dd_HH-mm-ss"));
    return QStringLiteral("%1 - %2.%3").arg(settings->fileNamePrefix(), stamp, settings->exportFormat());
}

// Выбор папки

void FileExporter::setFolder(const QUrl &url)
{
    if (url.isEmpty())
        return;

    const QString folder = url.toString();
#ifdef Q_OS_ANDROID
    if (isContentUri(folder)) {
        // Без этого право на папку пропадёт после перезапуска приложения.
        QJniObject::callStaticMethod<jboolean>(
            kFileStoreClass, "persist",
            "(Landroid/content/Context;Ljava/lang/String;)Z",
            QNativeInterface::QAndroidApplication::context().object(),
            QJniObject::fromString(folder).object<jstring>());
    }
#endif
    AppSettings::instance()->setExportFolder(folder);
}

void FileExporter::resetFolder()
{
    AppSettings::instance()->setExportFolder(QString());
}

QString FileExporter::describeFolder(const QString &folder)
{
    const QUrl url(folder);
    if (url.isLocalFile())
        return QDir::toNativeSeparators(url.toLocalFile());

    if (!isContentUri(folder))
        return folder;

    // Адрес от системного диалога: .../tree/<том>:<путь>, где ':' и '/'
    // закодированы. Раскодируем всё сразу.
    const QString path = QUrl::fromPercentEncoding(url.path(QUrl::FullyEncoded).toUtf8());
    const int treeAt = path.indexOf(QLatin1String("/tree/"));
    if (treeAt < 0)
        return path;

    const QString id = path.mid(treeAt + 6);
    const int colon = id.indexOf(QLatin1Char(':'));
    if (colon < 0) {
        // Не "внешняя память", а другой провайдер (например, "Загрузки").
        return id == QLatin1String("downloads") ? tr("Загрузки") : id;
    }

    const QString volume = id.left(colon);
    const QString relative = id.mid(colon + 1);
    QString root;
    if (volume == QLatin1String("primary"))
        root = tr("Память устройства");
    else if (volume == QLatin1String("raw"))
        return relative;  // уже полный путь
    else
        root = tr("Карта памяти (%1)").arg(volume);

    return relative.isEmpty() ? root : root + QLatin1Char('/') + relative;
}

// Сохранение

QStringList FileExporter::candidateDirs()
{
    QStringList dirs;
    // 1. Системные "Загрузки" - оператор заберёт файл кабелем или файловым
    //    менеджером. На Android 11+ без прав сюда писать не дадут.
    dirs << QStandardPaths::writableLocation(QStandardPaths::DownloadLocation);
#ifdef Q_OS_ANDROID
    dirs << QStringLiteral("/storage/emulated/0/Download");
#endif
    // 2. "Документы".
    dirs << QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation);
    // 3. Личная папка приложения - доступна всегда, прав не требует.
    dirs << QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);

    dirs.removeAll(QString());
    dirs.removeDuplicates();
    return dirs;
}

QString FileExporter::escape(const QString &value, const QString &separator)
{
    QString out = value;
    const bool needsQuotes = out.contains(separator) || out.contains(QLatin1Char('"'))
                             || out.contains(QLatin1Char('\n')) || out.contains(QLatin1Char('\r'));
    if (!needsQuotes)
        return out;

    out.replace(QLatin1Char('"'), QLatin1String("\"\""));
    return QLatin1Char('"') + out + QLatin1Char('"');
}

QByteArray FileExporter::buildCsv() const
{
    const AppSettings *settings = AppSettings::instance();
    const QString separator = settings->csvSeparator();
    const bool withQty = settings->qtyColumnEnabled();
    const QString eol = QStringLiteral("\r\n");

    // Заголовок. Нарочно не через tr(): формат файла читает 1С, он не должен
    // меняться вместе с языком интерфейса.
    QString text = QStringLiteral("Штрихкод");
    if (withQty)
        text += separator + QStringLiteral("Количество");
    text += separator + QStringLiteral("Комментарий") + eol;

    // Строки - в том же порядке, что на экране.
    for (const ScanStore::Item &item : ScanStore::instance()->rows()) {
        text += escape(item.code, separator);
        if (withQty)
            text += separator + QString::number(item.qty);
        text += separator + escape(item.comment, separator) + eol;
    }

    // BOM - без него Excel не поймёт кириллицу.
    return QByteArrayLiteral("\xEF\xBB\xBF") + text.toUtf8();
}

bool FileExporter::writeLocal(const QString &path, const QByteArray &data)
{
    QFile file(path);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate))
        return false;
    const bool ok = file.write(data) == data.size();
    file.close();
    if (!ok)
        file.remove();  // не оставляем обрезанный файл
    return ok;
}

QByteArray FileExporter::buildData(bool json) const
{
    return json ? HttpSender::buildPayload(true) : buildCsv();
}

FileExporter::Written FileExporter::writeToAutoFolder(const QString &name, const QByteArray &data)
{
    for (const QString &dir : candidateDirs()) {
        QDir().mkpath(dir);
        const QString path = dir + QLatin1Char('/') + name;
        if (writeLocal(path, data))
            return {QDir::toNativeSeparators(path), QUrl::fromLocalFile(path).toString()};
    }
    return {};
}

FileExporter::Written FileExporter::writeToChosenFolder(const QString &name, const QString &mime,
                                                        const QByteArray &data) const
{
    const QString folder = AppSettings::instance()->exportFolder();

    if (isContentUri(folder)) {
#ifdef Q_OS_ANDROID
        QJniEnvironment env;
        jbyteArray bytes = env->NewByteArray(static_cast<jsize>(data.size()));
        env->SetByteArrayRegion(bytes, 0, static_cast<jsize>(data.size()),
                                reinterpret_cast<const jbyte *>(data.constData()));

        const QJniObject created = QJniObject::callStaticObjectMethod(
            kFileStoreClass, "write",
            "(Landroid/content/Context;Ljava/lang/String;Ljava/lang/String;Ljava/lang/String;[B)Ljava/lang/String;",
            QNativeInterface::QAndroidApplication::context().object(),
            QJniObject::fromString(folder).object<jstring>(),
            QJniObject::fromString(name).object<jstring>(),
            QJniObject::fromString(mime).object<jstring>(),
            bytes);

        env->DeleteLocalRef(bytes);
        env.checkAndClearExceptions();

        if (!created.isValid() || created.toString().isEmpty())
            return {};
        return {describeFolder(folder) + QLatin1Char('/') + name, created.toString()};
#else
        Q_UNUSED(name) Q_UNUSED(mime) Q_UNUSED(data)
        return {};
#endif
    }

    const QString dir = QUrl(folder).isLocalFile() ? QUrl(folder).toLocalFile() : folder;
    const QString path = dir + QLatin1Char('/') + name;
    if (!writeLocal(path, data))
        return {};
    return {QDir::toNativeSeparators(path), QUrl::fromLocalFile(path).toString()};
}

bool FileExporter::overwrite(const QString &uri, const QByteArray &data)
{
    if (isContentUri(uri)) {
#ifdef Q_OS_ANDROID
        QJniEnvironment env;
        jbyteArray bytes = env->NewByteArray(static_cast<jsize>(data.size()));
        env->SetByteArrayRegion(bytes, 0, static_cast<jsize>(data.size()),
                                reinterpret_cast<const jbyte *>(data.constData()));

        const jboolean ok = QJniObject::callStaticMethod<jboolean>(
            kFileStoreClass, "overwrite",
            "(Landroid/content/Context;Ljava/lang/String;[B)Z",
            QNativeInterface::QAndroidApplication::context().object(),
            QJniObject::fromString(uri).object<jstring>(),
            bytes);

        env->DeleteLocalRef(bytes);
        env.checkAndClearExceptions();
        return ok;
#else
        return false;
#endif
    }

    const QString path = QUrl(uri).isLocalFile() ? QUrl(uri).toLocalFile() : uri;
    // Перезаписываем только существующий файл: если его удалили, пусть
    // сохранится новый, а не воскресает старый в неожиданном месте.
    return QFile::exists(path) && writeLocal(path, data);
}

QString FileExporter::exportNow()
{
    ScanStore *store = ScanStore::instance();
    if (store->rows().isEmpty()) {
        Q_EMIT finished(false, tr("Список пуст — сохранять нечего"), QString());
        return {};
    }
    if (store->saved()) {
        Q_EMIT finished(true, tr("Список уже сохранён: %1").arg(store->fileName()), m_lastPath);
        return m_lastPath;
    }

    // Список привязан к файлу - перезаписываем его
    QString note;
    if (!store->fileUri().isEmpty()) {
        const QString name = store->fileName();
        // Формат - по самому файлу, а не по настройке: файл не должен менять
        // содержимое на чужой формат под старым расширением.
        const bool json = name.endsWith(QLatin1String(".json"), Qt::CaseInsensitive);
        if (overwrite(store->fileUri(), buildData(json))) {
            const QUrl url(store->fileUri());
            m_lastPath = url.isLocalFile() ? QDir::toNativeSeparators(url.toLocalFile()) : name;
            Q_EMIT lastPathChanged();
            store->setFile(name, store->fileUri());
            Q_EMIT finished(true, tr("Файл перезаписан: %1").arg(name), m_lastPath);
            return m_lastPath;
        }
        note = tr("Прежний файл «%1» недоступен — сохранён новый. ").arg(name);
    }

    // Новый список - новый файл
    const AppSettings *settings = AppSettings::instance();
    const bool json = settings->exportFormat() == QLatin1String("json");
    const QByteArray data = buildData(json);
    const QString mime = json ? QStringLiteral("application/json") : QStringLiteral("text/csv");
    const QString name = fileNameAt(QDateTime::currentDateTime());

    Written written;
    bool fellBack = false;
    if (!settings->exportFolder().isEmpty()) {
        written = writeToChosenFolder(name, mime, data);
        fellBack = !written.isValid();
    }
    if (!written.isValid())
        written = writeToAutoFolder(name, data);

    if (!written.isValid()) {
        Q_EMIT finished(false, note + tr("Не удалось создать файл: нет доступа к папке"), QString());
        return {};
    }

    m_lastPath = written.where;
    Q_EMIT lastPathChanged();
    store->setFile(name, written.uri);

    const QString message = fellBack
        ? tr("Нет доступа к выбранной папке, файл сохранён сюда: %1").arg(written.where)
        : tr("Файл сохранён: %1").arg(written.where);
    // Файл есть, но не там, где ждали, - показываем как предупреждение.
    Q_EMIT finished(!fellBack && note.isEmpty(), note + message, written.where);
    return written.where;
}
