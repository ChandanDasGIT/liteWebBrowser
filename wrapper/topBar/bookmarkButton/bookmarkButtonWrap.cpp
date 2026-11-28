#include "bookmarkButtonWrap.h"

#include "bookmarkStoreWrap.h"
#include "notifierWrap.h"
#include "qtConvert.h"

BookmarkButtonWrap::BookmarkButtonWrap(QObject* parent)
    : QObject(parent)
{
    connect(BookmarkStoreWrap::instance(), &BookmarkStoreWrap::changed, this, &BookmarkButtonWrap::changed);
}

void BookmarkButtonWrap::setPageUrl(const QUrl& url)
{
    if (url == m_pageUrl) return;
    m_pageUrl = url;
    emit changed();
}

int BookmarkButtonWrap::bookmarkId() const
{
    return BookmarkStoreWrap::instance()->store().findUrl(qtconvert::toStd(m_pageUrl));
}

bool BookmarkButtonWrap::bookmarked() const
{
    return bookmarkId() >= 0;
}

bool BookmarkButtonWrap::canBookmark() const
{
    return BookmarkStore::isBookmarkable(qtconvert::toStd(m_pageUrl));
}

QString BookmarkButtonWrap::folderName(int folderId) const
{
    const BookmarkStore& store = BookmarkStoreWrap::instance()->store();
    if (folderId == BookmarkStore::kRootId) return tr("Other bookmarks");
    QString path = qtconvert::toQString(store.folderPath(folderId));
    const QString top = qtconvert::toQString(store.root().title) + " / ";
    return path.startsWith(top) ? path.mid(top.size()) : path;
}

QVariantList BookmarkButtonWrap::folderChoices() const
{
    const BookmarkStore& store = BookmarkStoreWrap::instance()->store();
    const int current = bookmarkId() >= 0 ? store.parentOf(bookmarkId()) : -1;
    QVariantList list;
    for (int id : store.shortFolderList(current, -1)) list.push_back(QVariantMap{{"id", id}, {"path", folderName(id)}});
    return list;
}

int BookmarkButtonWrap::startFolder() const
{
    const BookmarkStore& store = BookmarkStoreWrap::instance()->store();
    const int id = bookmarkId();
    return id >= 0 ? store.parentOf(id) : store.lastFolder();
}

QString BookmarkButtonWrap::startName(const QString& pageTitle) const
{
    const int id = bookmarkId();
    if (id >= 0) return qtconvert::toQString(BookmarkStoreWrap::instance()->store().find(id)->title);
    return pageTitle.trimmed().isEmpty() ? m_pageUrl.toString() : pageTitle.trimmed();
}

bool BookmarkButtonWrap::save(const QString& name, int folderId)
{
    if (!canBookmark()) return false;
    const std::string url = qtconvert::toStd(m_pageUrl);
    const std::string title = name.trimmed().isEmpty() ? url : qtconvert::toStd(name.trimmed());
    const int existing = bookmarkId();
    auto* store = BookmarkStoreWrap::instance();
    const bool ok = store->change([&](BookmarkStore& s) {
        if (!s.find(folderId) || !s.find(folderId)->folder) return false;
        s.setLastFolder(folderId);
        if (existing < 0) return s.addBookmark(folderId, title, url, BookmarkStoreWrap::now()) >= 0;
        s.setTitle(existing, title);
        return s.parentOf(existing) == folderId || s.move(existing, folderId);
    });
    if (ok) NotifierWrap::instance()->show(existing < 0 ? tr("Bookmark added") : tr("Bookmark saved"));
    return ok;
}

void BookmarkButtonWrap::remove()
{
    const int id = bookmarkId();
    if (id < 0) return;
    BookmarkStoreWrap::instance()->change([id](BookmarkStore& s) { return s.remove(id); });
    NotifierWrap::instance()->show(tr("Bookmark removed"));
}

int BookmarkButtonWrap::newFolder(int parentId, const QString& name)
{
    if (name.trimmed().isEmpty()) return -1;
    return BookmarkStoreWrap::instance()->change([&](BookmarkStore& s) {
        return s.addFolder(parentId, qtconvert::toStd(name.trimmed()), BookmarkStoreWrap::now());
    });
}
