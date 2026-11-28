#include "passwordVaultWrap.h"

#include "appSettingsWrap.h"

#include <QDBusArgument>
#include <QDBusConnection>
#include <QDBusConnectionInterface>
#include <QDBusInterface>
#include <QDBusMetaType>
#include <QDBusObjectPath>
#include <QDBusReply>
#include <QDBusVariant>
#include <QDateTime>
#include <QEventLoop>
#include <QMap>
#include <QRandomGenerator>

// ---------------------------------------------------------------- Secret Service over D-Bus

namespace {

const QString kService = QStringLiteral("org.freedesktop.secrets");
const QString kServicePath = QStringLiteral("/org/freedesktop/secrets");
const QString kServiceInterface = QStringLiteral("org.freedesktop.Secret.Service");
const QString kItemInterface = QStringLiteral("org.freedesktop.Secret.Item");
const QString kCollectionInterface = QStringLiteral("org.freedesktop.Secret.Collection");
const QString kPromptInterface = QStringLiteral("org.freedesktop.Secret.Prompt");
const QString kLabel = QStringLiteral("LiteWeb Safe Storage");

using Attributes = QMap<QString, QString>;

Attributes attributes()
{
    return {{QStringLiteral("application"), QStringLiteral("LiteWeb")}};
}

} // namespace

// The Secret Service's (oayays): session, parameters, value, content type.
struct Secret {
    QDBusObjectPath session;
    QByteArray parameters;
    QByteArray value;
    QString contentType;
};
Q_DECLARE_METATYPE(Secret)

QDBusArgument& operator<<(QDBusArgument& argument, const Secret& secret)
{
    argument.beginStructure();
    argument << secret.session << secret.parameters << secret.value << secret.contentType;
    argument.endStructure();
    return argument;
}

const QDBusArgument& operator>>(const QDBusArgument& argument, Secret& secret)
{
    argument.beginStructure();
    argument >> secret.session >> secret.parameters >> secret.value >> secret.contentType;
    argument.endStructure();
    return argument;
}

namespace {

// Waits for a keyring prompt (unlocking the keyring) to be answered.
class PromptWaiter : public QObject {
    Q_OBJECT
public:
    bool dismissed = true;
public slots:
    void completed(bool wasDismissed, const QDBusVariant&)
    {
        dismissed = wasDismissed;
        emit done();
    }
signals:
    void done();
};

bool answerPrompt(const QDBusObjectPath& prompt)
{
    if (prompt.path() == QLatin1String("/")) return true;
    QDBusConnection bus = QDBusConnection::sessionBus();
    PromptWaiter waiter;
    bus.connect(kService, prompt.path(), kPromptInterface, QStringLiteral("Completed"), &waiter,
                SLOT(completed(bool, QDBusVariant)));
    QEventLoop loop;
    QObject::connect(&waiter, &PromptWaiter::done, &loop, &QEventLoop::quit);
    QDBusInterface(kService, prompt.path(), kPromptInterface, bus).call(QStringLiteral("Prompt"), QString());
    QTimer::singleShot(120000, &loop, &QEventLoop::quit);
    loop.exec();
    return !waiter.dismissed;
}

void registerTypes()
{
    static bool done = false;
    if (done) return;
    done = true;
    qDBusRegisterMetaType<Secret>();
    qDBusRegisterMetaType<Attributes>();
}

// Opens a "plain" session: the secret travels unencrypted over the (private, per-user) session bus.
QDBusObjectPath openSession(QDBusInterface& service)
{
    const QDBusMessage reply = service.call(QStringLiteral("OpenSession"), QStringLiteral("plain"),
                                            QVariant::fromValue(QDBusVariant(QString())));
    if (reply.type() != QDBusMessage::ReplyMessage || reply.arguments().size() < 2) return {};
    return reply.arguments().at(1).value<QDBusObjectPath>();
}

QList<QDBusObjectPath> paths(const QVariant& value)
{
    QList<QDBusObjectPath> list;
    const QDBusArgument argument = value.value<QDBusArgument>();
    argument >> list;
    return list;
}

// The key's item: [unlocked items, locked items].
std::pair<QList<QDBusObjectPath>, QList<QDBusObjectPath>> findItems(QDBusInterface& service)
{
    const QDBusMessage reply = service.call(QStringLiteral("SearchItems"), QVariant::fromValue(attributes()));
    if (reply.type() != QDBusMessage::ReplyMessage || reply.arguments().size() < 2) return {};
    return {paths(reply.arguments().at(0)), paths(reply.arguments().at(1))};
}

bool unlockPaths(QDBusInterface& service, const QList<QDBusObjectPath>& objects)
{
    if (objects.isEmpty()) return true;
    const QDBusMessage reply = service.call(QStringLiteral("Unlock"), QVariant::fromValue(objects));
    if (reply.type() != QDBusMessage::ReplyMessage || reply.arguments().size() < 2) return false;
    return answerPrompt(reply.arguments().at(1).value<QDBusObjectPath>());
}

std::optional<QByteArray> readSecret(const QDBusObjectPath& item, const QDBusObjectPath& session)
{
    QDBusInterface itemInterface(kService, item.path(), kItemInterface, QDBusConnection::sessionBus());
    const QDBusMessage reply = itemInterface.call(QStringLiteral("GetSecret"), QVariant::fromValue(session));
    if (reply.type() != QDBusMessage::ReplyMessage || reply.arguments().isEmpty()) return std::nullopt;
    Secret secret;
    reply.arguments().at(0).value<QDBusArgument>() >> secret;
    return secret.value;
}

bool createSecret(QDBusInterface& service, const QDBusObjectPath& session, const QByteArray& value)
{
    QDBusReply<QDBusObjectPath> alias = service.call(QStringLiteral("ReadAlias"), QStringLiteral("default"));
    if (!alias.isValid() || alias.value().path() == QLatin1String("/")) return false;
    const QDBusObjectPath collection = alias.value();
    if (!unlockPaths(service, {collection})) return false;
    QVariantMap properties;
    properties.insert(QStringLiteral("org.freedesktop.Secret.Item.Label"), kLabel);
    properties.insert(QStringLiteral("org.freedesktop.Secret.Item.Attributes"), QVariant::fromValue(attributes()));
    const Secret secret{session, {}, value, QStringLiteral("text/plain")};
    QDBusInterface collectionInterface(kService, collection.path(), kCollectionInterface, QDBusConnection::sessionBus());
    const QDBusMessage reply = collectionInterface.call(QStringLiteral("CreateItem"), properties,
                                                        QVariant::fromValue(secret), true);
    if (reply.type() != QDBusMessage::ReplyMessage || reply.arguments().size() < 2) return false;
    return answerPrompt(reply.arguments().at(1).value<QDBusObjectPath>());
}

} // namespace

