#pragma once

#include <QObject>
#include <QString>
#include <QtQml/qqmlregistration.h>

class QQmlEngine;
class QJSEngine;

// Short messages for the toast at the bottom of the window ("Downloading file.pdf", "mpv not found").
// Used by downloads, the mpv button and the ad blocker.
class NotifierWrap : public QObject {
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON

public:
    static NotifierWrap* instance();
    static NotifierWrap* create(QQmlEngine*, QJSEngine*);

    Q_INVOKABLE void show(const QString& text) { emit message(text); }

signals:
    void message(const QString& text);

private:
    // Private (not "using QObject::QObject", which stays public): QML then builds the singleton through
    // create(), so QML and instance() share one object.
    explicit NotifierWrap(QObject* parent = nullptr) : QObject(parent) {}
};
