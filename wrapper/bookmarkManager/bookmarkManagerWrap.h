#pragma once

#include "bookmarkTreeWrap.h"
#include <QSet>
#include <QString>
#include <QUrl>
#include <QVariantList>
#include <QtQml/qqmlregistration.h>
#include <vector>

// The bookmark manager tab: the shared bookmark tree (folders open and close; a search shows the
// matching bookmarks only) plus adding, moving, and import / export of bookmark files.
class BookmarkManagerWrap : public BookmarkTreeWrap {
    Q_OBJECT
    QML_ELEMENT

public:
    explicit BookmarkManagerWrap(QObject* parent = nullptr);

    // Each returns false when nothing could be done (an empty name, an unknown folder, ...).
    Q_INVOKABLE int addFolder(int parentId, const QString& title);
    Q_INVOKABLE bool addBookmark(int parentId, const QString& title, const QString& address);
    // Folders ignore the address. A new parent moves it to the end of that folder.
    Q_INVOKABLE bool edit(int id, const QString& title, const QString& address, int parentId);
    Q_INVOKABLE bool moveUp(int id);
    Q_INVOKABLE bool moveDown(int id);
    // [{id, path}] of every folder a bookmark or folder may go into (a folder never into itself).
    Q_INVOKABLE QVariantList folderChoices(int movingId) const;
    // A typed address as saved ("example.com" -> "https://example.com"); empty if it is no address.
    Q_INVOKABLE QUrl resolveAddress(const QString& text) const;

    // Import / export. The message says how it went, for the toast.
    Q_INVOKABLE QString importFile(const QString& localPath);
    Q_INVOKABLE QString exportFile(const QString& localPath);
    // The file picker's helpers.
    Q_INVOKABLE QString localPath(const QUrl& url) const;
    Q_INVOKABLE QUrl fileUrl(const QString& localPath) const;
    Q_INVOKABLE QString homeFolder() const;
    Q_INVOKABLE bool fileExists(const QString& localPath) const;
};
