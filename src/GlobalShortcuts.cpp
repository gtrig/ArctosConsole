#include "GlobalShortcuts.h"

#include <QDBusArgument>
#include <QDBusInterface>
#include <QDBusMessage>
#include <QDBusMetaType>
#include <QDBusPendingCallWatcher>
#include <QDBusPendingReply>
#include <QDBusVariant>
#include <QKeySequence>
#include <QProcess>
#include <QRandomGenerator>
#include <QStringList>
#include <QDebug>

struct PortalShortcut {
    QString id;
    QVariantMap props;
};
Q_DECLARE_METATYPE(PortalShortcut)

QDBusArgument &operator<<(QDBusArgument &arg, const PortalShortcut &shortcut)
{
    arg.beginStructure();
    arg << shortcut.id << shortcut.props;
    arg.endStructure();
    return arg;
}

const QDBusArgument &operator>>(const QDBusArgument &arg, PortalShortcut &shortcut)
{
    arg.beginStructure();
    arg >> shortcut.id >> shortcut.props;
    arg.endStructure();
    return arg;
}

namespace {

QString nextToken(const QString &prefix)
{
    return prefix + QString::number(QRandomGenerator::global()->generate());
}

} // namespace

GlobalShortcuts::GlobalShortcuts(QObject *parent)
    : QObject(parent)
    , m_connectionName(QStringLiteral("arctosconsole-portal"))
{
    qDBusRegisterMetaType<PortalShortcut>();
    qDBusRegisterMetaType<QList<PortalShortcut>>();
    QDBusConnection::connectToBus(QDBusConnection::SessionBus, m_connectionName);
}

GlobalShortcuts::~GlobalShortcuts()
{
    QDBusConnection::disconnectFromBus(m_connectionName);
}

QDBusConnection GlobalShortcuts::bus() const
{
    return QDBusConnection(m_connectionName);
}

void GlobalShortcuts::setShortcut(const QString &shortcut)
{
    const QString next = shortcut.trimmed().isEmpty() ? QStringLiteral("F12") : shortcut.trimmed();
    if (m_shortcut == next)
        return;
    m_shortcut = next;
    if (!m_started)
        return;
    // GNOME keeps the previously approved system shortcut for this id and
    // ignores a later preferred_trigger. Update the stored system binding
    // before registering again, otherwise the drawer can close from the
    // in-window shortcut and never reopen.
    syncSystemShortcut();
    // BindShortcuts may be called only once per session, so a changed
    // combination needs a fresh session before it can be registered.
    closeSession();
    createSession();
}

void GlobalShortcuts::closeSession()
{
    if (m_sessionHandle.isEmpty())
        return;
    QDBusInterface session(QStringLiteral("org.freedesktop.portal.Desktop"),
                           m_sessionHandle,
                           QStringLiteral("org.freedesktop.portal.Session"),
                           bus());
    if (session.isValid())
        session.call(QStringLiteral("Close"));
    m_sessionHandle.clear();
    m_pending = PendingNone;
}

bool GlobalShortcuts::registerHostAppId()
{
    QDBusConnection conn = bus();
    QDBusInterface registry(QStringLiteral("org.freedesktop.portal.Desktop"),
                            QStringLiteral("/org/freedesktop/portal/desktop"),
                            QStringLiteral("org.freedesktop.host.portal.Registry"),
                            conn);
    if (!registry.isValid()) {
        qWarning() << "host portal registry unavailable:" << registry.lastError().message();
        return false;
    }
    const QDBusMessage reply = registry.call(QStringLiteral("Register"),
                                             QStringLiteral("io.arctosweblabs.ArctosConsole"),
                                             QVariantMap());
    if (reply.type() == QDBusMessage::ErrorMessage) {
        qWarning() << "portal app id register failed:" << reply.errorMessage();
        return false;
    }
    qInfo() << "portal app id registered";
    return true;
}

void GlobalShortcuts::start()
{
    if (m_started)
        return;
    m_started = true;
    qInfo() << "global shortcuts starting";
    if (!registerHostAppId())
        return;
    syncSystemShortcut();

    QDBusConnection conn = bus();
    conn.connect(QStringLiteral("org.freedesktop.portal.Desktop"),
                 QStringLiteral("/org/freedesktop/portal/desktop"),
                 QStringLiteral("org.freedesktop.portal.GlobalShortcuts"),
                 QStringLiteral("Activated"),
                 this,
                 SLOT(onActivated(QDBusObjectPath,QString,qulonglong,QVariantMap)));
    createSession();
}

void GlobalShortcuts::onActivated(const QDBusObjectPath &session, const QString &shortcutId,
                                  qulonglong timestamp, const QVariantMap &options)
{
    Q_UNUSED(timestamp);
    Q_UNUSED(options);
    if (!m_sessionHandle.isEmpty() && session.path() != m_sessionHandle)
        return;
    if (shortcutId == QLatin1String("toggle"))
        emit activated();
}

