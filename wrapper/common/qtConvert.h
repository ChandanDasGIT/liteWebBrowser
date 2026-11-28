#pragma once

#include <QString>
#include <QUrl>
#include <string>

// Qt <-> backend string conversions, used by every wrapper.
namespace qtconvert {

inline std::string toStd(const QString& text) { return text.toStdString(); }
inline std::string toStd(const QUrl& url) { return url.toString(QUrl::FullyEncoded).toStdString(); }
inline QString toQString(const std::string& text) { return QString::fromStdString(text); }
inline QUrl toQUrl(const std::string& text) { return QUrl(QString::fromStdString(text)); }

} // namespace qtconvert
