#include "requestFilterWrap.h"

#include "appSettingsWrap.h"
#include "common/profile/browserprofile.h"
#include "common/persistence/textfile.h"
#include "topBar/appSettings/adblocksettings.h"
#include "topBar/shieldbutton.h"

#include <QBuffer>
#include <memory>
#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QWebEnginePage>
#include <QWebEngineProfile>
#include <QWebEngineProfileBuilder>
#include <QWebEngineUrlRequestJob>
#include <QWebEngineUrlSchemeHandler>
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

QByteArray schemeName()
{
    return QByteArray(ublockscriptlets::kScheme.data(), qsizetype(ublockscriptlets::kScheme.size()));
}

// Serves the hidden page and uBlock Origin's files from one folder (the carried one in the app's
// resources, or a downloaded release).
class UblockSchemeHandler : public QWebEngineUrlSchemeHandler {
public:
    UblockSchemeHandler(const QString& folder, QObject* parent)
        : QWebEngineUrlSchemeHandler(parent), m_folder(folder) {}

    void requestStarted(QWebEngineUrlRequestJob* job) override
    {
        const ublockscriptlets::Served served = ublockscriptlets::serve(job->requestUrl().path().toStdString());
        QByteArray body;
        switch (served.kind) {
        case ublockscriptlets::Served::Kind::None:
            job->fail(QWebEngineUrlRequestJob::UrlNotFound);
            return;
        case ublockscriptlets::Served::Kind::Page:
            body = QByteArray::fromStdString(served.text);
            break;
        case ublockscriptlets::Served::Kind::File: {
            QFile file(m_folder + "/" + QString::fromStdString(served.text));
            if (!file.open(QIODevice::ReadOnly)) {
                job->fail(QWebEngineUrlRequestJob::UrlNotFound);
                return;
            }
            body = file.readAll();
            break;
        }
        }
        auto* buffer = new QBuffer(job);
        buffer->setData(body);
        job->reply(QByteArray::fromStdString(served.mimeType), buffer);
    }

private:
    QString m_folder;
};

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
    connect(settings, &AppSettingsWrap::shieldsChanged, this, [this] {
        applySettings();
        emit scriptletsChanged();
    });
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
    QTimer::singleShot(0, this, &RequestFilterWrap::startScriptlets);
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
    const std::string userAgent = BrowserProfile::userAgentForHost(host, m_engineUserAgent);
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
    updateScriptlets(force);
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

    QList<QPair<QString, bool>> paths;
    for (const auto& id : AppSettingsWrap::instance()->values().filterLists)
        paths.push_back({listPath(id), AdblockSettings::isTrusted(id)});
    setStatus(tr("Loading filter lists…"), true);

    const int failures = m_downloadFailures;
    const std::string resourcesFile = ublockscriptlets::resourcesPath(AppSettingsWrap::dataFolder().toStdString());
    QThreadPool::globalInstance()->start([this, paths, failures, resourcesFile] {
        std::vector<AdblockEngine::List> lists;
        for (const auto& [path, trusted] : paths) {
            if (auto text = textfile::read(path.toStdString())) lists.push_back({std::move(*text), trusted});
        }
        const int loaded = int(lists.size());
        const std::string resources = textfile::read(resourcesFile).value_or(std::string());
        std::shared_ptr<const AdblockEngine> engine = loaded > 0 ? AdblockEngine::build(lists, resources) : nullptr;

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
            emit scriptletsChanged();
            if (m_rebuildAgain) {
                m_rebuildAgain = false;
                rebuildEngine();
            }
        }, Qt::QueuedConnection);
    });
}

// ---------------------------------------------------------------- uBlock Origin's scriptlets

QString RequestFilterWrap::scriptletStatus() const
{
    const AppSettings::Values& values = AppSettingsWrap::instance()->values();
    return QString::fromStdString(ublockscriptlets::statusText(values.scriptletsVersion, values.scriptletsCheckedAt,
                                                               nowSeconds(), m_scriptletsBusy, m_scriptletError));
}

void RequestFilterWrap::startScriptlets()
{
    const std::string dataFolder = AppSettingsWrap::dataFolder().toStdString();
    const bool haveResources = textfile::exists(ublockscriptlets::resourcesPath(dataFolder));
    if (!ublockscriptlets::needsBundledConversion(AppSettingsWrap::instance()->values().scriptletsVersion, haveResources)) {
        rebuildEngine();
        return;
    }
    m_scriptletsBusy = true;
    emit scriptletStatusChanged();
    convertScriptlets(QStringLiteral(":/ublock"), [this](const ublockscriptlets::Converted& converted) {
        installScriptlets(converted, std::string(ublockscriptlets::kBundledVersion));
        m_scriptletsBusy = false;
        emit scriptletStatusChanged();
        rebuildEngine();
        updateScriptlets(false);
    });
}