QString GlobalShortcuts::portalTrigger() const
{
    const QKeySequence seq(m_shortcut);
    if (seq.isEmpty())
        return QStringLiteral("F12");

    const QKeyCombination combo = seq[0];
    QStringList parts;
    const Qt::KeyboardModifiers mods = combo.keyboardModifiers();
    if (mods & Qt::ControlModifier)
        parts.append(QStringLiteral("CTRL"));
    if (mods & Qt::AltModifier)
        parts.append(QStringLiteral("ALT"));
    if (mods & Qt::ShiftModifier)
        parts.append(QStringLiteral("SHIFT"));
    if (mods & Qt::MetaModifier)
        parts.append(QStringLiteral("LOGO"));

    QString key = QKeySequence(combo.key()).toString(QKeySequence::PortableText);
    if (key == QLatin1String("Esc"))
        key = QStringLiteral("Escape");
    else if (key == QLatin1String("Return") || key == QLatin1String("Enter"))
        key = QStringLiteral("Return");
    else if (key == QLatin1String("Space"))
        key = QStringLiteral("space");
    else if (key.size() == 1)
        key = key.toLower();
    parts.append(key.isEmpty() ? QStringLiteral("F12") : key);
    return parts.join(QLatin1Char('+'));
}

QString GlobalShortcuts::gnomeTrigger() const
{
    const QKeySequence seq(m_shortcut);
    if (seq.isEmpty())
        return QStringLiteral("F12");

    const QKeyCombination combo = seq[0];
    QString trigger;
    const Qt::KeyboardModifiers mods = combo.keyboardModifiers();
    if (mods & Qt::ControlModifier)
        trigger += QLatin1String("<Control>");
    if (mods & Qt::AltModifier)
        trigger += QLatin1String("<Alt>");
    if (mods & Qt::ShiftModifier)
        trigger += QLatin1String("<Shift>");
    if (mods & Qt::MetaModifier)
        trigger += QLatin1String("<Super>");

    QString key = QKeySequence(combo.key()).toString(QKeySequence::PortableText);
    if (key == QLatin1String("Esc"))
        key = QStringLiteral("Escape");
    else if (key == QLatin1String("Return") || key == QLatin1String("Enter"))
        key = QStringLiteral("Return");
    else if (key == QLatin1String("Space"))
        key = QStringLiteral("space");
    else if (key.size() == 1)
        key = key.toLower();
    trigger += key.isEmpty() ? QStringLiteral("F12") : key;
    return trigger;
}

void GlobalShortcuts::syncSystemShortcut()
{
    const QString desktop = qEnvironmentVariable("XDG_CURRENT_DESKTOP");
    if (!desktop.contains(QLatin1String("GNOME"), Qt::CaseInsensitive))
        return;

    const QString schema = QStringLiteral(
        "org.gnome.settings-daemon.global-shortcuts.application:"
        "/org/gnome/settings-daemon/global-shortcuts/io.arctosweblabs.ArctosConsole/");
    const QString value = QStringLiteral(
        "[('toggle', {'shortcuts': <['%1']>, 'description': <'Toggle ArctosConsole'>})]")
                              .arg(gnomeTrigger());

    QProcess proc;
    proc.start(QStringLiteral("gsettings"),
               {QStringLiteral("set"), schema, QStringLiteral("shortcuts"), value});
    if (!proc.waitForFinished(2000) || proc.exitCode() != 0) {
        qWarning() << "could not update system shortcut"
                    << proc.readAllStandardError();
        return;
    }
    qInfo() << "system shortcut set to" << gnomeTrigger();
}

QString GlobalShortcuts::requestPath(const QString &token) const
{
    QString sender = bus().baseService();
    if (sender.startsWith(QLatin1Char(':')))
        sender.remove(0, 1);
    sender.replace(QLatin1Char('.'), QLatin1Char('_'));
    return QStringLiteral("/org/freedesktop/portal/desktop/request/%1/%2").arg(sender, token);
}

QString GlobalShortcuts::variantString(const QVariant &value) const
{
    if (value.metaType() == QMetaType::fromType<QDBusObjectPath>())
        return value.value<QDBusObjectPath>().path();
    if (value.metaType() == QMetaType::fromType<QDBusVariant>())
        return variantString(value.value<QDBusVariant>().variant());
    return value.toString();
}

void GlobalShortcuts::createSession()
{
    QDBusConnection conn = bus();
    QDBusInterface iface(QStringLiteral("org.freedesktop.portal.Desktop"),
                         QStringLiteral("/org/freedesktop/portal/desktop"),
                         QStringLiteral("org.freedesktop.portal.GlobalShortcuts"),
                         conn);
    if (!iface.isValid()) {
        qWarning() << "global shortcuts portal unavailable:" << iface.lastError().message();
        return;
    }

    const QString token = nextToken(QStringLiteral("arctos"));
    QVariantMap options;
    options.insert(QStringLiteral("handle_token"), token);
    options.insert(QStringLiteral("session_handle_token"), QStringLiteral("arctosconsole"));

    // Subscribe before the call: the portal can emit Response before CreateSession returns.
    m_pending = PendingSession;
    watchRequest(requestPath(token));

    auto *watcher = new QDBusPendingCallWatcher(
        iface.asyncCall(QStringLiteral("CreateSession"), options), this);
    connect(watcher, &QDBusPendingCallWatcher::finished, this, &GlobalShortcuts::onSessionCreated);
}

