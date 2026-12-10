#pragma once

#include <QHash>
#include <QObject>
#include <QString>
#include <QStringList>
#include <QUrl>
#include <QWebEngineUrlRequestInterceptor>
#include "common/requestFilter/requestfilter.h"
#include "common/requestFilter/ublockscriptlets.h"

#include <functional>
#include <optional>

class QNetworkAccessManager;

// Sees every request of every tab (installed on the browsing profile) and asks the backend's
// RequestFilter whether it loads. Also keeps the ad blocker's filter lists: loads them from the
// data folder, downloads missing or old ones, and builds the engine off the UI thread. And keeps
// uBlock Origin's scriptlets: converts the carried release once, and fetches newer releases.
// Not a QML type: the shield, lite mode and Settings wrappers reach it through instance().
class RequestFilterWrap : public QWebEngineUrlRequestInterceptor {
    Q_OBJECT

public:
    static RequestFilterWrap* instance();

    void interceptRequest(QWebEngineUrlRequestInfo& info) override;

    // Ads and trackers blocked on the page now open on this site (since its last page load).
    int blockedOn(const QString& site) const { return m_blocked.value(site); }
    bool shieldsUpFor(const QUrl& pageUrl) const;
    // The engine's own user agent, before the profile cleaned it.
    void setEngineUserAgent(const QString& userAgent) { m_engineUserAgent = userAgent.toStdString(); }

    QString cosmeticCss(const QUrl& pageUrl) const;
    QString genericCss(const QUrl& pageUrl, const QString& classes, const QString& ids) const;
    std::vector<RequestFilter::SiteScript> scriptletScripts() const { return m_filter.scriptletScripts(); }

    bool available() const;          // built with the ad blocker
    bool ready() const { return m_filter.hasEngine(); }
    bool busy() const { return m_busy; }
    QString status() const { return m_status; }
    QString scriptletStatus() const;

    // Downloads the enabled lists (all of them when force is true, else only missing or old ones),
    // then rebuilds the engine. Also checks for newer scriptlets when due (or forced).
    void updateLists(bool force);

signals:
    void blockedCountChanged(const QString& site);
    void statusChanged();
    void engineChanged();
    // The engine or the Shields settings changed: scriptletScripts() may differ.
    void scriptletsChanged();
    void scriptletStatusChanged();

private:
    explicit RequestFilterWrap(QObject* parent = nullptr);

    void applySettings();
    void rebuildEngine();
    void downloadNext();
    void setStatus(const QString& status, bool busy);
    void flushBlockedTotal();
    QString listPath(const std::string& id) const;

    // The carried release, converted when there is no converted set; then the engine is built.
    void startScriptlets();
    void updateScriptlets(bool force);
    void fetchNextScriptletFile();
    void endScriptletUpdate(std::string error);
    // Loads a folder of uBlock Origin's files in a hidden page and hands the result to done.
    void convertScriptlets(const QString& folder, std::function<void(const ublockscriptlets::Converted&)> done);
    void installScriptlets(const ublockscriptlets::Converted& converted, const std::string& version);

    RequestFilter m_filter;
    QHash<QString, int> m_blocked;
    int m_unsavedBlocked = 0;

    QNetworkAccessManager* m_network = nullptr;
    QStringList m_downloadQueue;
    int m_downloadTotal = 0;
    int m_downloadFailures = 0;
    bool m_busy = false;
    bool m_building = false;
    bool m_rebuildAgain = false;
    QString m_status;
    std::string m_engineUserAgent;

    bool m_scriptletsBusy = false;
    std::string m_scriptletVersion;                 // the release being fetched
    std::optional<ublockscriptlets::Fetch> m_fetch;
    std::string m_scriptletError;
};
