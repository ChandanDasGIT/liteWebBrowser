#include "browserProfileWrap.h"

#include "appSettingsWrap.h"
#include "common/profile/browserprofile.h"
#include "notifierWrap.h"
#include "qtConvert.h"
#include "requestFilterWrap.h"
#include "topBar/litemodetoggle.h"
#include "userScriptStoreWrap.h"
#include "gmApiWrap.h"
#include "common/userScripts/gmrules.h"

#include <QFile>

#include <QJSEngine>
#include <QDebug>
#include <QFile>
#include <QMetaObject>
#include <QQuickWebEngineDownloadRequest>
#include <QStandardPaths>
#include <QVariant>

BrowserProfileWrap* BrowserProfileWrap::instance()
{
    static BrowserProfileWrap* profile = new BrowserProfileWrap;
    return profile;
}

BrowserProfileWrap* BrowserProfileWrap::create(QQmlEngine*, QJSEngine*)
{
    BrowserProfileWrap* profile = instance();
    QJSEngine::setObjectOwnership(profile, QJSEngine::CppOwnership);
    return profile;
}

namespace {

// The script collection's class is not public API, but its methods are invokable.
QObject* scriptsOf(QQuickWebEngineProfile* profile)
{
    return profile->property("userScripts").value<QObject*>();
}

void insertScripts(QQuickWebEngineProfile* profile, const QList<QWebEngineScript>& scripts)
{
    QObject* collection = scriptsOf(profile);
    for (const QWebEngineScript& script : scripts)
        QMetaObject::invokeMethod(collection, "insert", Q_ARG(QWebEngineScript, script));
}

void removeScripts(QQuickWebEngineProfile* profile, const QList<QWebEngineScript>& scripts)
{
    QObject* collection = scriptsOf(profile);
    for (const QWebEngineScript& script : scripts)
        QMetaObject::invokeMethod(collection, "remove", Q_ARG(QWebEngineScript, script));
}

} // namespace

BrowserProfileWrap::BrowserProfileWrap(QObject* parent)
    : QObject(parent)
    , m_profile(new QQuickWebEngineProfile(QString::fromUtf8(BrowserProfile::kStorageName.data(),
                                                             qsizetype(BrowserProfile::kStorageName.size())),
                                           this))
{
    m_profile->setPersistentCookiesPolicy(QQuickWebEngineProfile::AllowPersistentCookies);
    m_profile->setHttpCacheType(QQuickWebEngineProfile::DiskHttpCache);
    RequestFilterWrap::instance()->setEngineUserAgent(m_profile->httpUserAgent());
    setUp(m_profile);

    QFile css(QStringLiteral(":/lite/lite.css"));
    if (css.open(QIODevice::ReadOnly)) m_readableCss = QString::fromUtf8(css.readAll());
    connect(AppSettingsWrap::instance(), &AppSettingsWrap::liteChanged, this, &BrowserProfileWrap::updateLiteScript);
    connect(UserScriptStoreWrap::instance(), &UserScriptStoreWrap::changed, this, &BrowserProfileWrap::updateUserScripts);
    connect(UserScriptStoreWrap::instance(), &UserScriptStoreWrap::valuesChanged, this, &BrowserProfileWrap::updateUserScripts);
    connect(RequestFilterWrap::instance(), &RequestFilterWrap::scriptletsChanged, this, &BrowserProfileWrap::updateScriptletScripts);
    updateUserScripts();
    updateLiteScript();
    updateScriptletScripts();
}

void BrowserProfileWrap::setUp(QQuickWebEngineProfile* profile)
{
    profile->setHttpUserAgent(qtconvert::toQString(
        BrowserProfile::cleanUserAgent(qtconvert::toStd(profile->httpUserAgent()))));
    profile->setUrlRequestInterceptor(RequestFilterWrap::instance());
    connect(profile, &QQuickWebEngineProfile::downloadRequested, this, &BrowserProfileWrap::download);
}

QQuickWebEngineProfile* BrowserProfileWrap::newPrivateProfile()
{
    // An empty storage name makes it off the record: nothing of it is written to disk. (The
    // constructor without a name does the same but logs a deprecation warning.)
    auto* profile = new QQuickWebEngineProfile(QString());
    setUp(profile);
    insertScripts(profile, m_scriptletScripts + m_liteScripts + m_userScripts);
    m_privateProfiles.append(profile);
    connect(profile, &QObject::destroyed, this, [this, profile] { m_privateProfiles.removeOne(profile); });
    return profile;
}

QList<QQuickWebEngineProfile*> BrowserProfileWrap::profiles() const
{
    return QList<QQuickWebEngineProfile*>{m_profile} + m_privateProfiles;
}