void GlobalShortcuts::watchRequest(const QString &requestPath)
{
    if (!m_pendingRequest.isEmpty() && m_pendingRequest != requestPath) {
        bus().disconnect(QStringLiteral("org.freedesktop.portal.Desktop"),
                         m_pendingRequest,
                         QStringLiteral("org.freedesktop.portal.Request"),
                         QStringLiteral("Response"),
                         this,
                         SLOT(onRequestResponse(uint,QVariantMap)));
    }
    m_pendingRequest = requestPath;
    const bool ok = bus().connect(QStringLiteral("org.freedesktop.portal.Desktop"),
                                  m_pendingRequest,
                                  QStringLiteral("org.freedesktop.portal.Request"),
                                  QStringLiteral("Response"),
                                  this,
                                  SLOT(onRequestResponse(uint,QVariantMap)));
    if (!ok)
        qWarning() << "global shortcuts could not watch" << m_pendingRequest;
}

void GlobalShortcuts::onSessionCreated(QDBusPendingCallWatcher *watcher)
{
    watcher->deleteLater();
    QDBusPendingReply<QDBusObjectPath> reply = *watcher;
    if (reply.isError()) {
        qWarning() << "global shortcuts session failed:" << reply.error().message();
        m_pending = PendingNone;
        return;
    }
    const QString path = reply.value().path();
    qInfo() << "global shortcuts session reply" << path;
    if (path.contains(QLatin1String("/session/"))) {
        m_sessionHandle = path;
        m_pending = PendingNone;
        bindShortcut();
        return;
    }
    if (path != m_pendingRequest)
        watchRequest(path);
}

void GlobalShortcuts::onRequestResponse(uint code, const QVariantMap &results)
{
    qInfo() << "global shortcuts request response" << code << results.keys();
    if (code != 0) {
        qWarning() << "global shortcuts request failed:" << code;
        m_pending = PendingNone;
        return;
    }
    if (m_pending == PendingSession) {
        m_sessionHandle = variantString(results.value(QStringLiteral("session_handle")));
        m_pending = PendingNone;
        if (m_sessionHandle.isEmpty()) {
            qWarning() << "global shortcuts session handle missing";
            return;
        }
        bindShortcut();
        return;
    }
    if (m_pending == PendingBind) {
        m_pending = PendingNone;
        const QVariant raw = results.value(QStringLiteral("shortcuts"));
        if (raw.metaType() == QMetaType::fromType<QDBusArgument>()) {
            const QDBusArgument arg = raw.value<QDBusArgument>();
            QList<PortalShortcut> bound;
            arg >> bound;
            for (const PortalShortcut &item : bound) {
                qInfo() << "global shortcuts bound" << item.id
                        << item.props.value(QStringLiteral("trigger_description")).toString()
                        << item.props.value(QStringLiteral("description")).toString();
            }
            if (bound.isEmpty())
                qWarning() << "global shortcuts bind returned no shortcuts";
        } else {
            qInfo() << "global shortcuts bound" << raw;
        }
    }
}

void GlobalShortcuts::bindShortcut()
{
    if (m_sessionHandle.isEmpty())
        return;

    PortalShortcut shortcut;
    shortcut.id = QStringLiteral("toggle");
    shortcut.props.insert(QStringLiteral("description"), QStringLiteral("Toggle ArctosConsole"));
    shortcut.props.insert(QStringLiteral("preferred_trigger"), portalTrigger());
    qInfo() << "global shortcuts binding" << m_shortcut << "as" << portalTrigger();
    const QList<PortalShortcut> shortcuts{shortcut};

    const QString token = nextToken(QStringLiteral("bind"));
    QVariantMap options;
    options.insert(QStringLiteral("handle_token"), token);

    m_pending = PendingBind;
    watchRequest(requestPath(token));

    QDBusInterface iface(QStringLiteral("org.freedesktop.portal.Desktop"),
                         QStringLiteral("/org/freedesktop/portal/desktop"),
                         QStringLiteral("org.freedesktop.portal.GlobalShortcuts"),
                         bus());
    auto *watcher = new QDBusPendingCallWatcher(
        iface.asyncCall(QStringLiteral("BindShortcuts"),
                        QVariant::fromValue(QDBusObjectPath(m_sessionHandle)),
                        QVariant::fromValue(shortcuts),
                        QString(),
                        options),
        this);
    connect(watcher, &QDBusPendingCallWatcher::finished, this, &GlobalShortcuts::onBindFinished);
}

void GlobalShortcuts::onBindFinished(QDBusPendingCallWatcher *watcher)
{
    watcher->deleteLater();
    QDBusPendingReply<QDBusObjectPath> reply = *watcher;
    if (reply.isError()) {
        qWarning() << "global shortcuts bind failed:" << reply.error().message();
        m_pending = PendingNone;
        return;
    }
    const QString path = reply.value().path();
    qInfo() << "global shortcuts bind reply" << path;
    if (!path.isEmpty() && path != m_pendingRequest)
        watchRequest(path);
}
