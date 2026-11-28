#include "bookmarkStoreWrap.h"

#include "appSettingsWrap.h"
#include "notifierWrap.h"

#include <QCoreApplication>
#include <QDateTime>

BookmarkStoreWrap* BookmarkStoreWrap::instance()
{
    static BookmarkStoreWrap* store = new BookmarkStoreWrap;
    return store;
}

BookmarkStoreWrap::BookmarkStoreWrap()
    : m_path(AppSettingsWrap::dataFolder() + "/bookmarks.json")
{
    m_store.load(m_path.toStdString());
    // Imports made before the bookmarks bar existed: their bookmarks bar goes on the bar, once.
    const int moved = m_store.moveOldImportedBars(tr("Imported").toStdString(), now());
    m_store.save(m_path.toStdString());
    if (moved > 0) {
        const QString message = moved == 1 ? tr("Moved 1 imported bookmark to the bookmarks bar.")
                                            : tr("Moved %1 imported bookmarks to the bookmarks bar.").arg(moved);
        // Later: the window's toast may not exist yet while the bookmarks first load.
        QTimer::singleShot(1500, this, [message] { NotifierWrap::instance()->show(message); });
    }
    m_saveTimer.setSingleShot(true);
    m_saveTimer.setInterval(500);
    connect(&m_saveTimer, &QTimer::timeout, this, &BookmarkStoreWrap::save);
    connect(QCoreApplication::instance(), &QCoreApplication::aboutToQuit, this, [this] {
        if (m_saveTimer.isActive()) save();
    });
}

void BookmarkStoreWrap::save()
{
    m_saveTimer.stop();
    m_store.save(m_path.toStdString());
}

long long BookmarkStoreWrap::now()
{
    return QDateTime::currentSecsSinceEpoch();
}
