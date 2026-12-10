#pragma once

#include <QObject>
#include <QString>
#include <QVariantList>
#include <QtQml/qqmlregistration.h>

// The Shields page of Settings: which filter lists are on, and updating them.
class AdblockSettingsWrap : public QObject {
    Q_OBJECT
    QML_ELEMENT

    // [{ id, name, enabled }]
    Q_PROPERTY(QVariantList lists READ lists NOTIFY listsChanged)
    Q_PROPERTY(bool available READ available CONSTANT)
    Q_PROPERTY(bool busy READ busy NOTIFY statusChanged)
    Q_PROPERTY(QString status READ status NOTIFY statusChanged)
    Q_PROPERTY(QString scriptletStatus READ scriptletStatus NOTIFY scriptletStatusChanged)

public:
    explicit AdblockSettingsWrap(QObject* parent = nullptr);

    QVariantList lists() const;
    bool available() const;
    bool busy() const;
    QString status() const;
    QString scriptletStatus() const;

    Q_INVOKABLE void setListEnabled(const QString& id, bool enabled);
    Q_INVOKABLE void updateNow();

signals:
    void listsChanged();
    void statusChanged();
    void scriptletStatusChanged();
};
