#include "browserViewWrap.h"

#include "appSettingsWrap.h"
#include "historyStoreWrap.h"
#include "passwordVaultWrap.h"
#include "siteIconStoreWrap.h"

#include <QQmlEngine>
#include "webView/passwordscript.h"

#include <QJsonDocument>
#include <QJsonObject>
#include <QRandomGenerator>
#include "qtConvert.h"
#include "requestFilterWrap.h"
#include "topBar/litemodetoggle.h"
#include "webView/browserview.h"

#include <QWebEngineNewWindowRequest>
#include <QWebEngineScript>

BrowserViewWrap::BrowserViewWrap(QObject* parent)
    : QObject(parent)
{
    connect(AppSettingsWrap::instance(), &AppSettingsWrap::liteChanged, this, &BrowserViewWrap::liteChanged);
}

bool BrowserViewWrap::autoLoadImages() const
{
    return !LiteModeToggle::blocks(ResourceType::Image, AppSettingsWrap::instance()->liteOptions());
}

QString BrowserViewWrap::collectScript() const
{
    return qtconvert::toQString(BrowserView::collectClassesAndIdsScript());
}

QString BrowserViewWrap::cosmeticScript(const QUrl& pageUrl) const
{
    const QString css = RequestFilterWrap::instance()->cosmeticCss(pageUrl);
    if (css.isEmpty()) return {};
    return qtconvert::toQString(BrowserView::styleScript("__adblock_site", css.toStdString()));
}

QString BrowserViewWrap::genericScript(const QUrl& pageUrl, const QString& classes, const QString& ids) const
{
    const QString css = RequestFilterWrap::instance()->genericCss(pageUrl, classes, ids);
    if (css.isEmpty()) return {};
    return qtconvert::toQString(BrowserView::styleScript("__adblock_generic", css.toStdString()));
}

bool BrowserViewWrap::opensPopup(int destination) const
{
    return destination == QWebEngineNewWindowRequest::InNewDialog;
}

int BrowserViewWrap::scriptWorld() const
{
    return QWebEngineScript::ApplicationWorld;
}

void BrowserViewWrap::recordVisit(const QUrl& url, const QString& title)
{
    const std::string address = qtconvert::toStd(url);
    // The title is often still the address while the page opens; recordTitle brings the real one.
    const QString name = title == url.toString() ? QString() : title;
    HistoryStoreWrap::instance()->change([&](HistoryStore& s) {
        return BrowserView::recordVisit(s, address, qtconvert::toStd(name), HistoryStoreWrap::now(), m_privateWindow);
    });
}

void BrowserViewWrap::recordTitle(const QUrl& url, const QString& title)
{
    if (title == url.toString()) return;
    HistoryStoreWrap::instance()->change([&](HistoryStore& s) {
        return BrowserView::recordTitle(s, qtconvert::toStd(url), qtconvert::toStd(title), m_privateWindow);
    });
}

// ---------------------------------------------------------------- saved passwords

namespace {

// Marks the capture script's console reports; new each run, and only the browser's script world
// knows it, so a page cannot fake a report.
const QString& passwordToken()
{
    static const QString token = QStringLiteral("liteweb-password:")
        + QString::number(QRandomGenerator::system()->generate64(), 36) + QStringLiteral(":");
    return token;
}

} // namespace

QString BrowserViewWrap::passwordCaptureScript() const
{
    return QString::fromStdString(passwordscript::captureFor(AppSettingsWrap::instance()->offerPasswords(),
                                                             m_privateWindow, &PasswordVaultWrap::keyringAvailable,
                                                             passwordToken().toStdString()));
}

QString BrowserViewWrap::passwordFillScript(const QUrl& url)
{
    auto* store = PasswordVaultWrap::instance();
    const std::string origin = PasswordVault::originOf(qtconvert::toStd(url));
    if (origin.empty() || !store->vault().hasOrigin(origin) || !store->unlock()) return {};
    const std::vector<int> logins = store->vault().forOrigin(origin);
    const auto password = store->vault().password(logins.front());
    if (!password) return {};
    const std::string username = store->vault().logins()[std::size_t(logins.front())].username;
    store->change([&](PasswordVault& v) {
        v.markUsed(logins.front(), PasswordVaultWrap::now());
        return true;
    });
    return QString::fromStdString(passwordscript::fill(username, *password));
}

bool BrowserViewWrap::takePasswordReport(const QUrl& url, const QString& message)
{
    if (!message.startsWith(passwordToken())) return false;
    const QJsonObject report = QJsonDocument::fromJson(message.mid(passwordToken().size()).toUtf8()).object();
    const QString username = report.value("username").toString();
    const QString password = report.value("password").toString();
    const std::string origin = PasswordVault::originOf(qtconvert::toStd(url));
    auto* store = PasswordVaultWrap::instance();
    if (origin.empty() || password.isEmpty() || store->vault().isNever(origin)) return true;
    if (!store->unlock()) return true;
    if (store->vault().isSaved(origin, username.toStdString(), password.toStdString())) return true;
    bool update = false;
    for (const auto& login : store->vault().logins())
        if (login.origin == origin && login.username == username.toStdString()) update = true;
    setOffer({QString::fromStdString(origin), username, password, update});
    return true;
}

void BrowserViewWrap::setOffer(Offer offer)
{
    m_offer = std::move(offer);
    emit passwordOfferChanged();
}

QString BrowserViewWrap::offeredSite() const
{
    return QUrl(m_offer.origin).host();
}

void BrowserViewWrap::savePassword()
{
    if (!passwordOffered()) return;
    const Offer offer = m_offer;
    PasswordVaultWrap::instance()->change([&](PasswordVault& v) {
        return v.store(offer.origin.toStdString(), offer.username.toStdString(), offer.password.toStdString(),
                       PasswordVaultWrap::now()) != PasswordVault::Saved::Failed;
    });
    setOffer({});
}

void BrowserViewWrap::neverSavePassword()
{
    if (!passwordOffered()) return;
    const std::string origin = m_offer.origin.toStdString();
    PasswordVaultWrap::instance()->change([&](PasswordVault& v) { return v.addNever(origin); });
    setOffer({});
}

void BrowserViewWrap::dismissPassword()
{
    setOffer({});
}

void BrowserViewWrap::noteSiteIcon(const QUrl& url, const QUrl& icon)
{
    SiteIconStoreWrap::instance()->note(qmlEngine(this), url, icon);
}
