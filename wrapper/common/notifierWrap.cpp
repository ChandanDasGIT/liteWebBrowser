#include "notifierWrap.h"

#include <QJSEngine>

NotifierWrap* NotifierWrap::instance()
{
    static NotifierWrap* notifier = new NotifierWrap;
    return notifier;
}

NotifierWrap* NotifierWrap::create(QQmlEngine*, QJSEngine*)
{
    NotifierWrap* notifier = instance();
    QJSEngine::setObjectOwnership(notifier, QJSEngine::CppOwnership);
    return notifier;
}
