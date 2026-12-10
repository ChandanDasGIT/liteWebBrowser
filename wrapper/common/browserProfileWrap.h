#pragma once

#include <QObject>
#include <QQuickWebEngineProfile>
#include <QWebEngineScript>
#include <QtQml/qqmlregistration.h>

class QQuickWebEngineDownloadRequest;
class QQmlEngine;
class QJSEngine;

// The browsing profile every tab of the main window uses (cookies, cache, history stay on disk),
// and one off-the-record profile per private window (kept in memory, gone with its window).
// Each carries the request filter (ad blocker + lite mode), the ad blocker's scriptlets, the lite
// mode and user scripts,
// and saves downloads to the Downloads folder.
// QML: WebEngineView { profile: BrowserProfileWrap.profile }
class BrowserProfileWrap : public QObject {
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON

    Q_PROPERTY(QQuickWebEngineProfile* profile READ profile CONSTANT)

public:
    // One profile shared by QML and C++ (the history tab clears its cookies and cache).
    static BrowserProfileWrap* instance();
    static BrowserProfileWrap* create(QQmlEngine*, QJSEngine*);

    QQuickWebEngineProfile* profile() const noexcept { return m_profile; }
    // A new off-the-record profile for a private window. The caller deletes it after the window.
    QQuickWebEngineProfile* newPrivateProfile();

private:
    // Private, so QML builds the singleton through create() and shares instance().
    explicit BrowserProfileWrap(QObject* parent = nullptr);

    void setUp(QQuickWebEngineProfile* profile);
    QList<QQuickWebEngineProfile*> profiles() const;
    void updateLiteScript();
    // The user scripts that are on, as profile scripts (pages loaded after a change get them).
    void updateUserScripts();
    // The ad blocker's scriptlets for the sites that get them, as profile scripts.
    void updateScriptletScripts();
    void download(QQuickWebEngineDownloadRequest* request);

    QQuickWebEngineProfile* m_profile = nullptr;
    QList<QQuickWebEngineProfile*> m_privateProfiles;
    // The lite mode script while lite mode is on (none or one).
    QList<QWebEngineScript> m_liteScripts;
    QString m_readableCss;
    QList<QWebEngineScript> m_userScripts;
    QList<QWebEngineScript> m_scriptletScripts;
};
