#pragma once

#include <QObject>
#include <QString>
#include <QTimer>
#include "common/historystore.h"

// The one history of the app, loaded from history.json and saved shortly after each change.
// Not a QML type: the tabs (recording visits) and the history tab reach it through instance().
class HistoryStoreWrap : public QObject {
    Q_OBJECT

public:
    static HistoryStoreWrap* instance();

    const HistoryStore& store() const noexcept { return m_store; }

    // Runs a change on the store; if it changed anything, tells everyone and schedules the save.
    template <typename Change>
    auto change(Change apply)
    {
        auto result = apply(m_store);
        if (result) {
            emit changed();
            m_saveTimer.start();
        }
        return result;
    }

    static long long now();

signals:
    void changed();

private:
    HistoryStoreWrap();
    void applyLimits();
    void save();

    HistoryStore m_store;
    QTimer m_saveTimer;
    QString m_path;
};
