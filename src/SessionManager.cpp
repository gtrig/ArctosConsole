#include "SessionManager.h"
#include "VTermBridge.h"

#include <QVariantMap>

SessionManager::SessionManager(QObject *parent)
    : QObject(parent)
{
    auto *first = new VTermBridge(this);
    first->start();
    m_bridges.append(first);
    m_customTitles.append(QString());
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
        entry.insert(QStringLiteral("title"), displayTitle(i));
        entry.insert(QStringLiteral("customTitle"), !m_customTitles.at(i).isEmpty());
        list.append(entry);
    }
    return list;
}

QString SessionManager::currentTitle() const
{
    if (m_bridges.isEmpty())
        return QString();
    return displayTitle(qBound(0, m_current, m_bridges.size() - 1));
}

QString SessionManager::displayTitle(int index) const
{
    if (index < 0 || index >= m_bridges.size())
        return QString();
    if (index < m_customTitles.size() && !m_customTitles.at(index).isEmpty())
        return m_customTitles.at(index);
    return m_bridges.at(index)->title();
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
    m_customTitles.append(QString());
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
    if (index < 0 || index >= m_bridges.size())
        return;
    if (m_bridges.size() == 1) {
        m_customTitles[0].clear();
        m_bridges[0]->restart();
        emit sessionsChanged();
        emit titleChanged();
        return;
    }
    VTermBridge *bridge = m_bridges.takeAt(index);
    m_customTitles.removeAt(index);
    bridge->deleteLater();
    if (m_current > index)
        --m_current;
    if (m_current >= m_bridges.size())
        m_current = m_bridges.size() - 1;
    emit sessionsChanged();
    emit currentChanged();
    emit titleChanged();
}

void SessionManager::renameSession(int index, const QString &title)
{
    if (index < 0 || index >= m_bridges.size())
        return;
    const QString next = title.trimmed();
    if (m_customTitles[index] == next)
        return;
    m_customTitles[index] = next;
    emit sessionsChanged();
    emit titleChanged();
}

void SessionManager::restartAll()
{
    for (VTermBridge *bridge : m_bridges)
        bridge->restart();
    emit sessionsChanged();
    emit titleChanged();
}