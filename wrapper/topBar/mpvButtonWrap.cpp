#include "mpvButtonWrap.h"

#include "appSettingsWrap.h"
#include "notifierWrap.h"
#include "qtConvert.h"
#include "topBar/mpvbutton.h"

MpvButtonWrap::MpvButtonWrap(QObject* parent)
    : QObject(parent)
{
}

bool MpvButtonWrap::isVideoUrl(const QUrl& url) const
{
    return MpvButton::isVideoUrl(qtconvert::toStd(url));
}

void MpvButtonWrap::open(const QUrl& url)
{
    if (!url.isValid() || url.isEmpty()) return;
    const AppSettings::Values& values = AppSettingsWrap::instance()->values();
    switch (MpvButton::launch(qtconvert::toStd(url), values.mpvProgram, values.mpvArgs)) {
    case MpvButton::LaunchResult::Started:
        NotifierWrap::instance()->show(tr("Opening in mpv…"));
        break;
    case MpvButton::LaunchResult::NotFound:
        NotifierWrap::instance()->show(tr("mpv was not found. Install it (sudo pacman -S mpv or sudo dnf install mpv) or set its path in Settings."));
        break;
    case MpvButton::LaunchResult::Failed:
        NotifierWrap::instance()->show(tr("mpv could not be started."));
        break;
    }
}

QString MpvButtonWrap::pauseMediaScript() const
{
    return qtconvert::toQString(MpvButton::pauseMediaScript());
}
