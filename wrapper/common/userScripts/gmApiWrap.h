#pragma once

#include <QHash>
#include <QObject>
#include <QPointer>
#include <QString>
#include <QUrl>
#include <QVariantMap>
#include <QtQml/qqmlregistration.h>

class QNetworkReply;

// What user scripts with @grant reach through Qt WebChannel: one per tab, in its view's channel
// as "liteweb". The scripts run in their own world (kWorld), which pages cannot see; every call
// names its script, and only a script that was granted that function gets it.
class GmApiWrap : public QObject {
    Q_OBJECT
    QML_ELEMENT

    Q_PROPERTY(int world READ world CONSTANT)

public:
    static constexpr int kWorld = 3;

    explicit GmApiWrap(QObject* parent = nullptr);
    ~GmApiWrap() override;

    int world() const { return kWorld; }

    // GM.xmlHttpRequest: the answer comes as requestDone(id, result). options: method, url, headers,
    // body (base64), timeout (ms), anonymous, redirect ("follow", "manual", "error"), user, password.
    // result: status, statusText, headers, finalUrl, body (base64); or error ("network", "timeout",
    // "blocked") with message.
    Q_INVOKABLE void request(const QString& id, const QString& file, const QString& pageUrl, const QVariantMap& options);
    Q_INVOKABLE void abortRequest(const QString& id);
    // GM_setValue; json "" deletes.
    Q_INVOKABLE void setValue(const QString& file, const QString& key, const QString& json);
    Q_INVOKABLE void setClipboard(const QString& file, const QString& text, bool html);
    Q_INVOKABLE void openInTab(const QString& file, const QString& url, bool background);
    Q_INVOKABLE void reportError(const QString& file, const QString& text);
    // From the view's console: an error a user script did not catch (any script, GM or not).
    Q_INVOKABLE void consoleMessage(int level, const QString& message, int line, const QString& source);

signals:
    void requestDone(const QString& id, const QVariantMap& result);
    void openTab(const QUrl& url, bool background);

private:
    void fail(const QString& id, const QString& error, const QString& message);

    QHash<QString, QPointer<QNetworkReply>> m_pending;
};
