#pragma once

#include <QObject>
#include <QUrl>
#include <QVariantList>
#include <QtQml/qqmlregistration.h>

// The star in the url bar: whether the page is bookmarked, and the box that asks for the bookmark's
// name and folder before adding it (also Ctrl+D), or changes / removes an existing one.
class BookmarkButtonWrap : public QObject {
    Q_OBJECT
    QML_ELEMENT

    Q_PROPERTY(QUrl pageUrl READ pageUrl WRITE setPageUrl NOTIFY changed)
    Q_PROPERTY(bool bookmarked READ bookmarked NOTIFY changed)
    Q_PROPERTY(bool canBookmark READ canBookmark NOTIFY changed)

public:
    explicit BookmarkButtonWrap(QObject* parent = nullptr);

    QUrl pageUrl() const { return m_pageUrl; }
    void setPageUrl(const QUrl& url);
    bool bookmarked() const;
    bool canBookmark() const;

    // The box's short folder list, [{id, path}]: Bookmarks bar, Other bookmarks, the folders used
    // lately, and (when it is none of those) the folder the page's bookmark is in. Other folders are
    // chosen through the folder picker.
    Q_INVOKABLE QVariantList folderChoices() const;
    // How a folder is named in the box: "Other bookmarks", "Bookmarks bar", "Bookmarks bar / Work".
    Q_INVOKABLE QString folderName(int folderId) const;
    // The folder the box starts on: the page's bookmark's folder, else the folder used last.
    Q_INVOKABLE int startFolder() const;
    // The name the box starts with: the bookmark's name, else the page title.
    Q_INVOKABLE QString startName(const QString& pageTitle) const;
    // Adds the bookmark, or renames / moves the existing one. False if nothing could be saved.
    Q_INVOKABLE bool save(const QString& name, int folderId);
    Q_INVOKABLE void remove();
    // A new folder inside parentId; returns its id, -1 for an empty name.
    Q_INVOKABLE int newFolder(int parentId, const QString& name);

signals:
    void changed();

private:
    int bookmarkId() const;

    QUrl m_pageUrl;
};
