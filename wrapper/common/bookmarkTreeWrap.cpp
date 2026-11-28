#include "bookmarkTreeWrap.h"

#include "bookmarkStoreWrap.h"
#include "common/url/urlutils.h"
#include "qtConvert.h"
#include "siteIconStoreWrap.h"

#include <functional>

BookmarkTreeWrap::BookmarkTreeWrap(QObject* parent)
    : QAbstractListModel(parent)
{
    connect(BookmarkStoreWrap::instance(), &BookmarkStoreWrap::changed, this, &BookmarkTreeWrap::rebuild);
    connect(SiteIconStoreWrap::instance(), &SiteIconStoreWrap::changed, this, &BookmarkTreeWrap::rebuild);
    rebuild();
}

int BookmarkTreeWrap::rowCount(const QModelIndex& parent) const
{
    return parent.isValid() ? 0 : int(m_rows.size());
}

QVariant BookmarkTreeWrap::data(const QModelIndex& index, int role) const
{
    if (!index.isValid() || index.row() >= int(m_rows.size())) return {};
    const Row& row = m_rows[std::size_t(index.row())];
    const BookmarkStore::Node* node = BookmarkStoreWrap::instance()->store().find(row.id);
    if (!node) return {};
    switch (role) {
    case NodeIdRole: return node->id;
    case TitleRole: return qtconvert::toQString(node->title);
    case UrlRole: return qtconvert::toQString(node->url);
    case FolderRole: return node->folder;
    case DepthRole: return row.depth;
    case ExpandedRole: return m_expanded.contains(node->id);
    case EmptyRole:
        if (!node->folder) return false;
        if (!m_foldersOnly) return node->children.empty();
        return std::none_of(node->children.begin(), node->children.end(), [](const auto& c) { return c.folder; });
    case PlaceRole: return row.place;
    case IconRole:
        return node->folder ? QString() : SiteIconStoreWrap::instance()->iconFor(qtconvert::toQString(node->url)).toString();
    default: return {};
    }
}

QHash<int, QByteArray> BookmarkTreeWrap::roleNames() const
{
    return {
        {NodeIdRole, "nodeId"},
        {TitleRole, "title"},
        {UrlRole, "address"},
        {FolderRole, "folder"},
        {DepthRole, "depth"},
        {ExpandedRole, "expanded"},
        {EmptyRole, "empty"},
        {PlaceRole, "place"},
        {IconRole, "icon"},
    };
}

void BookmarkTreeWrap::rebuild()
{
    const BookmarkStore& store = BookmarkStoreWrap::instance()->store();
    std::vector<Row> rows;
    const std::string search = qtconvert::toStd(m_search.trimmed());
    if (!search.empty()) {
        const auto found = m_foldersOnly ? store.searchFolders(search) : store.search(search);
        for (int id : found)
            if (m_excludeId < 0 || !store.isInside(id, m_excludeId)) rows.push_back({id, 0, placeOf(store.parentOf(id))});
    } else {
        std::function<void(const BookmarkStore::Node&, int)> walk = [&](const BookmarkStore::Node& folder, int depth) {
            for (const auto& child : folder.children) {
                if (m_foldersOnly && !child.folder) continue;
                if (child.id == m_excludeId) continue;
                rows.push_back({child.id, depth, {}});
                if (child.folder && m_expanded.contains(child.id)) walk(child, depth + 1);
            }
        };
        walk(store.root(), 0);
    }
    beginResetModel();
    m_rows = std::move(rows);
    endResetModel();
    emit countsChanged();
}

void BookmarkTreeWrap::setSearch(const QString& text)
{
    if (text == m_search) return;
    m_search = text;
    emit searchChanged();
    rebuild();
}

void BookmarkTreeWrap::setFoldersOnly(bool on)
{
    if (on == m_foldersOnly) return;
    m_foldersOnly = on;
    emit foldersOnlyChanged();
    rebuild();
}

void BookmarkTreeWrap::setExcludeId(int id)
{
    if (id == m_excludeId) return;
    m_excludeId = id;
    emit foldersOnlyChanged();
    rebuild();
}

QVariantList BookmarkTreeWrap::shortFolderList(int current, int excluded) const
{
    QVariantList list;
    for (int id : BookmarkStoreWrap::instance()->store().shortFolderList(current, excluded))
        list.push_back(QVariantMap{{"id", id}, {"path", placeOf(id)}});
    return list;
}

bool BookmarkTreeWrap::moveInto(int id, int folderId)
{
    return BookmarkStoreWrap::instance()->change([&](BookmarkStore& s) {
        if (s.parentOf(id) == folderId) return true;
        if (!s.canMove(id, folderId)) return false;
        s.setLastFolder(folderId);
        return s.move(id, folderId);
    });
}

bool BookmarkTreeWrap::canDrop(int dragged, int target, int where) const
{
    return BookmarkStoreWrap::instance()->store().canDrop(dragged, target, BookmarkStore::Drop(where));
}

bool BookmarkTreeWrap::drop(int dragged, int target, int where)
{
    if (!canDrop(dragged, target, where)) return false;
    // Dropping inside a folder opens it, so the item shows where it went.
    if (where == int(BookmarkStore::Drop::Inside)) m_expanded.insert(target);
    return BookmarkStoreWrap::instance()->change(
        [&](BookmarkStore& s) { return s.drop(dragged, target, BookmarkStore::Drop(where)); });
}

int BookmarkTreeWrap::bookmarkCount() const
{
    return BookmarkStoreWrap::instance()->store().bookmarkCount();
}

int BookmarkTreeWrap::rootId() const
{
    return BookmarkStore::kRootId;
}

void BookmarkTreeWrap::toggleExpanded(int id)
{
    if (!isFolder(id)) return;
    if (m_expanded.contains(id)) m_expanded.remove(id);
    else m_expanded.insert(id);
    rebuild();
}

int BookmarkTreeWrap::parentOf(int id) const
{
    return BookmarkStoreWrap::instance()->store().parentOf(id);
}

QString BookmarkTreeWrap::titleOf(int id) const
{
    const BookmarkStore::Node* node = BookmarkStoreWrap::instance()->store().find(id);
    return node ? qtconvert::toQString(node->title) : QString();
}

QString BookmarkTreeWrap::urlOf(int id) const
{
    const BookmarkStore::Node* node = BookmarkStoreWrap::instance()->store().find(id);
    return node ? qtconvert::toQString(node->url) : QString();
}

bool BookmarkTreeWrap::isFolder(int id) const
{
    const BookmarkStore::Node* node = BookmarkStoreWrap::instance()->store().find(id);
    return node && node->folder;
}

bool BookmarkTreeWrap::isBar(int id) const
{
    return BookmarkStoreWrap::instance()->store().isBar(id);
}

QString BookmarkTreeWrap::placeOf(int folderId) const
{
    const BookmarkStore& store = BookmarkStoreWrap::instance()->store();
    if (folderId == BookmarkStore::kRootId) return tr("Other bookmarks");
    QString path = qtconvert::toQString(store.folderPath(folderId));
    const QString top = qtconvert::toQString(store.root().title) + " / ";
    if (path.startsWith(top)) path = path.mid(top.size());
    return path;
}

bool BookmarkTreeWrap::edit(int id, const QString& title, const QString& address)
{
    const BookmarkStore::Node* node = BookmarkStoreWrap::instance()->store().find(id);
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

bool BookmarkTreeWrap::remove(int id)
{
    m_expanded.remove(id);
    return BookmarkStoreWrap::instance()->change([id](BookmarkStore& s) { return s.remove(id); });
}
