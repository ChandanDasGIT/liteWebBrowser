#pragma once

#include <QFileSystemWatcher>
#include <QHash>
#include <QObject>
#include <QSet>
#include <QString>
#include <QTimer>
#include "common/userScripts/gmrules.h"
#include "common/userScripts/userscriptstore.h"

class QNetworkAccessManager;

// The one list of user scripts: the .js files in the data folder's "userscripts" folder, watched so
// files changed in another editor are picked up. The browser profile installs the enabled ones.
// It also keeps what the scripts need: their @require files (downloaded once into
// "userscripts/required"), their stored values (GM_setValue), the last error of each, and the
// network access their requests use (with the browser's cookies).
// Not a QML type: the profile, the GM bridge and the Scripts tab reach it through instance().
class UserScriptStoreWrap : public QObject {
    Q_OBJECT

public:
    static UserScriptStoreWrap* instance();

    const UserScriptStore& store() const noexcept { return m_store; }
    QString folder() const { return m_folder; }

    bool setEnabled(const QString& file, bool enabled);
    // Returns the file name written, empty on failure.
    QString write(const QString& file, const QString& source);
    bool remove(const QString& file);

    // @require files. A script runs once all of its files are here.
    bool requiresReady(const UserScriptStore::Script& script) const;
    // Their sources, in order (all present: see requiresReady).
    std::vector<std::string> requireSources(const UserScriptStore::Script& script) const;
    // What is wrong with a script's @require files, "" when nothing.
    QString requireProblem(const QString& file) const;
    // Downloads the script's missing @require files again (after a failure).
    void retryRequires(const QString& file);

    // Stored values: the script's as a JSON object; valueJson "" deletes the key.
    std::string valuesOf(const std::string& file) const { return m_values.of(file); }
    void setValue(const QString& file, const QString& key, const QString& valueJson);

    // The last error of a script ("" for none); cleared when the script changes.
    QString errorOf(const QString& file) const { return m_errors.value(file); }
    void noteError(const QString& file, const QString& text);
    void clearError(const QString& file);

    // For the scripts' GM.xmlHttpRequest: shares the browser's cookies.
    QNetworkAccessManager* network();

signals:
    // The scripts or their @require files changed: reinstall them, refresh the list.
    void changed();
    // Values changed (a moment after the last change): pages loaded from now on get them.
    void valuesChanged();
    void errorsChanged();

private:
    UserScriptStoreWrap();
    void reload();
    void watch();
    void fetchMissing();
    void fetch(const QString& url);
    QString requirePath(const std::string& url) const;

    UserScriptStore m_store;
    QString m_folder;
    QString m_statePath;
    QFileSystemWatcher m_watcher;
    QTimer m_reloadTimer;

    QSet<QString> m_fetching;               // @require URLs being downloaded
    QHash<QString, QString> m_fetchErrors;  // URL -> why it could not be downloaded

    gmrules::Values m_values;
    QString m_valuesPath;
    QTimer m_valuesTimer;

    QHash<QString, QString> m_errors;       // script file -> its last error

    QNetworkAccessManager* m_network = nullptr;
};
