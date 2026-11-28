#include "appMenuWrap.h"

#include "topBar/appmenu.h"

double AppMenuWrap::zoomIn(double factor) const
{
    return AppMenu::zoomIn(factor);
}

double AppMenuWrap::zoomOut(double factor) const
{
    return AppMenu::zoomOut(factor);
}

QString AppMenuWrap::zoomText(double factor) const
{
    return QString::fromStdString(AppMenu::zoomText(factor));
}
