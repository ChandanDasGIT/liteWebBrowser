#include "requestFilterWrap.h"

#include "appSettingsWrap.h"
#include "common/profile/browserprofile.h"
#include "common/persistence/textfile.h"
#include "topBar/appSettings/adblocksettings.h"
#include "topBar/shieldbutton.h"

#include <QDateTime>
#include <QDir>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QThreadPool>
#include <QTimer>
#include <QWebEngineUrlRequestInfo>

namespace {

ResourceType toResourceType(QWebEngineUrlRequestInfo::ResourceType type)
{
    using Info = QWebEngineUrlRequestInfo;
    switch (type) {
    case Info::ResourceTypeMainFrame:
    case Info::ResourceTypeNavigationPreloadMainFrame: return ResourceType::MainFrame;
    case Info::ResourceTypeSubFrame:
    case Info::ResourceTypeNavigationPreloadSubFrame: return ResourceType::SubFrame;
    case Info::ResourceTypeStylesheet: return ResourceType::Stylesheet;
    case Info::ResourceTypeScript: return ResourceType::Script;
    case Info::ResourceTypeImage: return ResourceType::Image;
    case Info::ResourceTypeFontResource: return ResourceType::Font;
    case Info::ResourceTypeMedia: return ResourceType::Media;
    case Info::ResourceTypeObject:
    case Info::ResourceTypePluginResource: return ResourceType::Object;
    case Info::ResourceTypeXhr:
    case Info::ResourceTypeJson: return ResourceType::Xhr;
    case Info::ResourceTypeWebSocket: return ResourceType::WebSocket;
    case Info::ResourceTypePing:
    case Info::ResourceTypeCspReport: return ResourceType::Ping;
    case Info::ResourceTypeFavicon: return ResourceType::Favicon;
    case Info::ResourceTypeWorker:
    case Info::ResourceTypeSharedWorker:
    case Info::ResourceTypeServiceWorker: return ResourceType::Worker;
    default: return ResourceType::Other;
    }
}

long long nowSeconds()
{
    return QDateTime::currentSecsSinceEpoch();
}

} // namespace

RequestFilterWrap* RequestFilterWrap::instance()
{
    // Lives as long as the program; the profile only borrows it.
    static RequestFilterWrap* filter = new RequestFilterWrap;
    return filter;
}

RequestFilterWrap::RequestFilterWrap(QObject* parent)
    : QWebEngineUrlRequestInterceptor(parent)
    , m_network(new QNetworkAccessManager(this))
{
    AppSettingsWrap* settings = AppSettingsWrap::instance();
    connect(settings, &AppSettingsWrap::liteChanged, this, &RequestFilterWrap::applySettings);
    connect(settings, &AppSettingsWrap::shieldsChanged, this, &RequestFilterWrap::applySettings);
    connect(settings, &AppSettingsWrap::filterListsChanged, this, [this] { updateLists(false); });
    applySettings();

    // The blocked total is written in batches, not on every request.
    auto* flush = new QTimer(this);
    flush->setInterval(5000);
    connect(flush, &QTimer::timeout, this, &RequestFilterWrap::flushBlockedTotal);
    flush->start();

    if (!available()) {
        setStatus(tr("The ad blocker was not built (cargo was missing at build time)."), false);
        return;
    }
    // Start with the lists already on disk, then fetch what is missing or old.
    rebuildEngine();
    QTimer::singleShot(3000, this, [this] { updateLists(false); });
}

bool RequestFilterWrap::available() const
{
    return AdblockEngine::available();
}

void RequestFilterWrap::applySettings()
{
    const AppSettings::Values& values = AppSettingsWrap::instance()->values();
    m_filter.setLite(AppSettings::liteOptions(values));
    m_filter.setShields(values.shieldsEnabled, values.shieldsDisabledHosts);
}

// ---------------------------------------------------------------- every request

void RequestFilterWrap::interceptRequest(QWebEngineUrlRequestInfo& info)
{
    const std::string url = info.requestUrl().toString(QUrl::FullyEncoded).toStdString();
    const std::string firstParty = info.firstPartyUrl().toString(QUrl::FullyEncoded).toStdString();
    const ResourceType type = toResourceType(info.resourceType());

    const std::string host = info.requestUrl().host().toStdString();
    const std::string_view userAgent = BrowserProfile::userAgentForHost(host);
    if (!userAgent.empty())
        info.setHttpHeader("User-Agent", QByteArray(userAgent.data(), qsizetype(userAgent.size())));

    // A new page on a site starts its count again.
    if (type == ResourceType::MainFrame) {
        const QString site = QString::fromStdString(ShieldButton::siteKey(url));
        if (m_blocked.remove(site) > 0) emit blockedCountChanged(site);
        return;
    }

    const RequestFilter::Verdict verdict = m_filter.check({url, firstParty, type});
    if (verdict == RequestFilter::Verdict::Allow) return;
    info.block(true);

    if (verdict == RequestFilter::Verdict::BlockAd) {
        const QString site = QString::fromStdString(ShieldButton::siteKey(firstParty));
        ++m_blocked[site];
        ++m_unsavedBlocked;
        emit blockedCountChanged(site);
    }
}

void RequestFilterWrap::flushBlockedTotal()
{
    if (m_unsavedBlocked == 0) return;
    AppSettingsWrap::instance()->addBlocked(m_unsavedBlocked);
    m_unsavedBlocked = 0;
}

