#pragma once

#include <QObject>
#include <QQuickWebEngineProfile>
#include <QWebEngineScript>
#include <QtQml/qqmlregistration.h>

class QQuickWebEngineDownloadRequest;
class QQmlEngine;
class QJSEngine;

// The one browsing profile every tab uses (cookies, cache, history stay on disk).
// It carries the request filter (ad blocker + lite mode), the lite mode page script,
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

private:
    // Private, so QML builds the singleton through create() and shares instance().
    explicit BrowserProfileWrap(QObject* parent = nullptr);

    void updateLiteScript();
    // The user scripts that are on, as profile scripts (pages loaded after a change get them).
    void updateUserScripts();
    void download(QQuickWebEngineDownloadRequest* request);

    QQuickWebEngineProfile* m_profile = nullptr;
    QWebEngineScript m_liteScript;
    bool m_liteScriptInstalled = false;
    QString m_readableCss;
    QList<QWebEngineScript> m_userScripts;
};
