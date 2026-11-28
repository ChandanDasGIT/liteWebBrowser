#pragma once

#include <QObject>
#include <QString>
#include <QUrl>
#include <QtQml/qqmlregistration.h>
#include "topBar/urlbar.h"

// Follows the search engine chosen in Settings.
class UrlBarWrap : public QObject {
    Q_OBJECT
    QML_ELEMENT

public:
    explicit UrlBarWrap(QObject* parent = nullptr);

    // Typed text -> the URL to load (empty when there is nothing to load).
    Q_INVOKABLE QUrl resolve(const QString& input) const;
    // The search results page for a query ("Search for …" in the page menu).
    Q_INVOKABLE QUrl searchUrl(const QString& query) const;
    Q_INVOKABLE QString searchLabel(const QString& query) const;
    // A page address as the bar shows it while not editing.
    Q_INVOKABLE QString displayText(const QUrl& url) const;

private:
    UrlBar m_urlBar;
};
