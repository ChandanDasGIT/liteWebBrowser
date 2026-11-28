#include "urlBarWrap.h"

#include "appSettingsWrap.h"
#include "qtConvert.h"

UrlBarWrap::UrlBarWrap(QObject* parent)
    : QObject(parent)
{
    AppSettingsWrap* settings = AppSettingsWrap::instance();
    m_urlBar.setSearchEngine(settings->searchEngine());
    connect(settings, &AppSettingsWrap::changed, this, [this, settings] { m_urlBar.setSearchEngine(settings->searchEngine()); });
}

QUrl UrlBarWrap::resolve(const QString& input) const
{
    return qtconvert::toQUrl(m_urlBar.resolve(qtconvert::toStd(input)));
}

QUrl UrlBarWrap::searchUrl(const QString& query) const
{
    return qtconvert::toQUrl(m_urlBar.searchUrl(qtconvert::toStd(query)));
}

QString UrlBarWrap::searchLabel(const QString& query) const
{
    return qtconvert::toQString(m_urlBar.searchLabel(qtconvert::toStd(query)));
}

QString UrlBarWrap::displayText(const QUrl& url) const
{
    // Shown decoded ("café", not "caf%C3%A9"), so it reads like the user typed it.
    return qtconvert::toQString(UrlBar::displayText(url.toDisplayString().toStdString()));
}
