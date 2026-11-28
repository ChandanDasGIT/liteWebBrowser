#include "userScriptsWrap.h"

#include "notifierWrap.h"
#include "qtConvert.h"
#include "userScriptStoreWrap.h"

#include <QDesktopServices>
#include <QUrl>

UserScriptsWrap::UserScriptsWrap(QObject* parent)
    : QAbstractListModel(parent)
{
    connect(UserScriptStoreWrap::instance(), &UserScriptStoreWrap::changed, this, &UserScriptsWrap::reset);
    connect(UserScriptStoreWrap::instance(), &UserScriptStoreWrap::errorsChanged, this, [this] {
        if (rowCount() > 0) emit dataChanged(index(0), index(rowCount() - 1), {ErrorRole});
    });
}

void UserScriptsWrap::reset()
{
    beginResetModel();
    endResetModel();
    emit countChanged();
}

int UserScriptsWrap::rowCount(const QModelIndex& parent) const
{
    return parent.isValid() ? 0 : scriptCount();
}

QVariant UserScriptsWrap::data(const QModelIndex& index, int role) const
{
    const auto& scripts = UserScriptStoreWrap::instance()->store().scripts();
    if (!index.isValid() || index.row() >= int(scripts.size())) return {};
    const auto& script = scripts[std::size_t(index.row())];
    switch (role) {
    case FileRole: return qtconvert::toQString(script.file);
    case NameRole: return qtconvert::toQString(script.header.name);
    case DescriptionRole: return qtconvert::toQString(script.header.description);
    case SitesRole: {
        if (script.header.sites.empty()) return tr("Every site");
        QStringList sites;
        for (const auto& site : script.header.sites) sites << qtconvert::toQString(site);
        return sites.join(QStringLiteral(", "));
    }
    case EnabledRole: return script.enabled;
    case SeparateRole: return script.header.separate || script.header.usesGm();
    case ErrorRole: return UserScriptStoreWrap::instance()->errorOf(qtconvert::toQString(script.file));
    case RequireProblemRole: return UserScriptStoreWrap::instance()->requireProblem(qtconvert::toQString(script.file));
    default: return {};
    }
}

QHash<int, QByteArray> UserScriptsWrap::roleNames() const
{
    return {{FileRole, "file"}, {NameRole, "name"}, {DescriptionRole, "description"},
            {SitesRole, "sites"}, {EnabledRole, "scriptOn"}, {SeparateRole, "separate"},
            {ErrorRole, "scriptError"}, {RequireProblemRole, "requireProblem"}};
}

int UserScriptsWrap::scriptCount() const
{
    return int(UserScriptStoreWrap::instance()->store().scripts().size());
}

QString UserScriptsWrap::folder() const
{
    return UserScriptStoreWrap::instance()->folder();
}

void UserScriptsWrap::setEnabled(const QString& file, bool enabled)
{
    UserScriptStoreWrap::instance()->setEnabled(file, enabled);
}

QString UserScriptsWrap::sourceOf(const QString& file) const
{
    const auto* script = UserScriptStoreWrap::instance()->store().find(file.toStdString());
    return script ? qtconvert::toQString(script->source) : QString();
}

QString UserScriptsWrap::templateSource() const
{
    return qtconvert::toQString(UserScriptStore::templateSource());
}

QString UserScriptsWrap::save(const QString& file, const QString& source)
{
    const QString written = UserScriptStoreWrap::instance()->write(file, source);
    if (written.isEmpty()) NotifierWrap::instance()->show(tr("The script could not be saved."));
    else NotifierWrap::instance()->show(tr("Saved %1. Reload a page to run the new version.").arg(written));
    return written;
}

void UserScriptsWrap::remove(const QString& file)
{
    UserScriptStoreWrap::instance()->remove(file);
}

void UserScriptsWrap::openFolder() const
{
    QDesktopServices::openUrl(QUrl::fromLocalFile(folder()));
}

void UserScriptsWrap::retryRequires(const QString& file)
{
    UserScriptStoreWrap::instance()->retryRequires(file);
}

void UserScriptsWrap::clearError(const QString& file)
{
    UserScriptStoreWrap::instance()->clearError(file);
}
