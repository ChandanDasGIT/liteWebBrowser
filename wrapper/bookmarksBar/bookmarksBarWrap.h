#pragma once

#include <QAbstractListModel>
#include <QString>
#include <QVariantList>
#include <QtQml/qqmlregistration.h>

// The bookmarks bar: the "Bookmarks bar" folder's items as buttons, the contents of folders for
// their menus, and editing or deleting an item from the bar.
class BookmarksBarWrap : public QAbstractListModel {
    Q_OBJECT
    QML_ELEMENT

    Q_PROPERTY(int itemCount READ itemCount NOTIFY countChanged)
    // How many items "Other bookmarks" (everything not on the bar) holds.
    Q_PROPERTY(int otherCount READ otherCount NOTIFY countChanged)

public:
    enum Role { NodeIdRole = Qt::UserRole + 1, TitleRole, UrlRole, FolderRole, IconRole };
    Q_ENUM(Role)

    explicit BookmarksBarWrap(QObject* parent = nullptr);

    int rowCount(const QModelIndex& parent = {}) const override;
    QVariant data(const QModelIndex& index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;
    int itemCount() const;
    int otherCount() const;

    // A folder's contents for its menu: [{id, title, address, folder, icon}] (icon: the site's saved
    // icon, or "").
    Q_INVOKABLE QVariantList childrenOf(int folderId) const;
    // The bar's items from this position on (for the » menu), in the same form.
    Q_INVOKABLE QVariantList itemsFrom(int index) const;
    // Everything not on the bar: the top level of the bookmarks without the bar folder.
    Q_INVOKABLE QVariantList otherItems() const;
    Q_INVOKABLE bool isFolder(int id) const;
    Q_INVOKABLE QString titleOf(int id) const;
    Q_INVOKABLE QString urlOf(int id) const;
    // Renames (and for a bookmark changes the address of) an item. False if not saved.
    Q_INVOKABLE bool edit(int id, const QString& title, const QString& address);
    Q_INVOKABLE void remove(int id);
    // Dragging on the bar: where 0 before, 1 inside (a folder), 2 after the target.
    Q_INVOKABLE bool canDrop(int dragged, int target, int where) const;
    Q_INVOKABLE bool drop(int dragged, int target, int where);

signals:
    void countChanged();

private:
    void reset();
};
