#include "newTabPageWrap.h"

#include "appSettingsWrap.h"
#include "newTabPage/newtabpage.h"
#include "newTabPage/shortcuts.h"
#include "qtConvert.h"

#include <QDateTime>
#include <QDir>
#include <QImage>
#include <QLocale>
#include <QQmlEngine>
#include <QQuickImageProvider>
#include <QSet>

namespace {

// The one shortcut list behind every new tab page, saved to shortcuts.json at each change.
class ShortcutStore : public QObject {
    Q_OBJECT
public:
    static ShortcutStore* instance()
    {
        static ShortcutStore* store = new ShortcutStore;
        return store;
    }
    const Shortcuts& shortcuts() const { return m_shortcuts; }
    // Site icons are copied here: the web engine only serves icons of pages that are open.
    QString iconFolder() const { return AppSettingsWrap::dataFolder() + "/shortcut-icons"; }
    template <typename Change>
    bool change(Change apply)
    {
        if (!apply(m_shortcuts)) return false;
        m_shortcuts.save(m_path);
        removeUnusedIcons();
        emit changed();
        return true;
    }
signals:
    void changed();
private:
    void removeUnusedIcons()
    {
        QSet<QString> used;
        for (const auto& shortcut : m_shortcuts.list())
            if (!shortcut.iconFile.empty()) used.insert(qtconvert::toQString(shortcut.iconFile));
        QDir folder(iconFolder());
        for (const QString& name : folder.entryList({"*.png"}, QDir::Files))
            if (!used.contains(name)) folder.remove(name);
    }

    ShortcutStore()
        : m_path((AppSettingsWrap::dataFolder() + "/shortcuts.json").toStdString())
    {
        m_shortcuts.load(m_path);
    }
    Shortcuts m_shortcuts;
    std::string m_path;
};

} // namespace

NewTabPageWrap::NewTabPageWrap(QObject* parent)
    : QObject(parent)
{
    connect(ShortcutStore::instance(), &ShortcutStore::changed, this, &NewTabPageWrap::shortcutsChanged);
    m_timer.setSingleShot(true);
    connect(&m_timer, &QTimer::timeout, this, [this] {
        emit clockChanged();
        scheduleTick();
    });
    scheduleTick();
    connect(AppSettingsWrap::instance(), &AppSettingsWrap::blockedTotalChanged, this, &NewTabPageWrap::statsChanged);
}

// Wakes at the start of the next minute, so the clock turns over on time.
void NewTabPageWrap::scheduleTick()
{
    const QTime now = QTime::currentTime();
    m_timer.start((60 - now.second()) * 1000 - now.msec() + 20);
}

QString NewTabPageWrap::clock() const
{
    return QLocale().toString(QTime::currentTime(), QLocale::ShortFormat);
}

QString NewTabPageWrap::date() const
{
    return QLocale().toString(QDate::currentDate(), QStringLiteral("dddd, d MMMM"));
}

QString NewTabPageWrap::blockedText() const
{
    return QString::fromStdString(NewTabPage::countText(AppSettingsWrap::instance()->blockedTotal()));
}

QString NewTabPageWrap::bandwidthText() const
{
    return QString::fromStdString(NewTabPage::bandwidthText(AppSettingsWrap::instance()->blockedTotal()));
}

QString NewTabPageWrap::timeText() const
{
    return QString::fromStdString(NewTabPage::timeText(AppSettingsWrap::instance()->blockedTotal()));
}

QVariantList NewTabPageWrap::shortcuts() const
{
    QVariantList list;
    for (const auto& shortcut : ShortcutStore::instance()->shortcuts().list())
        list.push_back(QVariantMap{{"title", qtconvert::toQString(shortcut.title)},
                                   {"url", qtconvert::toQString(shortcut.url)},
                                   {"letter", qtconvert::toQString(Shortcuts::letter(shortcut.title)).toUpper()},
                                   {"icon", shortcut.iconFile.empty() ? QString()
                                            : QUrl::fromLocalFile(ShortcutStore::instance()->iconFolder() + "/"
                                                                  + qtconvert::toQString(shortcut.iconFile)).toString()}});
    return list;
}

bool NewTabPageWrap::canAddShortcut() const
{
    return !ShortcutStore::instance()->shortcuts().full();
}

bool NewTabPageWrap::addShortcut(const QString& title, const QString& address)
{
    return ShortcutStore::instance()->change([&](Shortcuts& s) { return s.add(qtconvert::toStd(title), qtconvert::toStd(address)); });
}

bool NewTabPageWrap::editShortcut(int index, const QString& title, const QString& address)
{
    return ShortcutStore::instance()->change(
        [&](Shortcuts& s) { return s.edit(index, qtconvert::toStd(title), qtconvert::toStd(address)); });
}

void NewTabPageWrap::removeShortcut(int index)
{
    ShortcutStore::instance()->change([index](Shortcuts& s) { return s.remove(index); });
}

void NewTabPageWrap::noteIcon(const QUrl& pageUrl, const QUrl& icon)
{
    // The view's icon is "image://favicon/<icon address>", served by the web engine's provider.
    const QString source = icon.toString();
    const QString prefix = QStringLiteral("image://favicon/");
    const std::string page = qtconvert::toStd(pageUrl);
    auto* store = ShortcutStore::instance();
    if (!source.startsWith(prefix) || !store->shortcuts().hasSite(page)) return;
    QQmlEngine* engine = qmlEngine(this);
    auto* provider = engine ? dynamic_cast<QQuickAsyncImageProvider*>(engine->imageProvider("favicon")) : nullptr;
    if (!provider) return;

    QQuickImageResponse* response = provider->requestImageResponse(source.mid(prefix.size()), QSize(64, 64));
    const std::string name = Shortcuts::iconFileName(page);
    const QString path = store->iconFolder() + "/" + qtconvert::toQString(name);
    connect(response, &QQuickImageResponse::finished, store, [response, store, page, name, path] {
        response->deleteLater();
        QQuickTextureFactory* texture = response->textureFactory();
        const QImage image = texture ? texture->image() : QImage();
        delete texture;
        if (image.isNull() || image.width() < 2) return;
        QDir().mkpath(store->iconFolder());
        if (!image.save(path, "PNG")) return;
        if (!store->change([&](Shortcuts& s) { return s.setIcon(page, name); })) emit store->changed();
    });
}

void NewTabPageWrap::moveShortcut(int from, int to)
{
    ShortcutStore::instance()->change([from, to](Shortcuts& s) { return s.move(from, to); });
}

#include "newTabPageWrap.moc"
