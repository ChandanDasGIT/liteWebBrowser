#pragma once

#include <QObject>
#include <QString>
#include <QtQml/qqmlregistration.h>

// The lite mode button in the toolbar: its menu picks the level (off, medium, text only).
// What each level blocks is chosen in Settings.
class LiteModeToggleWrap : public QObject {
    Q_OBJECT
    QML_ELEMENT

    Q_PROPERTY(int level READ level WRITE setLevel NOTIFY changed)   // 0 off, 1 medium, 2 text
    Q_PROPERTY(bool active READ active NOTIFY changed)
    Q_PROPERTY(QString summary READ summary NOTIFY changed)

public:
    explicit LiteModeToggleWrap(QObject* parent = nullptr);

    int level() const;
    void setLevel(int level);
    bool active() const { return level() > 0; }
    QString summary() const;

    Q_INVOKABLE void toggle();

signals:
    void changed();
};
