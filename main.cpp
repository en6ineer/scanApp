#include <QGuiApplication>
#include <QQmlApplicationEngine>

int main(int argc, char *argv[])
{
    QGuiApplication app(argc, argv);

    // Нужно для QSettings (model/AppSettings): по этим именам определяется
    // файл, в котором лежат настройки. Менять их нельзя - настройки у
    // пользователей потеряются.
    QGuiApplication::setOrganizationName(QStringLiteral("QTScan"));
    QGuiApplication::setOrganizationDomain(QStringLiteral("qtscan.local"));
    QGuiApplication::setApplicationName(QStringLiteral("NewQTScanApp"));

    QQmlApplicationEngine engine;
    QObject::connect(
        &engine,
        &QQmlApplicationEngine::objectCreationFailed,
        &app,
        []() { QCoreApplication::exit(-1); },
        Qt::QueuedConnection);
    engine.loadFromModule("NewQTScanApp", "Main");

    return QGuiApplication::exec();
}