void RequestFilterWrap::convertScriptlets(const QString& folder,
                                          std::function<void(const ublockscriptlets::Converted&)> done)
{
    // Its own off-the-record profile: nothing of the hidden page is kept, and the scheme serves
    // only this page.
    QWebEngineProfile* profile = QWebEngineProfileBuilder::createOffTheRecordProfile(this);
    profile->installUrlSchemeHandler(schemeName(), new UblockSchemeHandler(folder, profile));
    auto* page = new QWebEnginePage(profile, profile);
    // The page goes first: a profile must not end while one of its pages is alive.
    connect(page, &QObject::destroyed, profile, &QObject::deleteLater);

    auto* timeout = new QTimer(page);
    timeout->setSingleShot(true);
    // Once only: a late reply after the timeout is dropped.
    auto finished = std::make_shared<bool>(false);
    auto finish = [page, timeout, done, finished](const QString& result) {
        if (*finished) return;
        *finished = true;
        timeout->stop();
        QObject::disconnect(page, &QWebEnginePage::loadFinished, nullptr, nullptr);
        page->deleteLater();
        done(ublockscriptlets::convert(result.toStdString()));
    };
    connect(timeout, &QTimer::timeout, page, [finish] { finish(QString()); });
    connect(page, &QWebEnginePage::loadFinished, page, [page, finish] {
        page->runJavaScript(QString::fromStdString(ublockscriptlets::resultScript()),
                            [finish](const QVariant& result) { finish(result.toString()); });
    });
    timeout->start(30000);
    page->load(QUrl(QString::fromStdString(ublockscriptlets::converterUrl())));
}

void RequestFilterWrap::installScriptlets(const ublockscriptlets::Converted& converted, const std::string& version)
{
    AppSettingsWrap* settings = AppSettingsWrap::instance();
    const ublockscriptlets::Installed installed = ublockscriptlets::install(
        converted, version, settings->values().scriptletsVersion, AppSettingsWrap::dataFolder().toStdString());
    settings->setScriptletsVersion(installed.versionInUse);
    m_scriptletError = installed.error;
}

void RequestFilterWrap::updateScriptlets(bool force)
{
    if (m_scriptletsBusy) return;
    if (!ublockscriptlets::checkDue(force, AppSettingsWrap::instance()->values().scriptletsCheckedAt, nowSeconds())) return;
    m_scriptletsBusy = true;
    m_scriptletError.clear();
    emit scriptletStatusChanged();

    QNetworkRequest request(QUrl(QString::fromStdString(ublockscriptlets::latestReleaseUrl())));
    request.setHeader(QNetworkRequest::UserAgentHeader, QString::fromUtf8(ublockscriptlets::kUserAgent.data(),
                                                                          qsizetype(ublockscriptlets::kUserAgent.size())));
    request.setTransferTimeout(30000);
    QNetworkReply* reply = m_network->get(request);
    connect(reply, &QNetworkReply::finished, this, [this, reply] {
        reply->deleteLater();
        AppSettingsWrap* settings = AppSettingsWrap::instance();
        const ublockscriptlets::ReleaseCheck check = ublockscriptlets::afterRelease(
            reply->error() == QNetworkReply::NoError, reply->readAll().toStdString(), settings->values().scriptletsVersion);
        if (check.checked) settings->setScriptletsCheckedAt(nowSeconds());
        switch (check.step) {
        case ublockscriptlets::ReleaseCheck::Step::Failed:
        case ublockscriptlets::ReleaseCheck::Step::UpToDate:
            endScriptletUpdate(check.error);
            return;
        case ublockscriptlets::ReleaseCheck::Step::Download:
            break;
        }
        m_scriptletVersion = check.version;
        QNetworkRequest listing(QUrl(QString::fromStdString(ublockscriptlets::listingUrl(m_scriptletVersion))));
        listing.setHeader(QNetworkRequest::UserAgentHeader, QString::fromUtf8(ublockscriptlets::kUserAgent.data(),
                                                                              qsizetype(ublockscriptlets::kUserAgent.size())));
        listing.setTransferTimeout(30000);
        QNetworkReply* listed = m_network->get(listing);
        connect(listed, &QNetworkReply::finished, this, [this, listed] {
            listed->deleteLater();
            m_fetch.emplace(listed->error() == QNetworkReply::NoError, listed->readAll().toStdString());
            QDir(QString::fromStdString(ublockscriptlets::downloadFolder(AppSettingsWrap::dataFolder().toStdString())))
                .removeRecursively();
            fetchNextScriptletFile();
        });
    });
}

void RequestFilterWrap::fetchNextScriptletFile()
{
    const std::string folder = ublockscriptlets::downloadFolder(AppSettingsWrap::dataFolder().toStdString());
    const std::optional<std::string> path = m_fetch->next();
    if (!path) {
        if (!m_fetch->error().empty()) {
            endScriptletUpdate(m_fetch->error());
            return;
        }
        convertScriptlets(QString::fromStdString(folder), [this](const ublockscriptlets::Converted& converted) {
            installScriptlets(converted, m_scriptletVersion);
            endScriptletUpdate(m_scriptletError);
            rebuildEngine();
        });
        return;
    }
    QNetworkRequest request(QUrl(QString::fromStdString(ublockscriptlets::fileUrl(m_scriptletVersion, *path))));
    request.setTransferTimeout(30000);
    QNetworkReply* reply = m_network->get(request);
    connect(reply, &QNetworkReply::finished, this, [this, reply, folder, file = *path] {
        reply->deleteLater();
        const std::string body = reply->readAll().toStdString();
        if (!m_fetch->add(file, reply->error() == QNetworkReply::NoError, body)) {
            endScriptletUpdate(m_fetch->error());
            return;
        }
        textfile::writeAtomic(folder + "/" + file, body);
        fetchNextScriptletFile();
    });
}

void RequestFilterWrap::endScriptletUpdate(std::string error)
{
    QDir(QString::fromStdString(ublockscriptlets::downloadFolder(AppSettingsWrap::dataFolder().toStdString()))).removeRecursively();
    m_fetch.reset();
    m_scriptletError = std::move(error);
    m_scriptletsBusy = false;
    emit scriptletStatusChanged();
}
