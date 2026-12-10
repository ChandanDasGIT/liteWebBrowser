#pragma once

#include <QObject>
#include <QString>
#include <QtQml/qqmlregistration.h>

// The main menu's zoom row (also Ctrl+= / Ctrl+- / Ctrl+0) and its "New private window"
// (also Ctrl+Shift+N).
class AppMenuWrap : public QObject {
    Q_OBJECT
    QML_ELEMENT

public:
    using QObject::QObject;

    Q_INVOKABLE double zoomIn(double factor) const;
    Q_INVOKABLE double zoomOut(double factor) const;
    Q_INVOKABLE QString zoomText(double factor) const;
    // A window of its own with an off-the-record profile; closing it deletes the window, its tabs
    // and everything the profile held.
    Q_INVOKABLE void openPrivateWindow();
};
