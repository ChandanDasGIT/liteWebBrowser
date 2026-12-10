#include <QCoreApplication>
#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <QQuickStyle>
#include <QStandardPaths>
#include "common/persistence/oldfolders.h"
#include "common/requestFilter/ublockscriptlets.h"
#include "appSettingsWrap.h"
#include <QWebEngineUrlScheme>
#include <QtWebEngineQuick/qtwebenginequickglobal.h>

namespace {

QtMessageHandler previousHandler = nullptr;

// Qt WebEngine prints this at every start on GPUs without GBM support (NVIDIA): a notice, not an
// error; pages are drawn through Vulkan instead. Every other message goes through untouched.
void messageHandler(QtMsgType type, const QMessageLogContext& context, const QString& message)
{
    if (message.startsWith(QLatin1String("GBM is not supported with the current configuration."))) return;
    previousHandler(type, context, message);
}

} // namespace

int main(int argc, char *argv[])
{
    previousHandler = qInstallMessageHandler(messageHandler);
    QCoreApplication::setOrganizationName("LiteWeb");
    QCoreApplication::setApplicationName("LiteWeb");
    // The app was called WebBrowser: its settings, data and cache move to LiteWeb's folders once.
    for (const auto location : {QStandardPaths::GenericConfigLocation, QStandardPaths::GenericDataLocation,
                                QStandardPaths::GenericCacheLocation}) {
        const QString base = QStandardPaths::writableLocation(location);
        oldfolders::move((base + "/WebBrowser/WebBrowser").toStdString(), (base + "/LiteWeb/LiteWeb").toStdString());
    }
    // Websites' light / dark preference: the web engine only takes it at start.
    AppSettingsWrap::applyWebsiteSchemeAtStart();
    // The scheme the ad blocker's hidden page loads uBlock Origin's scriptlet files from. Schemes
    // are only taken before the web engine starts.
    QWebEngineUrlScheme ublockScheme(QByteArray(ublockscriptlets::kScheme.data(), qsizetype(ublockscriptlets::kScheme.size())));
    ublockScheme.setSyntax(QWebEngineUrlScheme::Syntax::Host);
    ublockScheme.setFlags(QWebEngineUrlScheme::SecureScheme | QWebEngineUrlScheme::CorsEnabled);
    QWebEngineUrlScheme::registerScheme(ublockScheme);
    // Must run before the application object: the web engine shares the app's graphics context.
    QtWebEngineQuick::initialize();

    QGuiApplication app(argc, argv);
    // Wayland's app id: matches LiteWeb.desktop, so the dock shows the right icon. Only once installed:
    // the desktop portal complains about an app id it has no LiteWeb.desktop for.
    if (!QStandardPaths::locate(QStandardPaths::ApplicationsLocation, "LiteWeb.desktop").isEmpty())
        QGuiApplication::setDesktopFileName("LiteWeb");
    // Fusion follows the window's palette, so menus and dialogs take the theme's colours.
    QQuickStyle::setStyle(QStringLiteral("Fusion"));

    QQmlApplicationEngine engine;
    QObject::connect(
        &engine,
        &QQmlApplicationEngine::objectCreationFailed,
        &app,
        []() { QCoreApplication::exit(-1); },
        Qt::QueuedConnection);
    engine.loadFromModule("WebBrowser", "Main");

    return QGuiApplication::exec();
}
