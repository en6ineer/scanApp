#include "AppSettings.h"

#include <QQmlEngine>

namespace {
// Ключи в QSettings. Меняешь ключ - старая настройка у пользователя потеряется.
constexpr auto kQtyColumn      = "list/qtyColumnEnabled";
constexpr auto kAskQty         = "list/askQtyOnScan";
constexpr auto kActions        = "scan/broadcastActions";
constexpr auto kKey            = "scan/broadcastKey";

// Имена системных сообщений службы сканирования. Первое - Mertech MovFast
// (служба XCheng), дальше другие распространённые ТСД: подписка на лишнее
// ничему не мешает, зато приложение работает "из коробки" на разных моделях.
const QString kDefaultActions = QStringLiteral(
    "com.xcheng.scanner.action.BARCODE_DECODING_BROADCAST\n"   // Mertech MovFast S40/S45/S55
    "com.android.server.scannerservice.broadcast\n"            // Mertech Seuic
    "android.intent.ACTION_DECODE_DATA\n"                      // Seuic / Urovo / Chainway
    "nlscan.action.SCANNER_RESULT\n"                           // Newland
    "com.sunmi.scanner.ACTION_DATA_CODE_RECEIVED\n"            // Sunmi
    "scan.rcv.message");                                       // iData

// Ключ, под которым лежит код. У Mertech MovFast - этот.
const QString kDefaultKey = QStringLiteral("EXTRA_BARCODE_DECODING_DATA");
constexpr auto kHttpUrl        = "http/url";
constexpr auto kHttpLogin      = "http/login";
constexpr auto kHttpPassword   = "http/password";
constexpr auto kIgnoreSsl      = "http/ignoreSslErrors";
constexpr auto kClearAfterSend = "http/clearAfterSend";
constexpr auto kCsvSeparator   = "csv/separator";
constexpr auto kExportFormat   = "file/format";
constexpr auto kExportFolder   = "file/folder";
constexpr auto kFileNamePrefix = "file/namePrefix";

// Нарочно не через tr(): имя файла не должно зависеть от языка интерфейса.
const QString kDefaultPrefix = QStringLiteral("Штрихкоды");
}  // namespace

AppSettings *AppSettings::instance()
{
    static AppSettings settings;
    return &settings;
}

AppSettings *AppSettings::create(QQmlEngine *, QJSEngine *)
{
    AppSettings *settings = instance();
    QJSEngine::setObjectOwnership(settings, QJSEngine::CppOwnership);
    return settings;
}

AppSettings::AppSettings(QObject *parent)
    : QObject(parent)
{
    m_qtyColumnEnabled  = m_settings.value(kQtyColumn, m_qtyColumnEnabled).toBool();
    m_askQtyOnScan      = m_settings.value(kAskQty, m_askQtyOnScan).toBool();
    // Параметры broadcast оператору больше не показываются, поэтому всегда
    // берём заводские. Старые правки из прошлых версий стираем, иначе их
    // нечем было бы исправить.
    m_settings.remove(QLatin1String(kActions));
    m_settings.remove(QLatin1String(kKey));
    m_broadcastActions  = kDefaultActions;
    m_broadcastKey      = kDefaultKey;
    m_httpUrl           = m_settings.value(kHttpUrl).toString();
    m_httpLogin         = m_settings.value(kHttpLogin).toString();
    m_httpPassword      = m_settings.value(kHttpPassword).toString();
    m_ignoreSslErrors   = m_settings.value(kIgnoreSsl, m_ignoreSslErrors).toBool();
    m_clearAfterSend    = m_settings.value(kClearAfterSend, m_clearAfterSend).toBool();
    m_csvSeparator      = m_settings.value(kCsvSeparator, m_csvSeparator).toString();
    m_exportFormat      = m_settings.value(kExportFormat, m_exportFormat).toString();
    m_exportFolder      = m_settings.value(kExportFolder).toString();
    m_fileNamePrefix    = m_settings.value(kFileNamePrefix, kDefaultPrefix).toString();
}

// Пишем сразу: оператор может выдернуть батарею сразу после правки настройки.
void AppSettings::store(const QString &key, const QVariant &value)
{
    m_settings.setValue(key, value);
    m_settings.sync();
}

bool AppSettings::qtyColumnEnabled() const
{
    return m_qtyColumnEnabled;
}

void AppSettings::setQtyColumnEnabled(bool on)
{
    if (m_qtyColumnEnabled == on)
        return;
    m_qtyColumnEnabled = on;
    store(QLatin1String(kQtyColumn), on);
    Q_EMIT qtyColumnEnabledChanged();
}

bool AppSettings::askQtyOnScan() const
{
    return m_askQtyOnScan;
}

void AppSettings::setAskQtyOnScan(bool on)
{
    if (m_askQtyOnScan == on)
        return;
    m_askQtyOnScan = on;
    store(QLatin1String(kAskQty), on);
    Q_EMIT askQtyOnScanChanged();
}

QString AppSettings::broadcastActions() const
{
    return m_broadcastActions;
}

