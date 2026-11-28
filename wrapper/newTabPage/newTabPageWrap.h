#pragma once

#include <QObject>
#include <QString>
#include <QTimer>
#include <QVariantList>
#include <QtQml/qqmlregistration.h>

// The new tab page: the clock, the site shortcuts and the Shields' running totals. Every new tab
// page shows the same shortcuts; a change on one shows on all.
class NewTabPageWrap : public QObject {
    Q_OBJECT
    QML_ELEMENT

    Q_PROPERTY(QString clock READ clock NOTIFY clockChanged)
    Q_PROPERTY(QString date READ date NOTIFY clockChanged)
    Q_PROPERTY(QString blockedText READ blockedText NOTIFY statsChanged)
    Q_PROPERTY(QString bandwidthText READ bandwidthText NOTIFY statsChanged)
    Q_PROPERTY(QString timeText READ timeText NOTIFY statsChanged)
    // [{title, url, letter, icon}] in tile order; icon is an image source, empty until known.
    Q_PROPERTY(QVariantList shortcuts READ shortcuts NOTIFY shortcutsChanged)
    Q_PROPERTY(bool canAddShortcut READ canAddShortcut NOTIFY shortcutsChanged)

public:
    explicit NewTabPageWrap(QObject* parent = nullptr);

    QString clock() const;
    QString date() const;
    QString blockedText() const;
    QString bandwidthText() const;
    QString timeText() const;
    QVariantList shortcuts() const;
    bool canAddShortcut() const;

    // Each returns false when the address is not one, or the list is full.
    Q_INVOKABLE bool addShortcut(const QString& title, const QString& address);
    Q_INVOKABLE bool editShortcut(int index, const QString& title, const QString& address);
    Q_INVOKABLE void removeShortcut(int index);
    Q_INVOKABLE void moveShortcut(int from, int to);
    // A tab shows a page with this icon (WebEngineView.icon): shortcuts of that site get a copy of it.
    Q_INVOKABLE void noteIcon(const QUrl& pageUrl, const QUrl& icon);

signals:
    void clockChanged();
    void statsChanged();
    void shortcutsChanged();

private:
    void scheduleTick();

    QTimer m_timer;
};
