#include "gmApiWrap.h"

#include "browserProfileWrap.h"
#include "qtConvert.h"
#include "userScriptStoreWrap.h"

#include <QClipboard>
#include <QGuiApplication>
#include <QMimeData>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QQuickWebEngineProfile>
#include <QTimer>

#include <memory>

namespace {

constexpr qint64 kMaxResponseBytes = 64 * 1024 * 1024;

// The script, if it exists, is on and was granted the function (its GM. name).
const UserScriptStore::Script* grantedScript(const QString& file, const char* function)
{
    const auto* script = UserScriptStoreWrap::instance()->store().find(file.toStdString());
    if (!script || !script->enabled) return nullptr;
    for (const auto& entry : gmrules::functions())
        if (std::string_view(entry.dotted) == function) return gmrules::granted(script->header, entry) ? script : nullptr;
    return nullptr;
}

} // namespace

GmApiWrap::GmApiWrap(QObject* parent)
    : QObject(parent)
{
}

GmApiWrap::~GmApiWrap()
{
    // The tab is gone: nobody waits for its requests any more.
    for (const auto& reply : std::as_const(m_pending))
        if (reply) {
            reply->disconnect(this);
            reply->abort();
            reply->deleteLater();
        }
}

void GmApiWrap::fail(const QString& id, const QString& error, const QString& message)
{
    emit requestDone(id, QVariantMap{{"error", error}, {"message", message}});
}

void GmApiWrap::request(const QString& id, const QString& file, const QString& pageUrl, const QVariantMap& options)
{
    const auto* script = grantedScript(file, "xmlHttpRequest");
    if (!script) return fail(id, "blocked", tr("GM.xmlHttpRequest is not granted to this script: add \"// @grant GM.xmlHttpRequest\" to its header."));

    QUrl url(options.value("url").toString());
    if (!url.isValid() || (url.scheme() != "https" && url.scheme() != "http"))
        return fail(id, "blocked", tr("GM.xmlHttpRequest can only reach http and https addresses, not %1").arg(url.toString()));
    const QString host = url.host();
    if (!gmrules::hostAllowed(script->header, host.toStdString(), QUrl(pageUrl).host().toStdString()))
        return fail(id, "blocked", tr("GM.xmlHttpRequest to %1 was blocked: add \"// @connect %1\" to the script's header.").arg(host));

    const QString user = options.value("user").toString();
    if (!user.isEmpty()) {
        url.setUserName(user);
        url.setPassword(options.value("password").toString());
    }
    QNetworkRequest request(url);
    if (QQuickWebEngineProfile* profile = BrowserProfileWrap::instance()->profile())
        request.setHeader(QNetworkRequest::UserAgentHeader, profile->httpUserAgent());
    const QVariantMap headers = options.value("headers").toMap();
    for (auto it = headers.begin(); it != headers.end(); ++it)
        request.setRawHeader(it.key().toUtf8(), it.value().toString().toUtf8());
    const QString redirect = options.value("redirect").toString();
    request.setAttribute(QNetworkRequest::RedirectPolicyAttribute,
                         redirect == "follow" || redirect.isEmpty() ? QNetworkRequest::NoLessSafeRedirectPolicy
                                                                    : QNetworkRequest::ManualRedirectPolicy);
    if (options.value("anonymous").toBool()) {
        request.setAttribute(QNetworkRequest::CookieLoadControlAttribute, QNetworkRequest::Manual);
        request.setAttribute(QNetworkRequest::CookieSaveControlAttribute, QNetworkRequest::Manual);
    }

    const QByteArray method = options.value("method").toString().toUpper().toLatin1();
    const QByteArray body = QByteArray::fromBase64(options.value("body").toString().toLatin1());
    QNetworkAccessManager* network = UserScriptStoreWrap::instance()->network();
    QNetworkReply* reply = method == "HEAD" ? network->head(request)
                         : method.isEmpty() || (method == "GET" && body.isEmpty()) ? network->get(request)
                         : network->sendCustomRequest(request, method, body);
    m_pending.insert(id, reply);

    const int timeout = options.value("timeout").toInt();
    auto timedOut = std::make_shared<bool>(false);
    if (timeout > 0)
        QTimer::singleShot(timeout, reply, [reply, timedOut] {
            *timedOut = true;
            reply->abort();
        });

    connect(reply, &QNetworkReply::finished, this, [this, reply, id, redirect, timedOut] {
        reply->deleteLater();
        if (!m_pending.contains(id)) return;       // aborted by the script
        m_pending.remove(id);
        if (*timedOut) return fail(id, "timeout", tr("The request timed out"));

        const QVariant statusValue = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute);
        if (!statusValue.isValid()) return fail(id, "network", reply->errorString());
        const int status = statusValue.toInt();
        if (redirect == "error" && status >= 300 && status < 400)
            return fail(id, "network", tr("The server redirected the request"));
        const QByteArray data = reply->isOpen() ? reply->read(kMaxResponseBytes + 1) : QByteArray();
        if (data.size() > kMaxResponseBytes) return fail(id, "network", tr("The answer is too big"));

        QString headers;
        for (const auto& [name, value] : reply->rawHeaderPairs())
            headers += QString::fromUtf8(name) + ": " + QString::fromUtf8(value) + "\r\n";
        emit requestDone(id, QVariantMap{
            {"status", status},
            {"statusText", reply->attribute(QNetworkRequest::HttpReasonPhraseAttribute).toString()},
            {"headers", headers},
            {"finalUrl", reply->url().toString()},
            {"body", QString::fromLatin1(data.toBase64())},
        });
    });
}

