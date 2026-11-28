#pragma once

#include <QHash>
#include <QObject>
#include <QString>
#include <QStringList>
#include <QUrl>
#include <QWebEngineUrlRequestInterceptor>
#include "common/requestFilter/requestfilter.h"

class QNetworkAccessManager;

// Sees every request of every tab (installed on the browsing profile) and asks the backend's
// RequestFilter whether it loads. Also keeps the ad blocker's filter lists: loads them from the
// data folder, downloads missing or old ones, and builds the engine off the UI thread.
// Not a QML type: the shield, lite mode and Settings wrappers reach it through instance().
class RequestFilterWrap : public QWebEngineUrlRequestInterceptor {
    Q_OBJECT

public:
    static RequestFilterWrap* instance();

    void interceptRequest(QWebEngineUrlRequestInfo& info) override;

    // Ads and trackers blocked on the page now open on this site (since its last page load).
    int blockedOn(const QString& site) const { return m_blocked.value(site); }
    bool shieldsUpFor(const QUrl& pageUrl) const;

    QString cosmeticCss(const QUrl& pageUrl) const;
    QString genericCss(const QUrl& pageUrl, const QString& classes, const QString& ids) const;

    bool available() const;          // built with the ad blocker
    bool ready() const { return m_filter.hasEngine(); }
    bool busy() const { return m_busy; }
    QString status() const { return m_status; }

    // Downloads the enabled lists (all of them when force is true, else only missing or old ones),
    // then rebuilds the engine.
    void updateLists(bool force);

signals:
    void blockedCountChanged(const QString& site);
    void statusChanged();
    void engineChanged();

private:
    explicit RequestFilterWrap(QObject* parent = nullptr);

    void applySettings();
    void rebuildEngine();
    void downloadNext();
    void setStatus(const QString& status, bool busy);
    void flushBlockedTotal();
    QString listPath(const std::string& id) const;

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
};
