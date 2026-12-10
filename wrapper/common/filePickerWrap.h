#pragma once

#include <QObject>
#include <QString>
#include <QUrl>
#include <QtQml/qqmlregistration.h>

// The file picker's conversions between file URLs and local paths, for import and export.
class FilePickerWrap : public QObject {
    Q_OBJECT
    QML_ELEMENT

public:
    using QObject::QObject;

    Q_INVOKABLE QString localPath(const QUrl& url) const;
    Q_INVOKABLE QUrl fileUrl(const QString& localPath) const;
    Q_INVOKABLE QString homeFolder() const;
    Q_INVOKABLE bool fileExists(const QString& localPath) const;
};
