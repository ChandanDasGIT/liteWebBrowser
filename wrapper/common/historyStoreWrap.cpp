#include "historyStoreWrap.h"

#include "appSettingsWrap.h"

#include <QCoreApplication>
#include <QDateTime>

HistoryStoreWrap* HistoryStoreWrap::instance()
{
    static HistoryStoreWrap* store = new HistoryStoreWrap;
    return store;
}

HistoryStoreWrap::HistoryStoreWrap()
    : m_path(AppSettingsWrap::dataFolder() + "/history.json")
{
    m_store.load(m_path.toStdString());
    m_saveTimer.setSingleShot(true);
    m_saveTimer.setInterval(2000);
    connect(&m_saveTimer, &QTimer::timeout, this, &HistoryStoreWrap::save);
    connect(QCoreApplication::instance(), &QCoreApplication::aboutToQuit, this, [this] {
        if (m_saveTimer.isActive()) save();
    });
    // The age limit applies at start and whenever Settings change it.
    connect(AppSettingsWrap::instance(), &AppSettingsWrap::changed, this, &HistoryStoreWrap::applyLimits);
    applyLimits();
}

void HistoryStoreWrap::applyLimits()
{
    const int maxAge = AppSettingsWrap::instance()->historyMaxAgeDays();
    change([&](HistoryStore& s) { return s.applyLimits(now(), maxAge) > 0; });
}

void HistoryStoreWrap::save()
{
    m_saveTimer.stop();
    m_store.save(m_path.toStdString());
}

long long HistoryStoreWrap::now()
{
    return QDateTime::currentSecsSinceEpoch();
}
