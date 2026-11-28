#pragma once

#include <QObject>
#include <QString>
#include <QtQml/qqmlregistration.h>

// The password asked at start while the app lock is on. Nothing of the browser loads until it is
// right. The check runs off the UI thread (it takes about a third of a second on purpose).
class AppLockWrap : public QObject {
    Q_OBJECT
    QML_ELEMENT

    Q_PROPERTY(bool locked READ locked NOTIFY lockedChanged)
    Q_PROPERTY(bool busy READ busy NOTIFY busyChanged)
    Q_PROPERTY(QString error READ error NOTIFY errorChanged)

public:
    explicit AppLockWrap(QObject* parent = nullptr);

    bool locked() const { return m_locked; }
    bool busy() const { return m_busy; }
    QString error() const { return m_error; }

    Q_INVOKABLE void unlock(const QString& password);
    // "Forgot password": deletes settings, tabs, bookmarks, shortcuts, history, saved passwords (and
    // their key in the keyring), cookies, site data and cache (not the ad blocker's lists), then opens
    // LiteWeb fresh.
    Q_INVOKABLE void resetBrowser();

signals:
    void lockedChanged();
    void busyChanged();
    void errorChanged();
    void unlocked();

private:
    void setError(const QString& error);

    bool m_locked = false;
    bool m_busy = false;
    QString m_error;
};
