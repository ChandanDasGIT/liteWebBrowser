#pragma once

#include <QObject>
#include <QString>
#include <QTimer>
#include "common/bookmarkstore.h"

// The one bookmark store of the app, loaded from bookmarks.json and saved shortly after each change.
// Not a QML type: the url bar's star and the bookmark manager reach it through instance().
class BookmarkStoreWrap : public QObject {
    Q_OBJECT

public:
    static BookmarkStoreWrap* instance();

    const BookmarkStore& store() const noexcept { return m_store; }

    // Runs a change on the store, then tells everyone and schedules the save.
    template <typename Change>
    auto change(Change apply)
    {
        auto result = apply(m_store);
        emit changed();
        m_saveTimer.start();
        return result;
    }

    static long long now();

signals:
    void changed();

private:
    BookmarkStoreWrap();
    void save();

    BookmarkStore m_store;
    QTimer m_saveTimer;
    QString m_path;
};