bool RequestFilterWrap::shieldsUpFor(const QUrl& pageUrl) const
{
    return m_filter.shieldsUpFor(pageUrl.toString(QUrl::FullyEncoded).toStdString());
}

QString RequestFilterWrap::cosmeticCss(const QUrl& pageUrl) const
{
    return QString::fromStdString(m_filter.cosmeticCss(pageUrl.toString(QUrl::FullyEncoded).toStdString()));
}

QString RequestFilterWrap::genericCss(const QUrl& pageUrl, const QString& classes, const QString& ids) const
{
    return QString::fromStdString(m_filter.genericCss(pageUrl.toString(QUrl::FullyEncoded).toStdString(),
                                                      classes.toStdString(), ids.toStdString()));
}

// ---------------------------------------------------------------- filter lists

QString RequestFilterWrap::listPath(const std::string& id) const
{
    return AppSettingsWrap::dataFolder() + "/filters/" + QString::fromStdString(AdblockSettings::fileName(id));
}

void RequestFilterWrap::setStatus(const QString& status, bool busy)
{
    if (status == m_status && busy == m_busy) return;
    m_status = status;
    m_busy = busy;
    emit statusChanged();
}

void RequestFilterWrap::updateLists(bool force)
{
    if (!available()) return;
    if (!m_downloadQueue.isEmpty()) return;       // already downloading

    const AppSettings::Values& values = AppSettingsWrap::instance()->values();
    const bool stale = AdblockSettings::isStale(values.filtersUpdatedAt, nowSeconds());
    for (const auto& id : values.filterLists)
        if (force || stale || !textfile::exists(listPath(id).toStdString()))
            m_downloadQueue.push_back(QString::fromStdString(id));

    if (m_downloadQueue.isEmpty()) {
        rebuildEngine();                          // a list was turned off: build without it
        return;
    }
    m_downloadTotal = int(m_downloadQueue.size());
    m_downloadFailures = 0;
    downloadNext();
}

void RequestFilterWrap::downloadNext()
{
    if (m_downloadQueue.isEmpty()) {
        if (m_downloadFailures < m_downloadTotal) AppSettingsWrap::instance()->setFiltersUpdatedAt(nowSeconds());
        rebuildEngine();
        return;
    }
    const QString id = m_downloadQueue.front();
    const AdblockSettings::FilterList* list = AdblockSettings::find(id.toStdString());
    if (list == nullptr) {
        m_downloadQueue.pop_front();
        downloadNext();
        return;
    }
    setStatus(tr("Downloading filter lists (%1 of %2)…").arg(m_downloadTotal - m_downloadQueue.size() + 1).arg(m_downloadTotal),
              true);

    QNetworkRequest request(QUrl(QString::fromUtf8(list->url.data(), qsizetype(list->url.size()))));
    request.setAttribute(QNetworkRequest::RedirectPolicyAttribute, QNetworkRequest::NoLessSafeRedirectPolicy);
    request.setTransferTimeout(30000);
    QNetworkReply* reply = m_network->get(request);
    connect(reply, &QNetworkReply::finished, this, [this, reply, id] {
        reply->deleteLater();
        m_downloadQueue.removeAll(id);
        const QByteArray body = reply->readAll();
        // A list page that came back as an error or an HTML page is not saved over a good copy.
        if (reply->error() == QNetworkReply::NoError && body.size() > 64 && !body.trimmed().startsWith('<'))
            textfile::writeAtomic(listPath(id.toStdString()).toStdString(), body.toStdString());
        else
            ++m_downloadFailures;
        downloadNext();
    });
}

void RequestFilterWrap::rebuildEngine()
{
    if (!available()) return;
    if (m_building) {
        m_rebuildAgain = true;                    // a build is running: do one more after it
        return;
    }
    m_building = true;

    QStringList paths;
    for (const auto& id : AppSettingsWrap::instance()->values().filterLists) paths.push_back(listPath(id));
    setStatus(tr("Loading filter lists…"), true);

    const int failures = m_downloadFailures;
    QThreadPool::globalInstance()->start([this, paths, failures] {
        std::string rules;
        int loaded = 0;
        for (const QString& path : paths) {
            if (const auto text = textfile::read(path.toStdString())) {
                rules += *text;
                rules += '\n';
                ++loaded;
            }
        }
        std::shared_ptr<const AdblockEngine> engine = loaded > 0 ? AdblockEngine::build(rules) : nullptr;

        QMetaObject::invokeMethod(this, [this, engine, loaded, failures] {
            m_filter.setEngine(engine);
            m_building = false;
            const long long updatedAt = AppSettingsWrap::instance()->values().filtersUpdatedAt;
            QString status = loaded == 0
                ? tr("No filter lists downloaded yet.")
                : tr("%1 filter lists active · %2").arg(loaded)
                      .arg(QString::fromStdString(AdblockSettings::updatedText(updatedAt, nowSeconds())));
            if (failures > 0) status += tr(" · %1 could not be downloaded").arg(failures);
            setStatus(status, false);
            emit engineChanged();
            if (m_rebuildAgain) {
                m_rebuildAgain = false;
                rebuildEngine();
            }
        }, Qt::QueuedConnection);
    });
}
