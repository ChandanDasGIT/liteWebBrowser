#include "appLockWrap.h"

#include "appSettingsWrap.h"
#include "common/appLock/applock.h"
#include "common/appLock/browserreset.h"
#include "notifierWrap.h"
#include "passwordVaultWrap.h"

#include <QStandardPaths>

#include <QPointer>
#include <thread>

AppLockWrap::AppLockWrap(QObject* parent)
    : QObject(parent)
    , m_locked(applock::startsLocked(AppSettingsWrap::instance()->appLockOn()))
{
}

void AppLockWrap::setError(const QString& error)
{
    if (error == m_error) return;
    m_error = error;
    emit errorChanged();
}

void AppLockWrap::unlock(const QString& password)
{
    if (!m_locked || m_busy) return;
    if (password.isEmpty()) return setError(tr("Enter the password."));
    m_busy = true;
    emit busyChanged();
    setError({});
    const applock::Record record = AppSettingsWrap::instance()->appLockRecord();
    QPointer<AppLockWrap> self(this);
    std::thread([self, record, password = password.toStdString()] {
        const bool right = applock::verify(password, record);
        // Delivered through the settings object, which lives as long as the app; the lock screen
        // may be gone by then.
        QMetaObject::invokeMethod(AppSettingsWrap::instance(), [self, right] {
            if (!self) return;
            self->m_busy = false;
            emit self->busyChanged();
            if (!right) return self->setError(tr("Wrong password."));
            applock::markUnlocked();
            self->m_locked = false;
            emit self->lockedChanged();
            emit self->unlocked();
        }, Qt::QueuedConnection);
    }).detach();
}

void AppLockWrap::resetBrowser()
{
    if (!m_locked || m_busy) return;
    // Nothing of the browser exists yet while locked (no tabs, no web profile), so nothing is in use.
    const browserreset::Folders folders{
        QStandardPaths::writableLocation(QStandardPaths::AppConfigLocation).toStdString(),
        QStandardPaths::writableLocation(QStandardPaths::AppDataLocation).toStdString(),
        QStandardPaths::writableLocation(QStandardPaths::CacheLocation).toStdString()};
    const bool all = browserreset::run(folders);
    PasswordVaultWrap::forgetKey();
    AppSettingsWrap::instance()->resetToDefaults();
    setError({});
    applock::markUnlocked();
    m_locked = false;
    emit lockedChanged();
    emit unlocked();
    NotifierWrap::instance()->show(all ? tr("LiteWeb was reset.") : tr("LiteWeb was reset, but some files could not be deleted."));
}
