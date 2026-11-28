#include "liteModeToggleWrap.h"

#include "appSettingsWrap.h"
#include "qtConvert.h"
#include "topBar/litemodetoggle.h"

LiteModeToggleWrap::LiteModeToggleWrap(QObject* parent)
    : QObject(parent)
{
    connect(AppSettingsWrap::instance(), &AppSettingsWrap::liteChanged, this, &LiteModeToggleWrap::changed);
}

int LiteModeToggleWrap::level() const
{
    return AppSettingsWrap::instance()->liteLevel();
}

void LiteModeToggleWrap::setLevel(int level)
{
    AppSettingsWrap::instance()->setLiteLevel(level);
}

void LiteModeToggleWrap::toggle()
{
    AppSettingsWrap::instance()->toggleLite();
}

QString LiteModeToggleWrap::summary() const
{
    return qtconvert::toQString(LiteModeToggle::summary(AppSettingsWrap::instance()->liteOptions()));
}
