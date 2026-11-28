#include "bookmarkManagerWrap.h"

#include "bookmarkManager/bookmarkhtml.h"
#include "bookmarkStoreWrap.h"
#include "siteIconStoreWrap.h"
#include "common/persistence/textfile.h"
#include "qtConvert.h"
#include "common/url/urlutils.h"

#include <QDate>
#include <QDir>
#include <QFileInfo>
#include <functional>

BookmarkManagerWrap::BookmarkManagerWrap(QObject* parent)
    : BookmarkTreeWrap(parent)
{
}

int BookmarkManagerWrap::addFolder(int parentId, const QString& title)
{
    const QString name = title.trimmed();
    if (name.isEmpty()) return -1;
    const int id = BookmarkStoreWrap::instance()->change([&](BookmarkStore& s) {
        return s.addFolder(parentId, qtconvert::toStd(name), BookmarkStoreWrap::now());
    });
    if (id >= 0 && parentId != BookmarkStore::kRootId && !m_expanded.contains(parentId)) {
        m_expanded.insert(parentId);
        rebuild();
    }
    return id;
}

bool BookmarkManagerWrap::addBookmark(int parentId, const QString& title, const QString& address)
{
    const QUrl url = resolveAddress(address);
    if (url.isEmpty()) return false;
    const std::string target = qtconvert::toStd(url);
    const std::string name = title.trimmed().isEmpty() ? target : qtconvert::toStd(title.trimmed());
    const int id = BookmarkStoreWrap::instance()->change([&](BookmarkStore& s) {
        return s.addBookmark(parentId, name, target, BookmarkStoreWrap::now());
    });
    if (id >= 0 && parentId != BookmarkStore::kRootId && !m_expanded.contains(parentId)) {
        m_expanded.insert(parentId);
        rebuild();
    }
    return id >= 0;
}

bool BookmarkManagerWrap::edit(int id, const QString& title, const QString& address, int parentId)
{
    const BookmarkStore& store = BookmarkStoreWrap::instance()->store();
    const BookmarkStore::Node* node = store.find(id);
    if (!node || id == BookmarkStore::kRootId) return false;
    const QString name = title.trimmed();
    if (name.isEmpty()) return false;
    std::string target;
    if (!node->folder) {
        const QUrl url = resolveAddress(address);
        if (url.isEmpty()) return false;
        target = qtconvert::toStd(url);
    }
    const bool folder = node->folder;
    return BookmarkStoreWrap::instance()->change([&](BookmarkStore& s) {
        s.setTitle(id, qtconvert::toStd(name));
        if (!folder) s.setUrl(id, target);
        if (s.parentOf(id) != parentId && !s.move(id, parentId)) return false;
        return true;
    });
}

bool BookmarkManagerWrap::moveUp(int id)
{
    const BookmarkStore& store = BookmarkStoreWrap::instance()->store();
    const int index = store.indexOf(id);
    if (index <= 0) return false;
    const int parent = store.parentOf(id);
    return BookmarkStoreWrap::instance()->change([&](BookmarkStore& s) { return s.move(id, parent, index - 1); });
}

bool BookmarkManagerWrap::moveDown(int id)
{
    const BookmarkStore& store = BookmarkStoreWrap::instance()->store();
    const int index = store.indexOf(id);
    const int parent = store.parentOf(id);
    const BookmarkStore::Node* folder = store.find(parent);
    if (index < 0 || !folder || index + 1 >= int(folder->children.size())) return false;
    // The slot is counted before the move, so one past the next sibling.
    return BookmarkStoreWrap::instance()->change([&](BookmarkStore& s) { return s.move(id, parent, index + 2); });
}

QVariantList BookmarkManagerWrap::folderChoices(int movingId) const
{
    const BookmarkStore& store = BookmarkStoreWrap::instance()->store();
    const BookmarkStore::Node* moving = store.find(movingId);
    QVariantList list;
    for (int id : store.folderIds()) {
        // A folder cannot go into itself or anything inside it.
        if (moving && moving->folder) {
            bool inside = false;
            for (int current = id; current >= 0; current = store.parentOf(current))
                if (current == movingId) { inside = true; break; }
            if (inside) continue;
        }
        list.push_back(QVariantMap{{"id", id}, {"path", qtconvert::toQString(store.folderPath(id))}});
    }
    return list;
}

QUrl BookmarkManagerWrap::resolveAddress(const QString& text) const
{
    const std::string trimmed = urlutils::trim(qtconvert::toStd(text));
    if (trimmed.empty() || trimmed.find(' ') != std::string::npos) return {};
    return qtconvert::toQUrl(urlutils::hasScheme(trimmed) ? trimmed : "https://" + trimmed);
}

// ---------------------------------------------------------------- import / export

QString BookmarkManagerWrap::importFile(const QString& localPath)
{
    const auto text = textfile::read(localPath.toStdString());
    if (!text) return tr("Could not read %1.").arg(QFileInfo(localPath).fileName());
    auto tree = bookmarkhtml::read(*text);
    if (!tree) return tr("No bookmarks found in %1.").arg(QFileInfo(localPath).fileName());

    // As other browsers do: the file's bookmarks bar goes on the bar, the rest into "Imported <date>".
    const QString folderTitle = tr("Imported %1").arg(QDate::currentDate().toString(Qt::ISODate));
    const BookmarkStore::Imported result = BookmarkStoreWrap::instance()->change([&](BookmarkStore& s) {
        return s.import(std::move(*tree), qtconvert::toStd(folderTitle), qtconvert::toStd(tr("Imported")),
                        BookmarkStoreWrap::now());
    });
    const auto count = [this](int n) { return n == 1 ? tr("1 bookmark") : tr("%1 bookmarks").arg(n); };
    if (result.toBar > 0 && result.toFolder > 0)
        return tr("Imported %1 to the bookmarks bar and %2 into \"%3\".").arg(count(result.toBar), count(result.toFolder), folderTitle);
    if (result.toBar > 0) return tr("Imported %1 to the bookmarks bar.").arg(count(result.toBar));
    return tr("Imported %1 into \"%2\".").arg(count(result.toFolder), folderTitle);
}

QString BookmarkManagerWrap::exportFile(const QString& localPath)
{
    const std::string html = bookmarkhtml::write(BookmarkStoreWrap::instance()->store().root());
    if (!textfile::writeAtomic(localPath.toStdString(), html))
        return tr("Could not write %1.").arg(QFileInfo(localPath).fileName());
    const QString what = bookmarkCount() == 1 ? tr("1 bookmark") : tr("%1 bookmarks").arg(bookmarkCount());
    return tr("Exported %1 to %2.").arg(what, QFileInfo(localPath).fileName());
}

QString BookmarkManagerWrap::localPath(const QUrl& url) const
{
    return url.isLocalFile() ? url.toLocalFile() : url.toString();
}

QUrl BookmarkManagerWrap::fileUrl(const QString& localPath) const
{
    return QUrl::fromLocalFile(localPath);
}

QString BookmarkManagerWrap::homeFolder() const
{
    return QDir::homePath();
}

bool BookmarkManagerWrap::fileExists(const QString& localPath) const
{
    return QFileInfo(localPath).isFile();
}
