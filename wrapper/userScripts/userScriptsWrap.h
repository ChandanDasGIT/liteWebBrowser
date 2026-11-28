#pragma once

#include <QAbstractListModel>
#include <QString>
#include <QtQml/qqmlregistration.h>

// The Scripts tab: the user scripts with their names, sites and on/off switch, their last error and
// whether their @require files are here; new, edit, delete, and opening the scripts folder for
// other editors.
class UserScriptsWrap : public QAbstractListModel {
    Q_OBJECT
    QML_ELEMENT

    Q_PROPERTY(int scriptCount READ scriptCount NOTIFY countChanged)
    Q_PROPERTY(QString folder READ folder CONSTANT)

public:
    enum Role { FileRole = Qt::UserRole + 1, NameRole, DescriptionRole, SitesRole, EnabledRole, SeparateRole,
                ErrorRole, RequireProblemRole };
    Q_ENUM(Role)

    explicit UserScriptsWrap(QObject* parent = nullptr);

    int rowCount(const QModelIndex& parent = {}) const override;
    QVariant data(const QModelIndex& index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;

    int scriptCount() const;
    QString folder() const;

    Q_INVOKABLE void setEnabled(const QString& file, bool enabled);
    Q_INVOKABLE QString sourceOf(const QString& file) const;
    Q_INVOKABLE QString templateSource() const;
    // Saves into the file (a new one when file is empty). Returns the file, or "" on failure.
    Q_INVOKABLE QString save(const QString& file, const QString& source);
    Q_INVOKABLE void remove(const QString& file);
    Q_INVOKABLE void openFolder() const;
    Q_INVOKABLE void retryRequires(const QString& file);
    Q_INVOKABLE void clearError(const QString& file);

signals:
    void countChanged();

private:
    void reset();
};
