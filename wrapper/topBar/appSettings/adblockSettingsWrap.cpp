#include "adblockSettingsWrap.h"

#include "appSettingsWrap.h"
#include "requestFilterWrap.h"
#include "topBar/appSettings/adblocksettings.h"

#include <QVariantMap>
#include <algorithm>

AdblockSettingsWrap::AdblockSettingsWrap(QObject* parent)
    : QObject(parent)
{
    connect(AppSettingsWrap::instance(), &AppSettingsWrap::filterListsChanged, this, &AdblockSettingsWrap::listsChanged);
    connect(RequestFilterWrap::instance(), &RequestFilterWrap::statusChanged, this, &AdblockSettingsWrap::statusChanged);
    connect(RequestFilterWrap::instance(), &RequestFilterWrap::scriptletStatusChanged, this,
            &AdblockSettingsWrap::scriptletStatusChanged);
}

QVariantList AdblockSettingsWrap::lists() const
{
    const auto& enabled = AppSettingsWrap::instance()->values().filterLists;
    QVariantList out;
    for (const auto& list : AdblockSettings::catalog()) {
        QVariantMap entry;
        entry["id"] = QString::fromUtf8(list.id.data(), qsizetype(list.id.size()));
        entry["name"] = QString::fromUtf8(list.name.data(), qsizetype(list.name.size()));
        entry["enabled"] = std::find(enabled.begin(), enabled.end(), list.id) != enabled.end();
        out.push_back(entry);
    }
    return out;
}

bool AdblockSettingsWrap::available() const
{
    return RequestFilterWrap::instance()->available();
}

bool AdblockSettingsWrap::busy() const
{
    return RequestFilterWrap::instance()->busy();
}

QString AdblockSettingsWrap::status() const
{
    return RequestFilterWrap::instance()->status();
}

QString AdblockSettingsWrap::scriptletStatus() const
{
    return RequestFilterWrap::instance()->scriptletStatus();
}

void AdblockSettingsWrap::setListEnabled(const QString& id, bool enabled)
{
    std::vector<std::string> ids = AppSettingsWrap::instance()->values().filterLists;
    const std::string key = id.toStdString();
    const auto found = std::find(ids.begin(), ids.end(), key);
    if (enabled && found == ids.end()) ids.push_back(key);
    else if (!enabled && found != ids.end()) ids.erase(found);
    else return;
    AppSettingsWrap::instance()->setFilterLists(std::move(ids));   // the filter fetches and rebuilds
}

void AdblockSettingsWrap::updateNow()
{
    RequestFilterWrap::instance()->updateLists(true);
}
