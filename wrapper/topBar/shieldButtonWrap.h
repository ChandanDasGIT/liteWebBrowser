#pragma once

#include <QObject>
#include <QString>
#include <QUrl>
#include <QtQml/qqmlregistration.h>

// The shield button and its panel, for the page shown in the active tab.
class ShieldButtonWrap : public QObject {
    Q_OBJECT
    QML_ELEMENT

    Q_PROPERTY(QUrl pageUrl READ pageUrl WRITE setPageUrl NOTIFY pageChanged)
    Q_PROPERTY(QString site READ site NOTIFY pageChanged)
    Q_PROPERTY(bool webPage READ webPage NOTIFY pageChanged)
    Q_PROPERTY(bool shieldsUp READ shieldsUp WRITE setShieldsUp NOTIFY shieldsChanged)
    Q_PROPERTY(bool shieldsEnabled READ shieldsEnabled NOTIFY shieldsChanged)
    Q_PROPERTY(int blockedCount READ blockedCount NOTIFY blockedChanged)
    Q_PROPERTY(QString badgeText READ badgeText NOTIFY blockedChanged)
    Q_PROPERTY(bool ready READ ready NOTIFY engineChanged)
    Q_PROPERTY(QString status READ status NOTIFY engineChanged)

public:
    explicit ShieldButtonWrap(QObject* parent = nullptr);

    QUrl pageUrl() const { return m_pageUrl; }
    void setPageUrl(const QUrl& url);
    QString site() const { return m_site; }
    bool webPage() const { return !m_site.isEmpty(); }

    bool shieldsUp() const;
    void setShieldsUp(bool up);
    bool shieldsEnabled() const;

    int blockedCount() const;
    QString badgeText() const;

    bool ready() const;
    QString status() const;

signals:
    void pageChanged();
    void shieldsChanged();
    void blockedChanged();
    void engineChanged();

private:
    QUrl m_pageUrl;
    QString m_site;
};
