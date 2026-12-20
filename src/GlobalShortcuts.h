#pragma once

#include <QDBusConnection>
#include <QDBusObjectPath>
#include <QObject>
#include <QString>
#include <QVariantMap>

class QDBusPendingCallWatcher;

// Registers a compositor-global toggle shortcut through the
// xdg-desktop-portal GlobalShortcuts interface. On failure the in-window
// shortcut and `arctosconsole toggle` still work.
class GlobalShortcuts : public QObject {
    Q_OBJECT
public:
    explicit GlobalShortcuts(QObject *parent = nullptr);
    ~GlobalShortcuts() override;

    void setShortcut(const QString &shortcut);

public slots:
    void start();

signals:
    void activated();

public slots:
    void onActivated(const QDBusObjectPath &session, const QString &shortcutId,
                     qulonglong timestamp, const QVariantMap &options);
    void onRequestResponse(uint code, const QVariantMap &results);

private:
    void createSession();
    void closeSession();
    void bindShortcut();
    void watchRequest(const QString &requestPath);
    void onSessionCreated(QDBusPendingCallWatcher *watcher);
    void onBindFinished(QDBusPendingCallWatcher *watcher);
    QString portalTrigger() const;
    QString gnomeTrigger() const;
    QString requestPath(const QString &token) const;
    QString variantString(const QVariant &value) const;
    bool registerHostAppId();
    void syncSystemShortcut();

    QDBusConnection bus() const;

    QString m_shortcut = QStringLiteral("F12");
    QString m_sessionHandle;
    QString m_connectionName;
    QString m_pendingRequest;
    enum Pending { PendingNone, PendingSession, PendingBind } m_pending = PendingNone;
    bool m_started = false;
};
