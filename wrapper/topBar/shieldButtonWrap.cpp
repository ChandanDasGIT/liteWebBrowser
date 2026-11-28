#include "shieldButtonWrap.h"

#include "appSettingsWrap.h"
#include "qtConvert.h"
#include "requestFilterWrap.h"
#include "topBar/shieldbutton.h"

ShieldButtonWrap::ShieldButtonWrap(QObject* parent)
    : QObject(parent)
{
    RequestFilterWrap* filter = RequestFilterWrap::instance();
    connect(filter, &RequestFilterWrap::blockedCountChanged, this, [this](const QString& site) {
        if (site == m_site) emit blockedChanged();
    });
    connect(filter, &RequestFilterWrap::statusChanged, this, &ShieldButtonWrap::engineChanged);
    connect(filter, &RequestFilterWrap::engineChanged, this, &ShieldButtonWrap::engineChanged);
    connect(AppSettingsWrap::instance(), &AppSettingsWrap::shieldsChanged, this, [this] {
        emit shieldsChanged();
        emit blockedChanged();      // the badge hides while Shields are down
    });
}

void ShieldButtonWrap::setPageUrl(const QUrl& url)
{
    if (url == m_pageUrl) return;
    m_pageUrl = url;
    m_site = qtconvert::toQString(ShieldButton::siteKey(qtconvert::toStd(url)));
    emit pageChanged();
    emit shieldsChanged();
    emit blockedChanged();
}

bool ShieldButtonWrap::shieldsUp() const
{
    return webPage() && RequestFilterWrap::instance()->shieldsUpFor(m_pageUrl);
}

void ShieldButtonWrap::setShieldsUp(bool up)
{
    if (!webPage()) return;
    std::vector<std::string> hosts = AppSettingsWrap::instance()->values().shieldsDisabledHosts;
    if (ShieldButton::setUp(hosts, m_site.toStdString(), up))
        AppSettingsWrap::instance()->setShieldsDisabledHosts(std::move(hosts));
}

bool ShieldButtonWrap::shieldsEnabled() const
{
    return AppSettingsWrap::instance()->shieldsEnabled();
}

int ShieldButtonWrap::blockedCount() const
{
    return RequestFilterWrap::instance()->blockedOn(m_site);
}

QString ShieldButtonWrap::badgeText() const
{
    return shieldsUp() ? qtconvert::toQString(ShieldButton::badgeText(blockedCount())) : QString();
}

bool ShieldButtonWrap::ready() const
{
    return RequestFilterWrap::instance()->ready();
}

QString ShieldButtonWrap::status() const
{
    return RequestFilterWrap::instance()->status();
}
