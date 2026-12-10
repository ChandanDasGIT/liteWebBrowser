#include "appMenuWrap.h"

#include "browserProfileWrap.h"
#include "topBar/appmenu.h"

#include <QQmlComponent>
#include <QQmlEngine>
#include <QQuickWebEngineProfile>
#include <QTimer>

double AppMenuWrap::zoomIn(double factor) const
{
    return AppMenu::zoomIn(factor);
}

double AppMenuWrap::zoomOut(double factor) const
{
    return AppMenu::zoomOut(factor);
}

QString AppMenuWrap::zoomText(double factor) const
{
    return QString::fromStdString(AppMenu::zoomText(factor));
}

void AppMenuWrap::openPrivateWindow()
{
    QQmlEngine* engine = qmlEngine(this);
    QQmlComponent component(engine, QStringLiteral("WebBrowser"), QStringLiteral("Main"));
    QQuickWebEngineProfile* profile = BrowserProfileWrap::instance()->newPrivateProfile();
    QObject* window = component.createWithInitialProperties(
        {{QStringLiteral("privateWindow"), true}, {QStringLiteral("webProfile"), QVariant::fromValue(profile)}});
    if (window == nullptr) {
        qWarning("Private window: %s", qPrintable(component.errorString()));
        profile->deleteLater();
        return;
    }
    QQmlEngine::setObjectOwnership(window, QQmlEngine::CppOwnership);
    // The window goes when it closes, and its profile once the window, its pages and its pop-ups
    // (they close as the window goes) are gone: a turn of the event loop after them.
    connect(window, SIGNAL(closing(QQuickCloseEvent*)), window, SLOT(announceClosing()));
    QObject::connect(window, SIGNAL(closing(QQuickCloseEvent*)), window, SLOT(deleteLater()));
    connect(window, &QObject::destroyed, profile, [profile] { QTimer::singleShot(0, profile, &QObject::deleteLater); });
}
