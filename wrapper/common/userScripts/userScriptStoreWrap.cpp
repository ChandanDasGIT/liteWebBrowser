#include "userScriptStoreWrap.h"

#include "appSettingsWrap.h"
#include "browserProfileWrap.h"
#include "qtConvert.h"

#include <QDir>
#include <QFile>
#include <QNetworkAccessManager>
#include <QNetworkCookieJar>
#include <QNetworkReply>
#include <QQuickWebEngineProfile>
#include <QSaveFile>
#include <QWebEngineCookieStore>

namespace {

// The browser's cookies, mirrored for the scripts' requests.
class MirrorJar : public QNetworkCookieJar {
public:
    using QNetworkCookieJar::QNetworkCookieJar;
    void add(const QNetworkCookie& cookie) { insertCookie(cookie); }
    void drop(const QNetworkCookie& cookie) { deleteCookie(cookie); }
};

constexpr qint64 kMaxRequireBytes = 16 * 1024 * 1024;

} // namespace

UserScriptStoreWrap* UserScriptStoreWrap::instance()
{
    static UserScriptStoreWrap* store = new UserScriptStoreWrap;
    return store;
}

UserScriptStoreWrap::UserScriptStoreWrap()
    : m_folder(AppSettingsWrap::dataFolder() + "/userscripts")
    , m_statePath(AppSettingsWrap::dataFolder() + "/userscripts.json")
    , m_valuesPath(AppSettingsWrap::dataFolder() + "/userscript-values.json")
{
    QDir().mkpath(m_folder);
    m_store.load(m_folder.toStdString(), m_statePath.toStdString());
    m_values.load(m_valuesPath.toStdString());
    // Editors often save by writing a new file and renaming it over the old one: wait for the dust.
    m_reloadTimer.setSingleShot(true);
    m_reloadTimer.setInterval(300);
    connect(&m_reloadTimer, &QTimer::timeout, this, &UserScriptStoreWrap::reload);
    connect(&m_watcher, &QFileSystemWatcher::directoryChanged, &m_reloadTimer, qOverload<>(&QTimer::start));
    connect(&m_watcher, &QFileSystemWatcher::fileChanged, &m_reloadTimer, qOverload<>(&QTimer::start));
    // Scripts can set many values in a row: save (and reinstall) once they are done.
    m_valuesTimer.setSingleShot(true);
    m_valuesTimer.setInterval(500);
    connect(&m_valuesTimer, &QTimer::timeout, this, [this] {
        m_values.save(m_valuesPath.toStdString());
        emit valuesChanged();
    });
    watch();
    // After the start, so the downloads do not hold it up.
    QTimer::singleShot(0, this, &UserScriptStoreWrap::fetchMissing);
}

void UserScriptStoreWrap::watch()
{
    if (!m_watcher.files().isEmpty()) m_watcher.removePaths(m_watcher.files());
    if (!m_watcher.directories().contains(m_folder)) m_watcher.addPath(m_folder);
    QStringList files;
    for (const auto& script : m_store.scripts()) files << m_folder + "/" + qtconvert::toQString(script.file);
    if (!files.isEmpty()) m_watcher.addPaths(files);
}

void UserScriptStoreWrap::reload()
{
    // A script whose source changed loses its old error.
    QHash<QString, std::string> before;
    for (const auto& script : m_store.scripts()) before.insert(qtconvert::toQString(script.file), script.source);
    m_store.load(m_folder.toStdString(), m_statePath.toStdString());
    bool errorsCleared = false;
    for (auto it = m_errors.begin(); it != m_errors.end();) {
        const auto* script = m_store.find(it.key().toStdString());
        if (!script || script->source != before.value(it.key())) {
            it = m_errors.erase(it);
            errorsCleared = true;
        } else {
            ++it;
        }
    }
    watch();
    fetchMissing();
    emit changed();
    if (errorsCleared) emit errorsChanged();
}

bool UserScriptStoreWrap::setEnabled(const QString& file, bool enabled)
{
    if (!m_store.setEnabled(file.toStdString(), enabled)) return false;
    m_store.saveState(m_statePath.toStdString());
    emit changed();
    return true;
}

QString UserScriptStoreWrap::write(const QString& file, const QString& source)
{
    const std::string written = m_store.write(m_folder.toStdString(), file.toStdString(), source.toStdString());
    if (written.empty()) return {};
    watch();
    clearError(qtconvert::toQString(written));
    fetchMissing();
    emit changed();
    return qtconvert::toQString(written);
}

bool UserScriptStoreWrap::remove(const QString& file)
{
    if (!m_store.remove(m_folder.toStdString(), file.toStdString())) return false;
    m_store.saveState(m_statePath.toStdString());
    // A deleted script's stored values go with it.
    std::vector<std::string> files;
    for (const auto& script : m_store.scripts()) files.push_back(script.file);
    if (m_values.keepOnly(files)) m_values.save(m_valuesPath.toStdString());
    clearError(file);
    watch();
    emit changed();
    return true;
}

// ---------------------------------------------------------------- @require files

QString UserScriptStoreWrap::requirePath(const std::string& url) const
{
    return m_folder + "/required/" + qtconvert::toQString(gmrules::requireFileName(url));
}

