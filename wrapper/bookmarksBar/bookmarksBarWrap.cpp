#include "bookmarksBarWrap.h"

#include "bookmarkStoreWrap.h"
#include "siteIconStoreWrap.h"
#include "common/url/urlutils.h"
#include "qtConvert.h"

namespace {

QVariantMap entry(const BookmarkStore::Node& node)
{
    const QString address = qtconvert::toQString(node.url);
    return {{"id", node.id}, {"title", qtconvert::toQString(node.title)}, {"address", address},
            {"folder", node.folder},
            {"icon", node.folder ? QString() : SiteIconStoreWrap::instance()->iconFor(address).toString()}};
}

const BookmarkStore::Node& bar()
{
    const BookmarkStore& store = BookmarkStoreWrap::instance()->store();
    return *store.find(store.barId());
}

} // namespace

BookmarksBarWrap::BookmarksBarWrap(QObject* parent)
    : QAbstractListModel(parent)
{
    connect(BookmarkStoreWrap::instance(), &BookmarkStoreWrap::changed, this, &BookmarksBarWrap::reset);
    connect(SiteIconStoreWrap::instance(), &SiteIconStoreWrap::changed, this, &BookmarksBarWrap::reset);
}

void BookmarksBarWrap::reset()
{
    beginResetModel();
    endResetModel();
    emit countChanged();
}

int BookmarksBarWrap::rowCount(const QModelIndex& parent) const
{
    return parent.isValid() ? 0 : itemCount();
}

int BookmarksBarWrap::itemCount() const
{
    return int(bar().children.size());
}

QVariant BookmarksBarWrap::data(const QModelIndex& index, int role) const
{
    const auto& items = bar().children;
    if (!index.isValid() || index.row() >= int(items.size())) return {};
    const auto& node = items[std::size_t(index.row())];
    switch (role) {
    case NodeIdRole: return node.id;
    case TitleRole: return qtconvert::toQString(node.title);
    case UrlRole: return qtconvert::toQString(node.url);
    case FolderRole: return node.folder;
    case IconRole: return node.folder ? QString() : SiteIconStoreWrap::instance()->iconFor(qtconvert::toQString(node.url)).toString();
    default: return {};
    }
}

QHash<int, QByteArray> BookmarksBarWrap::roleNames() const
{
    return {{NodeIdRole, "nodeId"}, {TitleRole, "title"}, {UrlRole, "address"}, {FolderRole, "folder"}, {IconRole, "icon"}};
}

int BookmarksBarWrap::otherCount() const
{
    return int(BookmarkStoreWrap::instance()->store().root().children.size()) - 1;
}

QVariantList BookmarksBarWrap::otherItems() const
{
    QVariantList list;
    const auto& top = BookmarkStoreWrap::instance()->store().root().children;
    for (std::size_t i = 1; i < top.size(); ++i) list.push_back(entry(top[i]));
    return list;
}

QVariantList BookmarksBarWrap::childrenOf(int folderId) const
{
    QVariantList list;
    const BookmarkStore::Node* folder = BookmarkStoreWrap::instance()->store().find(folderId);
    if (!folder || !folder->folder) return list;
    for (const auto& child : folder->children) list.push_back(entry(child));
    return list;
}

QVariantList BookmarksBarWrap::itemsFrom(int index) const
{
    QVariantList list;
    const auto& items = bar().children;
    for (int i = std::max(0, index); i < int(items.size()); ++i) list.push_back(entry(items[std::size_t(i)]));
    return list;
}

bool BookmarksBarWrap::isFolder(int id) const
{
    const auto* node = BookmarkStoreWrap::instance()->store().find(id);
    return node && node->folder;
}

QString BookmarksBarWrap::titleOf(int id) const
{
    const auto* node = BookmarkStoreWrap::instance()->store().find(id);
    return node ? qtconvert::toQString(node->title) : QString();
}

QString BookmarksBarWrap::urlOf(int id) const
{
    const auto* node = BookmarkStoreWrap::instance()->store().find(id);
    return node ? qtconvert::toQString(node->url) : QString();
}

bool BookmarksBarWrap::edit(int id, const QString& title, const QString& address)
{
    const auto* node = BookmarkStoreWrap::instance()->store().find(id);
    if (!node || title.trimmed().isEmpty()) return false;
    std::string url;
    if (!node->folder) {
        url = urlutils::trim(qtconvert::toStd(address));
        if (url.empty() || url.find(' ') != std::string::npos) return false;
        if (!urlutils::hasScheme(url)) url = "https://" + url;
    }
    const bool folder = node->folder;
    BookmarkStoreWrap::instance()->change([&](BookmarkStore& s) {
        s.setTitle(id, qtconvert::toStd(title.trimmed()));
        if (!folder) s.setUrl(id, url);
        return true;
    });
    return true;
}

void BookmarksBarWrap::remove(int id)
{
    BookmarkStoreWrap::instance()->change([id](BookmarkStore& s) { return s.remove(id); });
}

bool BookmarksBarWrap::canDrop(int dragged, int target, int where) const
{
    return BookmarkStoreWrap::instance()->store().canDrop(dragged, target, BookmarkStore::Drop(where));
}

bool BookmarksBarWrap::drop(int dragged, int target, int where)
{
    if (!canDrop(dragged, target, where)) return false;
    return BookmarkStoreWrap::instance()->change(
        [&](BookmarkStore& s) { return s.drop(dragged, target, BookmarkStore::Drop(where)); });
}
