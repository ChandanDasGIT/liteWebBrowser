#pragma once

#include <QAbstractListModel>
#include <QString>
#include <QUrl>
#include <QtQml/qqmlregistration.h>
#include <vector>

// The history tab: visits newest first under a heading per day (Today, Yesterday, the date), with
// search, removing visits, and clearing browsing data (history, cookies, cached files).
class HistoryWrap : public QAbstractListModel {
    Q_OBJECT
    QML_ELEMENT

    Q_PROPERTY(QString search READ search WRITE setSearch NOTIFY searchChanged)
    Q_PROPERTY(int visitCount READ visitCount NOTIFY countsChanged)
    Q_PROPERTY(int rowCount READ rows NOTIFY countsChanged)

public:
    enum Role {
        HeadingRole = Qt::UserRole + 1,   // true for a day heading row
        LabelRole,                        // the heading's text
        VisitRole,                        // the visit's index in the store
        TitleRole,
        UrlRole,
        TimeRole,                         // "14:05"
    };
    Q_ENUM(Role)

    // What "Clear browsing data" removes history from: last hour, last 24 hours, last 7 days, all time.
    enum Range { LastHour = 0, LastDay = 1, LastWeek = 2, AllTime = 3 };
    Q_ENUM(Range)

    explicit HistoryWrap(QObject* parent = nullptr);

    int rowCount(const QModelIndex& parent = {}) const override;
    QVariant data(const QModelIndex& index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;

    QString search() const { return m_search; }
    void setSearch(const QString& text);
    int visitCount() const;
    int rows() const { return int(m_rows.size()); }

    Q_INVOKABLE void removeVisit(int visit);
    Q_INVOKABLE void removeSite(const QString& address);
    // History over the range; cookies and cached files can only go all at once (the web engine
    // has no time range for them). Returns the message for the toast.
    Q_INVOKABLE QString clearData(int range, bool history, bool cookies, bool cache);

signals:
    void searchChanged();
    void countsChanged();

private:
    struct Row {
        bool heading = false;
        QString label;
        int visit = -1;
    };
    void rebuild();

    std::vector<Row> m_rows;
    QString m_search;
};
