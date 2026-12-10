#pragma once

#include <QObject>
#include <QString>
#include <QUrl>
#include <QtQml/qqmlregistration.h>

// What a tab's web view asks of C++: the ad blocker's element hiding scripts, whether images
// load (lite mode), and how to open a page's new-window requests.
class BrowserViewWrap : public QObject {
    Q_OBJECT
    QML_ELEMENT

    Q_PROPERTY(bool autoLoadImages READ autoLoadImages NOTIFY liteChanged)
    Q_PROPERTY(QString collectScript READ collectScript CONSTANT)
    // A login form was sent with a password that is not saved yet: the "Save password?" bar.
    Q_PROPERTY(bool passwordOffered READ passwordOffered NOTIFY passwordOfferChanged)
    Q_PROPERTY(QString offeredSite READ offeredSite NOTIFY passwordOfferChanged)
    Q_PROPERTY(QString offeredUsername READ offeredUsername NOTIFY passwordOfferChanged)
    Q_PROPERTY(bool offeredUpdate READ offeredUpdate NOTIFY passwordOfferChanged)
    // In a private window: no history, no offers to save passwords.
    Q_PROPERTY(bool privateWindow MEMBER m_privateWindow NOTIFY privateWindowChanged)

public:
    explicit BrowserViewWrap(QObject* parent = nullptr);

    bool autoLoadImages() const;
    QString collectScript() const;

    // The script that hides this site's ads (empty if there is nothing to hide).
    Q_INVOKABLE QString cosmeticScript(const QUrl& pageUrl) const;
    // The script for the generic rules matching the page's classes and ids (from collectScript).
    Q_INVOKABLE QString genericScript(const QUrl& pageUrl, const QString& classes, const QString& ids) const;
    // A small window (sign-in pop-ups) rather than a tab, for WebEngineNewWindowRequest.destination.
    Q_INVOKABLE bool opensPopup(int destination) const;
    // The world the ad blocker's scripts run in, apart from the page's own scripts.
    Q_INVOKABLE int scriptWorld() const;
    // History: a page finished opening; its title arrived later.
    Q_INVOKABLE void recordVisit(const QUrl& url, const QString& title);
    Q_INVOKABLE void recordTitle(const QUrl& url, const QString& title);
    // The page shows this icon: bookmarked sites keep a copy for the bookmark lists.
    Q_INVOKABLE void noteSiteIcon(const QUrl& url, const QUrl& icon);

    // Saved passwords. The page scripts after a page opened ("" when there is nothing to run).
    Q_INVOKABLE QString passwordCaptureScript() const;
    Q_INVOKABLE QString passwordFillScript(const QUrl& url);
    // A console message of the page: true if it was the capture script's report (then it is not
    // the page's own message).
    Q_INVOKABLE bool takePasswordReport(const QUrl& url, const QString& message);
    Q_INVOKABLE void savePassword();
    Q_INVOKABLE void neverSavePassword();
    Q_INVOKABLE void dismissPassword();

    bool passwordOffered() const { return !m_offer.origin.isEmpty(); }
    QString offeredSite() const;
    QString offeredUsername() const { return m_offer.username; }
    bool offeredUpdate() const { return m_offer.update; }

signals:
    void passwordOfferChanged();
    void privateWindowChanged();
    void liteChanged();

private:
    struct Offer {
        QString origin;
        QString username;
        QString password;
        bool update = false;
    };
    void setOffer(Offer offer);
    Offer m_offer;
    bool m_privateWindow = false;
};
