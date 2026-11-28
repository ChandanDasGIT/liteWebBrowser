#pragma once

#include <QObject>
#include <QSet>
#include <QString>
#include <QUrl>

class QQmlEngine;

// The icons of bookmarked sites, kept as small PNG files in the data folder's "site-icons" folder:
// the web engine serves an icon only while a page of that site is open, so it is copied then. Only
// sites with a bookmark get one. Not a QML type: the web views and the bookmark lists use instance().
class SiteIconStoreWrap : public QObject {
    Q_OBJECT

public:
    static SiteIconStoreWrap* instance();

    // The saved icon of the page's site as a file address, or empty.
    QUrl iconFor(const QString& pageUrl) const;
    // A page shows this icon (WebEngineView.icon): keep a copy if its site has a bookmark.
    void note(QQmlEngine* engine, const QUrl& pageUrl, const QUrl& icon);

signals:
    void changed();

private:
    SiteIconStoreWrap();

    QString m_folder;
    QSet<QString> m_files;
};
