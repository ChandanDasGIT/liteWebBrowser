#pragma once

#include <QAbstractListModel>
#include <QString>
#include <QStringList>
#include <QtQml/qqmlregistration.h>
#include <vector>

// The passwords tab: saved logins by site (search, show, copy, edit, delete, import / export of
// passwords CSV files) and the sites passwords are never saved for. Showing, copying or exporting
// passwords asks for the app lock password first while the lock is on.
class PasswordManagerWrap : public QAbstractListModel {
    Q_OBJECT
    QML_ELEMENT

    Q_PROPERTY(QString search READ search WRITE setSearch NOTIFY searchChanged)
    Q_PROPERTY(int loginCount READ loginCount NOTIFY countsChanged)
    Q_PROPERTY(int rowCount READ rows NOTIFY countsChanged)
    Q_PROPERTY(QStringList neverSites READ neverSites NOTIFY countsChanged)
    Q_PROPERTY(bool keyringAvailable READ keyringAvailable CONSTANT)
    // Whether showing passwords still needs the app lock password (asked once per tab).
    Q_PROPERTY(bool needsLockPassword READ needsLockPassword NOTIFY lockCheckedChanged)

public:
    enum Role { LoginRole = Qt::UserRole + 1, SiteRole, UsernameRole };
    Q_ENUM(Role)

    explicit PasswordManagerWrap(QObject* parent = nullptr);

    int rowCount(const QModelIndex& parent = {}) const override;
    QVariant data(const QModelIndex& index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;

    QString search() const { return m_search; }
    void setSearch(const QString& text);
    int loginCount() const;
    int rows() const { return int(m_rows.size()); }
    QStringList neverSites() const;
    bool keyringAvailable() const;
    bool needsLockPassword() const;

    // Each needs the keyring's key (the keyring may ask to be unlocked). "" / false when it fails.
    Q_INVOKABLE QString usernameOf(int login) const;
    Q_INVOKABLE QString password(int login);
    Q_INVOKABLE void copyPassword(int login);
    Q_INVOKABLE bool edit(int login, const QString& username, const QString& password);
    Q_INVOKABLE void remove(int login);
    Q_INVOKABLE void removeNever(const QString& site);
    // Import / export. The message says how it went, for the toast.
    Q_INVOKABLE QString importFile(const QString& localPath);
    Q_INVOKABLE QString exportFile(const QString& localPath);
    // Checks the app lock password off the UI thread; the answer comes as lockChecked.
    Q_INVOKABLE void checkLockPassword(const QString& password);

signals:
    void searchChanged();
    void countsChanged();
    void lockCheckedChanged();
    void lockChecked(bool ok);

private:
    void rebuild();

    std::vector<int> m_rows;
    QString m_search;
    bool m_lockChecked = false;
};
