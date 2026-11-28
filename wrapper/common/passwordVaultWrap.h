#pragma once

#include <QObject>
#include <QString>
#include <QTimer>
#include "common/passwordvault.h"

// The one store of saved logins (passwords.json). Its key is a random 32 bytes kept in the system
// keyring as "LiteWeb Safe Storage" (the Secret Service: gnome-keyring, KWallet), made on first use,
// as Brave does on Linux. Without a keyring LiteWeb saves no passwords.
// Not a QML type: the web views and the passwords tab reach it through instance().
class PasswordVaultWrap : public QObject {
    Q_OBJECT

public:
    static PasswordVaultWrap* instance();

    const PasswordVault& vault() const noexcept { return m_vault; }

    // Whether a keyring answers (or can be started) on the session bus.
    static bool keyringAvailable();
    // Gets the key from the keyring, making it the first time. The keyring may ask to be unlocked.
    // False if there is no key to be had.
    bool unlock();

    // Runs a change on the vault; if it changed anything, tells everyone and saves.
    template <typename Change>
    auto change(Change apply)
    {
        auto result = apply(m_vault);
        if (result) {
            emit changed();
            save();
        }
        return result;
    }

    // "Forgot password" deletes passwords.json with the rest; this removes the key from the keyring.
    static void forgetKey();
    static long long now();

signals:
    void changed();

private:
    PasswordVaultWrap();
    void save();

    PasswordVault m_vault;
    QString m_path;
};
