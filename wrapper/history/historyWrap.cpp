#include "historyWrap.h"

#include "browserProfileWrap.h"
#include "historyStoreWrap.h"
#include "qtConvert.h"

#include <QDateTime>
#include <QLocale>
#include <QQuickWebEngineProfile>
#include <QWebEngineCookieStore>

HistoryWrap::HistoryWrap(QObject* parent)
    : QAbstractListModel(parent)
{
    connect(HistoryStoreWrap::instance(), &HistoryStoreWrap::changed, this, &HistoryWrap::rebuild);
    rebuild();
}

int HistoryWrap::rowCount(const QModelIndex& parent) const
{
    return parent.isValid() ? 0 : int(m_rows.size());
}

QVariant HistoryWrap::data(const QModelIndex& index, int role) const
{
    if (!index.isValid() || index.row() >= int(m_rows.size())) return {};
    const Row& row = m_rows[std::size_t(index.row())];
    if (role == HeadingRole) return row.heading;
    if (role == LabelRole) return row.label;
    if (row.heading) return {};
    const auto& visits = HistoryStoreWrap::instance()->store().visits();
    if (row.visit < 0 || row.visit >= int(visits.size())) return {};
    const HistoryStore::Visit& visit = visits[std::size_t(row.visit)];
    switch (role) {
    case VisitRole: return row.visit;
    case TitleRole: return qtconvert::toQString(visit.title.empty() ? visit.url : visit.title);
    case UrlRole: return qtconvert::toQString(visit.url);
    case TimeRole: return QLocale().toString(QDateTime::fromSecsSinceEpoch(visit.time).time(), QLocale::ShortFormat);
    default: return {};
    }
}

QHash<int, QByteArray> HistoryWrap::roleNames() const
{
    return {
        {HeadingRole, "heading"},
        {LabelRole, "label"},
        {VisitRole, "visit"},
        {TitleRole, "title"},
        {UrlRole, "address"},
        {TimeRole, "time"},
    };
}

void HistoryWrap::rebuild()
{
    const HistoryStore& store = HistoryStoreWrap::instance()->store();
    const long long today = HistoryStore::dayStart(HistoryStoreWrap::now());
    const long long yesterday = HistoryStore::dayStart(today - 12 * 3600);
    std::vector<Row> rows;
    long long currentDay = -1;
    for (int index : store.search(qtconvert::toStd(m_search))) {
        const long long day = HistoryStore::dayStart(store.visits()[std::size_t(index)].time);
        if (day != currentDay) {
            currentDay = day;
            QString label = day == today       ? tr("Today")
                          : day == yesterday   ? tr("Yesterday")
                                               : QLocale().toString(QDateTime::fromSecsSinceEpoch(day).date(),
                                                                    QStringLiteral("dddd, d MMMM yyyy"));
            rows.push_back({true, label, -1});
        }
        rows.push_back({false, {}, index});
    }
    beginResetModel();
    m_rows = std::move(rows);
    endResetModel();
    emit countsChanged();
}

void HistoryWrap::setSearch(const QString& text)
{
    if (text == m_search) return;
    m_search = text;
    emit searchChanged();
    rebuild();
}

int HistoryWrap::visitCount() const
{
    return int(HistoryStoreWrap::instance()->store().visits().size());
}

void HistoryWrap::removeVisit(int visit)
{
    HistoryStoreWrap::instance()->change([visit](HistoryStore& s) { return s.removeAt(visit); });
}

void HistoryWrap::removeSite(const QString& address)
{
    HistoryStoreWrap::instance()->change([&](HistoryStore& s) { return s.removeSite(qtconvert::toStd(address)) > 0; });
}

QString HistoryWrap::clearData(int range, bool history, bool cookies, bool cache)
{
    QStringList done;
    if (history) {
        const long long now = HistoryStoreWrap::now();
        const long long since = range == LastHour ? now - 3600
                              : range == LastDay  ? now - 24 * 3600
                              : range == LastWeek ? now - 7 * 24 * 3600
                                                  : 0;
        HistoryStoreWrap::instance()->change([&](HistoryStore& s) {
            if (since == 0) {
                const bool any = !s.visits().empty();
                s.clear();
                return any;
            }
            return s.removeSince(since) > 0;
        });
        done << tr("history");
    }
    QQuickWebEngineProfile* profile = BrowserProfileWrap::instance()->profile();
    if (cookies) {
        profile->cookieStore()->deleteAllCookies();
        done << tr("cookies");
    }
    if (cache) {
        profile->clearHttpCache();
        done << tr("cached files");
    }
    if (done.isEmpty()) return tr("Nothing was chosen to clear.");
    return tr("Cleared %1.").arg(QLocale().createSeparatedList(done));
}
