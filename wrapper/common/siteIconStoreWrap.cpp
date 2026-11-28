#include "siteIconStoreWrap.h"

#include "appSettingsWrap.h"
#include "bookmarkStoreWrap.h"
#include "common/url/urlutils.h"
#include "qtConvert.h"

#include <QDir>
#include <QImage>
#include <QQmlEngine>
#include <QQuickImageProvider>

SiteIconStoreWrap* SiteIconStoreWrap::instance()
{
    static SiteIconStoreWrap* store = new SiteIconStoreWrap;
    return store;
}

SiteIconStoreWrap::SiteIconStoreWrap()
    : m_folder(AppSettingsWrap::dataFolder() + "/site-icons")
{
    for (const QString& name : QDir(m_folder).entryList({"*.png"}, QDir::Files)) m_files.insert(name);
}

QUrl SiteIconStoreWrap::iconFor(const QString& pageUrl) const
{
    const QString name = qtconvert::toQString(BookmarkStore::iconFileName(qtconvert::toStd(pageUrl)));
    if (name.isEmpty() || !m_files.contains(name)) return {};
    return QUrl::fromLocalFile(m_folder + "/" + name);
}

void SiteIconStoreWrap::note(QQmlEngine* engine, const QUrl& pageUrl, const QUrl& icon)
{
    const QString source = icon.toString();
    const QString prefix = QStringLiteral("image://favicon/");
    const std::string page = qtconvert::toStd(pageUrl);
    const QString name = qtconvert::toQString(BookmarkStore::iconFileName(page));
    if (!engine || name.isEmpty() || !source.startsWith(prefix)) return;
    if (!BookmarkStoreWrap::instance()->store().hasHost(urlutils::hostOf(page))) return;
    auto* provider = dynamic_cast<QQuickAsyncImageProvider*>(engine->imageProvider("favicon"));
    if (!provider) return;

    QQuickImageResponse* response = provider->requestImageResponse(source.mid(prefix.size()), QSize(32, 32));
    connect(response, &QQuickImageResponse::finished, this, [this, response, name] {
        response->deleteLater();
        QQuickTextureFactory* texture = response->textureFactory();
        const QImage image = texture ? texture->image() : QImage();
        delete texture;
        if (image.isNull() || image.width() < 2) return;
        QDir().mkpath(m_folder);
        if (!image.save(m_folder + "/" + name, "PNG")) return;
        m_files.insert(name);
        emit changed();
    });
}