void AppSettings::setBroadcastActions(const QString &actions)
{
    // Пустой список означал бы "ничего не принимать" - возвращаем заводской.
    const QString value = actions.trimmed().isEmpty() ? kDefaultActions : actions.trimmed();
    if (m_broadcastActions == value)
        return;
    m_broadcastActions = value;
    store(QLatin1String(kActions), value);
    Q_EMIT broadcastChanged();
}

QString AppSettings::broadcastKey() const
{
    return m_broadcastKey;
}

void AppSettings::setBroadcastKey(const QString &key)
{
    // Ключ можно и очистить: тогда код ищется по известным именам и по всем
    // строковым полям сообщения (см. ScanReceiver.java).
    const QString value = key.trimmed();
    if (m_broadcastKey == value)
        return;
    m_broadcastKey = value;
    store(QLatin1String(kKey), value);
    Q_EMIT broadcastChanged();
}

QString AppSettings::defaultBroadcastActions() const
{
    return kDefaultActions;
}

QString AppSettings::defaultBroadcastKey() const
{
    return kDefaultKey;
}

void AppSettings::resetBroadcast()
{
    setBroadcastActions(kDefaultActions);
    setBroadcastKey(kDefaultKey);
}

QString AppSettings::httpUrl() const
{
    return m_httpUrl;
}

void AppSettings::setHttpUrl(const QString &url)
{
    if (m_httpUrl == url)
        return;
    m_httpUrl = url;
    store(QLatin1String(kHttpUrl), url);
    Q_EMIT httpUrlChanged();
}

QString AppSettings::httpLogin() const
{
    return m_httpLogin;
}

void AppSettings::setHttpLogin(const QString &login)
{
    if (m_httpLogin == login)
        return;
    m_httpLogin = login;
    store(QLatin1String(kHttpLogin), login);
    Q_EMIT httpLoginChanged();
}

QString AppSettings::httpPassword() const
{
    return m_httpPassword;
}

void AppSettings::setHttpPassword(const QString &password)
{
    if (m_httpPassword == password)
        return;
    m_httpPassword = password;
    store(QLatin1String(kHttpPassword), password);
    Q_EMIT httpPasswordChanged();
}

bool AppSettings::ignoreSslErrors() const
{
    return m_ignoreSslErrors;
}

void AppSettings::setIgnoreSslErrors(bool on)
{
    if (m_ignoreSslErrors == on)
        return;
    m_ignoreSslErrors = on;
    store(QLatin1String(kIgnoreSsl), on);
    Q_EMIT ignoreSslErrorsChanged();
}

bool AppSettings::clearAfterSend() const
{
    return m_clearAfterSend;
}

void AppSettings::setClearAfterSend(bool on)
{
    if (m_clearAfterSend == on)
        return;
    m_clearAfterSend = on;
    store(QLatin1String(kClearAfterSend), on);
    Q_EMIT clearAfterSendChanged();
}

QString AppSettings::csvSeparator() const
{
    return m_csvSeparator;
}

void AppSettings::setCsvSeparator(const QString &separator)
{
    // Пустой разделитель склеил бы все колонки в одну.
    const QString value = separator.isEmpty() ? QStringLiteral(";") : separator.left(1);
    if (m_csvSeparator == value)
        return;
    m_csvSeparator = value;
    store(QLatin1String(kCsvSeparator), value);
    Q_EMIT csvSeparatorChanged();
}

QString AppSettings::exportFormat() const
{
    return m_exportFormat;
}

void AppSettings::setExportFormat(const QString &format)
{
    const QString value = format.toLower() == QLatin1String("json") ? QStringLiteral("json")
                                                                    : QStringLiteral("csv");
    if (m_exportFormat == value)
        return;
    m_exportFormat = value;
    store(QLatin1String(kExportFormat), value);
    Q_EMIT exportFormatChanged();
}

QString AppSettings::exportFolder() const
{
    return m_exportFolder;
}

void AppSettings::setExportFolder(const QString &folder)
{
    if (m_exportFolder == folder)
        return;
    m_exportFolder = folder;
    store(QLatin1String(kExportFolder), folder);
    Q_EMIT exportFolderChanged();
}

QString AppSettings::fileNamePrefix() const
{
    return m_fileNamePrefix;
}

void AppSettings::setFileNamePrefix(const QString &prefix)
{
    // Символы, запрещённые в именах файлов, выбрасываем сразу - иначе файл
    // не создастся, а оператор не поймёт почему.
    QString value = prefix;
    static const QString forbidden = QStringLiteral("/\\:*?\"<>|");
    for (const QChar ch : forbidden)
        value.remove(ch);
    value = value.trimmed();
    if (value.isEmpty())
        value = kDefaultPrefix;

    if (m_fileNamePrefix == value) {
        // Всё равно сообщаем: поле на экране надо вернуть к очищенному виду.
        Q_EMIT fileNamePrefixChanged();
        return;
    }
    m_fileNamePrefix = value;
    store(QLatin1String(kFileNamePrefix), value);
    Q_EMIT fileNamePrefixChanged();
}

QString AppSettings::defaultFileNamePrefix() const
{
    return kDefaultPrefix;
}
