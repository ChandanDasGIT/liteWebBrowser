#include "passwordManagerWrap.h"

#include "appSettingsWrap.h"
#include "common/appLock/applock.h"
#include "common/persistence/textfile.h"
#include "notifierWrap.h"
#include "passwordManager/passwordcsv.h"
#include "passwordVaultWrap.h"
#include "qtConvert.h"

#include <QClipboard>
#include <QFileInfo>
#include <QGuiApplication>
#include <QPointer>
#include <QUrl>
#include <thread>

PasswordManagerWrap::PasswordManagerWrap(QObject* parent)
    : QAbstractListModel(parent)
{
    connect(PasswordVaultWrap::instance(), &PasswordVaultWrap::changed, this, &PasswordManagerWrap::rebuild);
    rebuild();
}

int PasswordManagerWrap::rowCount(const QModelIndex& parent) const
{
    return parent.isValid() ? 0 : int(m_rows.size());
}

QVariant PasswordManagerWrap::data(const QModelIndex& index, int role) const
{
    if (!index.isValid() || index.row() >= int(m_rows.size())) return {};
    const int login = m_rows[std::size_t(index.row())];
    const auto& logins = PasswordVaultWrap::instance()->vault().logins();
    if (login < 0 || login >= int(logins.size())) return {};
    const auto& entry = logins[std::size_t(login)];
    switch (role) {
    case LoginRole: return login;
    case SiteRole: return QUrl(qtconvert::toQString(entry.origin)).host();
    case UsernameRole: return qtconvert::toQString(entry.username);
    default: return {};
    }
}

QHash<int, QByteArray> PasswordManagerWrap::roleNames() const
{
    return {{LoginRole, "login"}, {SiteRole, "site"}, {UsernameRole, "username"}};
}

void PasswordManagerWrap::rebuild()
{
    beginResetModel();
    m_rows = PasswordVaultWrap::instance()->vault().search(qtconvert::toStd(m_search));
    endResetModel();
    emit countsChanged();
}

void PasswordManagerWrap::setSearch(const QString& text)
{
    if (text == m_search) return;
    m_search = text;
    emit searchChanged();
    rebuild();
}

int PasswordManagerWrap::loginCount() const
{
    return int(PasswordVaultWrap::instance()->vault().logins().size());
}

QStringList PasswordManagerWrap::neverSites() const
{
    QStringList sites;
    for (const auto& origin : PasswordVaultWrap::instance()->vault().never()) sites << qtconvert::toQString(origin);
    return sites;
}

bool PasswordManagerWrap::keyringAvailable() const
{
    return PasswordVaultWrap::keyringAvailable();
}

bool PasswordManagerWrap::needsLockPassword() const
{
    return AppSettingsWrap::instance()->appLockOn() && !m_lockChecked;
}

QString PasswordManagerWrap::usernameOf(int login) const
{
    const auto& logins = PasswordVaultWrap::instance()->vault().logins();
    return login >= 0 && login < int(logins.size()) ? qtconvert::toQString(logins[std::size_t(login)].username) : QString();
}

QString PasswordManagerWrap::password(int login)
{
    if (needsLockPassword()) return {};
    auto* store = PasswordVaultWrap::instance();
    if (!store->unlock()) {
        NotifierWrap::instance()->show(tr("The keyring did not give LiteWeb its key."));
        return {};
    }
    const auto password = store->vault().password(login);
    if (!password) {
        NotifierWrap::instance()->show(tr("This password cannot be read (the keyring's key does not match)."));
        return {};
    }
    return qtconvert::toQString(*password);
}

void PasswordManagerWrap::copyPassword(int login)
{
    const QString text = password(login);
    if (text.isEmpty()) return;
    QGuiApplication::clipboard()->setText(text);
    NotifierWrap::instance()->show(tr("Password copied."));
}

bool PasswordManagerWrap::edit(int login, const QString& username, const QString& password)
{
    if (password.isEmpty() || !PasswordVaultWrap::instance()->unlock()) return false;
    return PasswordVaultWrap::instance()->change([&](PasswordVault& v) {
        return v.update(login, qtconvert::toStd(username), qtconvert::toStd(password));
    });
}

void PasswordManagerWrap::remove(int login)
{
    PasswordVaultWrap::instance()->change([login](PasswordVault& v) { return v.remove(login); });
}

void PasswordManagerWrap::removeNever(const QString& site)
{
    PasswordVaultWrap::instance()->change([&](PasswordVault& v) { return v.removeNever(qtconvert::toStd(site)); });
}

QString PasswordManagerWrap::importFile(const QString& localPath)
{
    const auto text = textfile::read(localPath.toStdString());
    auto* store = PasswordVaultWrap::instance();
    const bool haveKey = store->unlock();
    const passwordcsv::Result result = store->change([&](PasswordVault& v) {
        return passwordcsv::import(v, text, qtconvert::toStd(QFileInfo(localPath).fileName()), haveKey,
                                   PasswordVaultWrap::now());
    });
    return qtconvert::toQString(result.message);
}

QString PasswordManagerWrap::exportFile(const QString& localPath)
{
    auto* store = PasswordVaultWrap::instance();
    const bool haveKey = store->unlock();
    return qtconvert::toQString(passwordcsv::exportTo(store->vault(), localPath.toStdString(),
                                                      qtconvert::toStd(QFileInfo(localPath).fileName()),
                                                      haveKey, !needsLockPassword()));
}

void PasswordManagerWrap::checkLockPassword(const QString& password)
{
    if (!needsLockPassword()) return emit lockChecked(true);
    const applock::Record record = AppSettingsWrap::instance()->appLockRecord();
    QPointer<PasswordManagerWrap> self(this);
    std::thread([self, record, password = password.toStdString()] {
        const bool right = applock::verify(password, record);
        QMetaObject::invokeMethod(AppSettingsWrap::instance(), [self, right] {
            if (!self) return;
            if (right) {
                self->m_lockChecked = true;
                emit self->lockCheckedChanged();
            }
            emit self->lockChecked(right);
        }, Qt::QueuedConnection);
    }).detach();
}