bool UserScriptStoreWrap::requiresReady(const UserScriptStore::Script& script) const
{
    for (const auto& url : script.header.requireUrls)
        if (!QFile::exists(requirePath(url))) return false;
    return true;
}

std::vector<std::string> UserScriptStoreWrap::requireSources(const UserScriptStore::Script& script) const
{
    std::vector<std::string> sources;
    for (const auto& url : script.header.requireUrls) {
        QFile file(requirePath(url));
        sources.push_back(file.open(QIODevice::ReadOnly) ? file.readAll().toStdString() : std::string());
    }
    return sources;
}

QString UserScriptStoreWrap::requireProblem(const QString& file) const
{
    const auto* script = m_store.find(file.toStdString());
    if (!script) return {};
    QStringList problems;
    for (const auto& url : script->header.requireUrls) {
        if (QFile::exists(requirePath(url))) continue;
        const QString address = qtconvert::toQString(url);
        if (m_fetching.contains(address))
            problems << tr("Downloading %1…").arg(address);
        else if (m_fetchErrors.contains(address))
            problems << tr("Could not download %1: %2").arg(address, m_fetchErrors.value(address));
        else
            problems << tr("Missing %1").arg(address);
    }
    return problems.join('\n');
}

void UserScriptStoreWrap::retryRequires(const QString& file)
{
    const auto* script = m_store.find(file.toStdString());
    if (!script) return;
    for (const auto& url : script->header.requireUrls) m_fetchErrors.remove(qtconvert::toQString(url));
    fetchMissing();
    emit changed();
}

// Downloads every @require file that is not here yet (a failed one waits for Retry).
void UserScriptStoreWrap::fetchMissing()
{
    for (const auto& script : m_store.scripts())
        for (const auto& url : script.header.requireUrls) {
            const QString address = qtconvert::toQString(url);
            if (QFile::exists(requirePath(url)) || m_fetching.contains(address) || m_fetchErrors.contains(address)) continue;
            fetch(address);
        }
}

void UserScriptStoreWrap::fetch(const QString& address)
{
    const QUrl url(address);
    if (url.scheme() != "https" && url.scheme() != "http") {
        m_fetchErrors.insert(address, tr("only http and https addresses can be downloaded"));
        return;
    }
    m_fetching.insert(address);
    QNetworkRequest request(url);
    request.setAttribute(QNetworkRequest::RedirectPolicyAttribute, QNetworkRequest::NoLessSafeRedirectPolicy);
    request.setTransferTimeout(30000);
    if (QQuickWebEngineProfile* profile = BrowserProfileWrap::instance()->profile())
        request.setHeader(QNetworkRequest::UserAgentHeader, profile->httpUserAgent());
    QNetworkReply* reply = network()->get(request);
    connect(reply, &QNetworkReply::finished, this, [this, reply, address] {
        reply->deleteLater();
        m_fetching.remove(address);
        const int status = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
        const QByteArray body = reply->isOpen() ? reply->read(kMaxRequireBytes + 1) : QByteArray();
        if (reply->error() != QNetworkReply::NoError) {
            m_fetchErrors.insert(address, reply->errorString());
        } else if (status >= 400) {
            m_fetchErrors.insert(address, tr("the server answered %1").arg(status));
        } else if (body.size() > kMaxRequireBytes) {
            m_fetchErrors.insert(address, tr("the file is too big"));
        } else {
            QDir().mkpath(m_folder + "/required");
            QSaveFile file(requirePath(address.toStdString()));
            if (!file.open(QIODevice::WriteOnly) || file.write(body) != body.size() || !file.commit())
                m_fetchErrors.insert(address, tr("it could not be saved"));
        }
        emit changed();
    });
}

// ---------------------------------------------------------------- values and errors

void UserScriptStoreWrap::setValue(const QString& file, const QString& key, const QString& valueJson)
{
    const bool done = valueJson.isEmpty() ? m_values.remove(file.toStdString(), key.toStdString())
                                          : m_values.set(file.toStdString(), key.toStdString(), valueJson.toStdString());
    if (done) m_valuesTimer.start();
}

void UserScriptStoreWrap::noteError(const QString& file, const QString& text)
{
    if (m_errors.value(file) == text) return;
    m_errors.insert(file, text);
    emit errorsChanged();
}

void UserScriptStoreWrap::clearError(const QString& file)
{
    if (m_errors.remove(file) > 0) emit errorsChanged();
}

// ---------------------------------------------------------------- network

QNetworkAccessManager* UserScriptStoreWrap::network()
{
    if (m_network) return m_network;
    m_network = new QNetworkAccessManager(this);
    auto* jar = new MirrorJar(m_network);
    m_network->setCookieJar(jar);
    jar->setParent(m_network);
    if (QQuickWebEngineProfile* profile = BrowserProfileWrap::instance()->profile()) {
        QWebEngineCookieStore* cookies = profile->cookieStore();
        connect(cookies, &QWebEngineCookieStore::cookieAdded, jar, [jar](const QNetworkCookie& c) { jar->add(c); });
        connect(cookies, &QWebEngineCookieStore::cookieRemoved, jar, [jar](const QNetworkCookie& c) { jar->drop(c); });
        cookies->loadAllCookies();
    }
    return m_network;
}
