#include "SessionManager.h"
#include "VTermBridge.h"

SessionManager::SessionManager(QObject *parent)
    : QObject(parent)
{
    auto *first = new VTermBridge(this);
    first->start();
    m_bridges.append(first);
    connect(first, &VTermBridge::titleChanged, this, [this] {
        emit titleChanged();
        emit sessionsChanged();
    });
}

QVariantList SessionManager::sessions() const
{
    QVariantList list;
    for (int i = 0; i < m_bridges.size(); ++i) {
        VTermBridge *bridge = m_bridges.at(i);
        QVariantMap entry;
        entry.insert(QStringLiteral("index"), i);
        entry.insert(QStringLiteral("bridge"), QVariant::fromValue(bridge));
        entry.insert(QStringLiteral("title"), bridge->title());
        list.append(entry);
    }
    return list;
}

QString SessionManager::currentTitle() const
{
    if (m_bridges.isEmpty())
        return QString();
    return m_bridges.at(qBound(0, m_current, m_bridges.size() - 1))->title();
}

VTermBridge *SessionManager::bridgeAt(int index) const
{
    if (index < 0 || index >= m_bridges.size())
        return nullptr;
    return m_bridges.at(index);
}

void SessionManager::setCurrentIndex(int index)
{
    m_current = qBound(0, index, qMax(0, m_bridges.size() - 1));
    emit currentChanged();
    emit titleChanged();
}

void SessionManager::addSession()
{
    auto *bridge = new VTermBridge(this);
    bridge->start();
    m_bridges.append(bridge);
    connect(bridge, &VTermBridge::titleChanged, this, [this] {
        emit titleChanged();
        emit sessionsChanged();
    });
    m_current = m_bridges.size() - 1;
    emit sessionsChanged();
    emit currentChanged();
    emit titleChanged();
}

void SessionManager::closeSession(int index)
{
    if (index < 0 || index >= m_bridges.size() || m_bridges.size() <= 1)
        return;
    VTermBridge *bridge = m_bridges.takeAt(index);
    bridge->deleteLater();
    if (m_current >= m_bridges.size())
        m_current = m_bridges.size() - 1;
    emit sessionsChanged();
    emit currentChanged();
    emit titleChanged();
}