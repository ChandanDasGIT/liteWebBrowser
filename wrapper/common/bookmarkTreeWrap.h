#pragma once

#include <QAbstractListModel>
#include <QSet>
#include <QString>
#include <QtQml/qqmlregistration.h>
#include <vector>

// The bookmarks as a tree for QML lists: one row per bookmark or folder, folders open and close, and a
// search shows the matching ones flat with their folder. Used by the bookmark manager, the bookmarks
// panel of the vertical sidebar and the folder picker of the star (foldersOnly).
class BookmarkTreeWrap : public QAbstractListModel {
    Q_OBJECT
    QML_ELEMENT

    Q_PROPERTY(QString search READ search WRITE setSearch NOTIFY searchChanged)
    Q_PROPERTY(bool foldersOnly READ foldersOnly WRITE setFoldersOnly NOTIFY foldersOnlyChanged)
    // A folder left out with everything inside it (the folder picker, while moving that folder).
    Q_PROPERTY(int excludeId READ excludeId WRITE setExcludeId NOTIFY foldersOnlyChanged)
    Q_PROPERTY(int bookmarkCount READ bookmarkCount NOTIFY countsChanged)
    Q_PROPERTY(int rowCount READ rows NOTIFY countsChanged)
    Q_PROPERTY(int rootId READ rootId CONSTANT)

public:
    enum Role {
        NodeIdRole = Qt::UserRole + 1,
        TitleRole,
        UrlRole,
        FolderRole,
        DepthRole,
        ExpandedRole,
        EmptyRole,
        PlaceRole,     // the folder path, shown under search results
        IconRole,      // the site's saved icon, or ""
    };
    Q_ENUM(Role)

    explicit BookmarkTreeWrap(QObject* parent = nullptr);

    int rowCount(const QModelIndex& parent = {}) const override;
    QVariant data(const QModelIndex& index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;

    QString search() const { return m_search; }
    void setSearch(const QString& text);
    bool foldersOnly() const { return m_foldersOnly; }
    void setFoldersOnly(bool on);
    int excludeId() const { return m_excludeId; }
    void setExcludeId(int id);
    int bookmarkCount() const;
    int rows() const { return int(m_rows.size()); }
    int rootId() const;

    Q_INVOKABLE void toggleExpanded(int id);
    Q_INVOKABLE int parentOf(int id) const;
    Q_INVOKABLE QString titleOf(int id) const;
    Q_INVOKABLE QString urlOf(int id) const;
    Q_INVOKABLE bool isFolder(int id) const;
    // The "Bookmarks bar" folder: it stays, first, under its name.
    Q_INVOKABLE bool isBar(int id) const;
    // "Bookmarks bar / Work" ("Other bookmarks" for the top level).
    Q_INVOKABLE QString placeOf(int folderId) const;
    // Renames an item (and changes a bookmark's address). False if not saved.
    Q_INVOKABLE bool edit(int id, const QString& title, const QString& address);
    Q_INVOKABLE bool remove(int id);

    // The edit boxes' short folder list, [{id, path}] (see BookmarkStore::shortFolderList).
    Q_INVOKABLE QVariantList shortFolderList(int current, int excluded) const;
    // Moves an item to the end of a folder (and remembers that folder as used). False if not allowed.
    Q_INVOKABLE bool moveInto(int id, int folderId);
    // Drag and drop: where 0 before, 1 inside (a folder), 2 after the target.
    Q_INVOKABLE bool canDrop(int dragged, int target, int where) const;
    Q_INVOKABLE bool drop(int dragged, int target, int where);

signals:
    void searchChanged();
    void foldersOnlyChanged();
    void countsChanged();

protected:
    void rebuild();
    QSet<int> m_expanded;

private:
    struct Row {
        int id = 0;
        int depth = 0;
        QString place;
    };

    std::vector<Row> m_rows;
    QString m_search;
    bool m_foldersOnly = false;
    int m_excludeId = -1;
};