void GmApiWrap::abortRequest(const QString& id)
{
    const QPointer<QNetworkReply> reply = m_pending.take(id);
    if (reply) reply->abort();
}

void GmApiWrap::setValue(const QString& file, const QString& key, const QString& json)
{
    const bool granted = grantedScript(file, "setValue") || grantedScript(file, "deleteValue")
                      || grantedScript(file, "setValues") || grantedScript(file, "deleteValues");
    if (granted) UserScriptStoreWrap::instance()->setValue(file, key, json);
}

void GmApiWrap::setClipboard(const QString& file, const QString& text, bool html)
{
    if (!grantedScript(file, "setClipboard")) return;
    if (html) {
        auto* data = new QMimeData;
        data->setHtml(text);
        data->setText(text);
        QGuiApplication::clipboard()->setMimeData(data);
    } else {
        QGuiApplication::clipboard()->setText(text);
    }
}

void GmApiWrap::openInTab(const QString& file, const QString& url, bool background)
{
    if (!grantedScript(file, "openInTab")) return;
    const QUrl target(url);
    if (!target.isValid() || target.scheme() == "javascript") return;
    emit openTab(target, background);
}

void GmApiWrap::reportError(const QString& file, const QString& text)
{
    if (UserScriptStoreWrap::instance()->store().find(file.toStdString()))
        UserScriptStoreWrap::instance()->noteError(file, text.left(500));
}

void GmApiWrap::consoleMessage(int level, const QString& message, int line, const QString& source)
{
    // Only uncaught errors; scripts with GM functions report their own (with the right line).
    static const QString prefix = qtconvert::toQString(gmrules::sourceName(""));
    if (level < 2 || !source.startsWith(prefix) || !message.startsWith("Uncaught")) return;
    UserScriptStoreWrap* store = UserScriptStoreWrap::instance();
    for (const auto& script : store->store().scripts()) {
        if (gmrules::sourceName(script.file) != source.toStdString() || script.header.usesGm()) continue;
        std::vector<std::string_view> requireTexts;
        const auto sources = store->requireSources(script);
        for (const auto& text : sources) requireTexts.push_back(text);
        const long start = long(gmrules::plainScriptStart(script.source, script.header, requireTexts));
        const QString where = line >= start ? tr("line %1").arg(line - start + 1) : tr("in a @require file");
        store->noteError(qtconvert::toQString(script.file), (where + ": " + message).left(500));
        return;
    }
}
