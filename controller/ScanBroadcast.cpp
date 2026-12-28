#include "ScanBroadcast.h"

#include "AppSettings.h"

#include <QLoggingCategory>
#include <QQmlEngine>

#ifdef Q_OS_ANDROID
#include <QCoreApplication>
#include <QJniEnvironment>
#include <QJniObject>
#endif

namespace {
Q_LOGGING_CATEGORY(lcScan, "app.scan.broadcast")

constexpr auto kReceiverClass = "ru/qtscan/ScanReceiver";
}  // namespace

#ifdef Q_OS_ANDROID
// Вызывается из Java (ScanReceiver.onBarcode) в потоке Android.
static void jniOnBarcode(JNIEnv *env, jclass, jstring code, jstring action, jstring key)
{
    const auto toQString = [env](jstring value) -> QString {
        if (!value)
            return {};
        const char *utf = env->GetStringUTFChars(value, nullptr);
        const QString result = QString::fromUtf8(utf);
        env->ReleaseStringUTFChars(value, utf);
        return result;
    };

    ScanBroadcast::instance()->deliverFromJava(toQString(code), toQString(action), toQString(key));
}
#endif

ScanBroadcast *ScanBroadcast::instance()
{
    static ScanBroadcast broadcast;
    return &broadcast;
}

ScanBroadcast *ScanBroadcast::create(QQmlEngine *, QJSEngine *)
{
    ScanBroadcast *broadcast = instance();
    QJSEngine::setObjectOwnership(broadcast, QJSEngine::CppOwnership);
    return broadcast;
}

ScanBroadcast::ScanBroadcast(QObject *parent)
    : QObject(parent)
{
#ifdef Q_OS_ANDROID
    QJniEnvironment env;
    const bool registered = env.registerNativeMethods(kReceiverClass, {
        {"onBarcode", "(Ljava/lang/String;Ljava/lang/String;Ljava/lang/String;)V",
         reinterpret_cast<void *>(jniOnBarcode)}
    });
    if (!registered) {
        qCWarning(lcScan) << "не удалось зарегистрировать нативный метод onBarcode";
        return;
    }
#endif

    // Поменяли имя сообщения или ключ в настройках - перезапускаем приёмник.
    connect(AppSettings::instance(), &AppSettings::broadcastChanged, this, &ScanBroadcast::restart);

    start();
}

bool ScanBroadcast::listening() const
{
    return m_listening;
}

bool ScanBroadcast::available() const
{
#ifdef Q_OS_ANDROID
    return true;
#else
    return false;
#endif
}

QString ScanBroadcast::lastCode() const
{
    return m_lastCode;
}

QString ScanBroadcast::lastAction() const
{
    return m_lastAction;
}

QString ScanBroadcast::lastKey() const
{
    return m_lastKey;
}

int ScanBroadcast::receivedCount() const
{
    return m_receivedCount;
}

void ScanBroadcast::start()
{
#ifdef Q_OS_ANDROID
    const AppSettings *settings = AppSettings::instance();

    const QJniObject actions = QJniObject::fromString(settings->broadcastActions());
    const QJniObject key = QJniObject::fromString(settings->broadcastKey());

    QJniObject::callStaticMethod<void>(
        kReceiverClass, "register",
        "(Landroid/content/Context;Ljava/lang/String;Ljava/lang/String;)V",
        QNativeInterface::QAndroidApplication::context().object(),
        actions.object<jstring>(),
        key.object<jstring>());

    m_listening = true;
    Q_EMIT listeningChanged();
    qCInfo(lcScan) << "приёмник broadcast запущен";
#endif
}

void ScanBroadcast::stop()
{
#ifdef Q_OS_ANDROID
    QJniObject::callStaticMethod<void>(
        kReceiverClass, "unregister", "(Landroid/content/Context;)V",
        QNativeInterface::QAndroidApplication::context().object());
#endif

    if (!m_listening)
        return;
    m_listening = false;
    Q_EMIT listeningChanged();
}

void ScanBroadcast::restart()
{
    stop();
    start();
}

void ScanBroadcast::deliverFromJava(const QString &code, const QString &action, const QString &key)
{
    // onReceive приходит в потоке Android, а модель и QML живут в потоке Qt.
    QMetaObject::invokeMethod(this, [this, code, action, key] {
        m_lastCode = code;
        m_lastAction = action;
        m_lastKey = key;
        ++m_receivedCount;
        Q_EMIT lastReceiveChanged();
        Q_EMIT barcodeReceived(code);
    }, Qt::QueuedConnection);
}
