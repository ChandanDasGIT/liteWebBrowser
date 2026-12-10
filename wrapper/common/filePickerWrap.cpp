#include "filePickerWrap.h"

#include <QDir>
#include <QFileInfo>

QString FilePickerWrap::localPath(const QUrl& url) const
{
    return url.isLocalFile() ? url.toLocalFile() : url.toString();
}

QUrl FilePickerWrap::fileUrl(const QString& localPath) const
{
    return QUrl::fromLocalFile(localPath);
}

QString FilePickerWrap::homeFolder() const
{
    return QDir::homePath();
}

bool FilePickerWrap::fileExists(const QString& localPath) const
{
    return QFileInfo(localPath).isFile();
}