// The lite mode script is a profile script, so every page and frame of every tab gets it at
// creation while lite mode is on (pages loaded before the switch change on reload).
void BrowserProfileWrap::updateLiteScript()
{
    if (scriptsOf(m_profile) == nullptr) {
        qWarning("Lite mode: the profile's script collection is not reachable; pages keep their own styles.");
        return;
    }
    for (QQuickWebEngineProfile* profile : profiles()) removeScripts(profile, m_liteScripts);
    m_liteScripts.clear();

    const LiteModeToggle::Options options = AppSettingsWrap::instance()->liteOptions();
    if (options.level == LiteModeToggle::Level::Off) return;

    QWebEngineScript script;
    script.setName(QStringLiteral("lite-mode"));
    script.setInjectionPoint(QWebEngineScript::DocumentCreation);
    script.setWorldId(QWebEngineScript::ApplicationWorld);
    script.setRunsOnSubFrames(true);
    script.setSourceCode(qtconvert::toQString(
        LiteModeToggle::injectionScript(options, m_readableCss.toStdString())));
    m_liteScripts = {script};
    for (QQuickWebEngineProfile* profile : profiles()) insertScripts(profile, m_liteScripts);
}

// Pages opened before a change get the new scriptlets on reload, as with lite mode.
void BrowserProfileWrap::updateScriptletScripts()
{
    for (QQuickWebEngineProfile* profile : profiles()) removeScripts(profile, m_scriptletScripts);
    m_scriptletScripts.clear();

    for (const RequestFilter::SiteScript& site : RequestFilterWrap::instance()->scriptletScripts()) {
        QWebEngineScript script;
        script.setName(qtconvert::toQString(site.name));
        script.setSourceCode(qtconvert::toQString(site.source));
        script.setInjectionPoint(QWebEngineScript::DocumentCreation);
        // The scriptlets change the page's own functions (fetch, JSON.parse), so they run beside them.
        script.setWorldId(QWebEngineScript::MainWorld);
        script.setRunsOnSubFrames(true);
        m_scriptletScripts.push_back(script);
    }
    for (QQuickWebEngineProfile* profile : profiles()) insertScripts(profile, m_scriptletScripts);
}

namespace {

std::string readResource(const QString& path)
{
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) {
        qWarning("User scripts: %s is missing; scripts with GM functions do not work.", qPrintable(path));
        return {};
    }
    return file.readAll().toStdString();
}

} // namespace

void BrowserProfileWrap::updateUserScripts()
{
    if (scriptsOf(m_profile) == nullptr) {
        qWarning("User scripts: the profile's script collection is not reachable; scripts do not run.");
        return;
    }
    for (QQuickWebEngineProfile* profile : profiles()) removeScripts(profile, m_userScripts);
    m_userScripts.clear();

    // Qt's channel client and LiteWeb's GM functions, put in front of scripts that use GM functions.
    static const std::string channelJs = readResource(QStringLiteral(":/qtwebchannel/qwebchannel.js"));
    static const std::string gmJs = readResource(QStringLiteral(":/userscripts/gmapi.js"));
    UserScriptStoreWrap* store = UserScriptStoreWrap::instance();
    for (const auto& entry : store->store().scripts()) {
        if (!entry.enabled) continue;
        // A script runs once its @require files are here (the Scripts tab says when they are not).
        if (!store->requiresReady(entry)) continue;
        const std::vector<std::string> requireTexts = store->requireSources(entry);
        const std::vector<std::string_view> requireViews(requireTexts.begin(), requireTexts.end());
        QWebEngineScript script;
        script.setName(QStringLiteral("user-script:") + qtconvert::toQString(entry.file));
        // Qt WebEngine reads @match, @include, @exclude and @run-at from the header, kept first.
        if (entry.header.usesGm()) {
            gmrules::Parts parts;
            parts.file = entry.file;
            parts.source = entry.source;
            parts.header = &entry.header;
            parts.requireSources = requireViews;
            parts.channelJs = channelJs;
            parts.gmJs = gmJs;
            parts.valuesJson = store->valuesOf(entry.file);
            script.setSourceCode(qtconvert::toQString(gmrules::injectedSource(parts)));
            // Away from the page, which must not reach the GM functions.
            script.setWorldId(GmApiWrap::kWorld);
        } else {
            script.setSourceCode(qtconvert::toQString(gmrules::plainSource(entry.file, entry.source, entry.header, requireViews)));
            script.setWorldId(entry.header.separate ? QWebEngineScript::ApplicationWorld : QWebEngineScript::MainWorld);
        }
        script.setRunsOnSubFrames(!entry.header.noFrames);
        m_userScripts.push_back(script);
    }
    for (QQuickWebEngineProfile* profile : profiles()) insertScripts(profile, m_userScripts);
}

void BrowserProfileWrap::download(QQuickWebEngineDownloadRequest* request)
{
    const QString folder = QStandardPaths::writableLocation(QStandardPaths::DownloadLocation);
    request->setDownloadDirectory(folder);
    request->accept();
    NotifierWrap::instance()->show(tr("Downloading %1").arg(request->downloadFileName()));

    connect(request, &QWebEngineDownloadRequest::isFinishedChanged, this, [request] {
        if (!request->isFinished()) return;
        if (request->state() == QWebEngineDownloadRequest::DownloadCompleted)
            NotifierWrap::instance()->show(tr("Downloaded %1 to %2").arg(request->downloadFileName(), request->downloadDirectory()));
        else if (request->state() == QWebEngineDownloadRequest::DownloadInterrupted)
            NotifierWrap::instance()->show(tr("Download failed: %1").arg(request->interruptReasonString()));
    });
}
