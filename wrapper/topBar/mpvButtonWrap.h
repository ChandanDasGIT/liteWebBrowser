#pragma once

#include <QObject>
#include <QString>
#include <QUrl>
#include <QtQml/qqmlregistration.h>

// "Open in mpv": the toolbar button on video pages, and the page menu's link item.
class MpvButtonWrap : public QObject {
    Q_OBJECT
    QML_ELEMENT

    Q_PROPERTY(QString pauseMediaScript READ pauseMediaScript CONSTANT)

public:
    explicit MpvButtonWrap(QObject* parent = nullptr);

    Q_INVOKABLE bool isVideoUrl(const QUrl& url) const;
    // Starts mpv with the program and options from Settings; problems show as a toast.
    Q_INVOKABLE void open(const QUrl& url);

    QString pauseMediaScript() const;
};