// ---------------------------------------------------------------- the vault

PasswordVaultWrap* PasswordVaultWrap::instance()
{
    static PasswordVaultWrap* vault = new PasswordVaultWrap;
    return vault;
}

PasswordVaultWrap::PasswordVaultWrap()
    : m_path(AppSettingsWrap::dataFolder() + "/passwords.json")
{
    m_vault.load(m_path.toStdString());
}

void PasswordVaultWrap::save()
{
    m_vault.save(m_path.toStdString());
}

long long PasswordVaultWrap::now()
{
    return QDateTime::currentSecsSinceEpoch();
}

bool PasswordVaultWrap::keyringAvailable()
{
    QDBusConnectionInterface* bus = QDBusConnection::sessionBus().interface();
    if (!bus) return false;
    if (bus->isServiceRegistered(kService)) return true;
    return bus->activatableServiceNames().value().contains(kService);
}

bool PasswordVaultWrap::unlock()
{
    if (m_vault.hasKey()) return true;
    if (!keyringAvailable()) return false;
    registerTypes();
    QDBusInterface service(kService, kServicePath, kServiceInterface, QDBusConnection::sessionBus());
    const QDBusObjectPath session = openSession(service);
    if (session.path().isEmpty()) return false;

    auto [unlocked, locked] = findItems(service);
    if (unlocked.isEmpty() && !locked.isEmpty()) {
        if (!unlockPaths(service, locked)) return false;
        unlocked = findItems(service).first;
    }
    QByteArray encoded;
    if (!unlocked.isEmpty()) {
        const auto value = readSecret(unlocked.first(), session);
        if (!value) return false;
        encoded = *value;
    } else {
        // First use: a new random key.
        QByteArray key(32, Qt::Uninitialized);
        QRandomGenerator::system()->fillRange(reinterpret_cast<quint32*>(key.data()), key.size() / 4);
        encoded = key.toBase64();
        if (!createSecret(service, session, encoded)) return false;
    }
    const QByteArray key = QByteArray::fromBase64(encoded);
    if (key.size() != 32) return false;
    chacha20poly1305::Key bytes{};
    std::copy(key.begin(), key.end(), bytes.begin());
    m_vault.setKey(bytes);
    return true;
}

void PasswordVaultWrap::forgetKey()
{
    if (!keyringAvailable()) return;
    registerTypes();
    QDBusInterface service(kService, kServicePath, kServiceInterface, QDBusConnection::sessionBus());
    auto [unlocked, locked] = findItems(service);
    unlocked.append(locked);
    for (const QDBusObjectPath& item : unlocked) {
        QDBusInterface itemInterface(kService, item.path(), kItemInterface, QDBusConnection::sessionBus());
        const QDBusMessage reply = itemInterface.call(QStringLiteral("Delete"));
        if (reply.type() == QDBusMessage::ReplyMessage && !reply.arguments().isEmpty())
            answerPrompt(reply.arguments().at(0).value<QDBusObjectPath>());
    }
}

#include "passwordVaultWrap.moc"
