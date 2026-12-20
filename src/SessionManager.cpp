#include "SessionManager.h"
#include "VTermBridge.h"

#include <QtGlobal>
#include <QVariantMap>

SessionManager::SessionManager(QObject *parent)
    : QObject(parent)
{
    Tab tab;
    tab.root = makeLeaf();
    tab.focusedId = tab.root->id;
    m_tabs.append(tab);
}

SessionManager::~SessionManager()
{
    for (Tab &tab : m_tabs)
        destroyNode(tab.root, false);
    m_tabs.clear();
}

SessionManager::Node *SessionManager::makeLeaf()
{
    auto *node = new Node;
    node->id = m_nextId++;
    node->bridge = new VTermBridge(this);
    node->bridge->start();
    watchBridge(node->bridge);
    return node;
}

void SessionManager::watchBridge(VTermBridge *bridge)
{
    connect(bridge, &VTermBridge::titleChanged, this, [this] {
        emit titleChanged();
        emit sessionsChanged();
    });
}

void SessionManager::destroyNode(Node *node, bool deleteBridge)
{
    if (!node)
        return;
    destroyNode(node->first, deleteBridge);
    destroyNode(node->second, deleteBridge);
    if (deleteBridge && node->bridge)
        node->bridge->deleteLater();
    delete node;
}

SessionManager::Node *SessionManager::findNode(Node *node, int id) const
{
    if (!node)
        return nullptr;
    if (node->id == id)
        return node;
    if (Node *found = findNode(node->first, id))
        return found;
    return findNode(node->second, id);
}

SessionManager::Node *SessionManager::findParent(Node *node, int id) const
{
    if (!node || !node->split)
        return nullptr;
    if ((node->first && node->first->id == id) || (node->second && node->second->id == id))
        return node;
    if (Node *found = findParent(node->first, id))
        return found;
    return findParent(node->second, id);
}

void SessionManager::collectLeaves(Node *node, QVector<VTermBridge *> *out) const
{
    if (!node)
        return;
    if (!node->split) {
        if (node->bridge)
            out->append(node->bridge);
        return;
    }
    collectLeaves(node->first, out);
    collectLeaves(node->second, out);
}

QString SessionManager::leafTitle(Node *node) const
{
    if (!node || node->split || !node->bridge)
        return QString();
    return node->bridge->title();
}

QVariantMap SessionManager::nodeMap(Node *node) const
{
    QVariantMap map;
    if (!node)
        return map;
    map.insert(QStringLiteral("id"), node->id);
    if (!node->split) {
        map.insert(QStringLiteral("type"), QStringLiteral("leaf"));
        map.insert(QStringLiteral("bridge"), QVariant::fromValue(node->bridge));
        map.insert(QStringLiteral("title"), leafTitle(node));
        return map;
    }
    map.insert(QStringLiteral("type"), QStringLiteral("split"));
    map.insert(QStringLiteral("orientation"), node->orientation);
    map.insert(QStringLiteral("ratio"), node->ratio);
    map.insert(QStringLiteral("first"), nodeMap(node->first));
    map.insert(QStringLiteral("second"), nodeMap(node->second));
    return map;
}

QVariantList SessionManager::tabs() const
{
    QVariantList list;
    for (int i = 0; i < m_tabs.size(); ++i) {
        const Tab &tab = m_tabs.at(i);
        QVariantMap entry;
        entry.insert(QStringLiteral("index"), i);
        entry.insert(QStringLiteral("title"), displayTitle(i));
        entry.insert(QStringLiteral("customTitle"), !tab.customTitle.isEmpty());
        entry.insert(QStringLiteral("focusedId"), tab.focusedId);
        entry.insert(QStringLiteral("root"), nodeMap(tab.root));
        list.append(entry);
    }
    return list;
}

QVariantList SessionManager::sessions() const
{
    // Flat leaf list kept for settings history updates and older callers.
    QVariantList list;
    int index = 0;
    for (const Tab &tab : m_tabs) {
        QVector<VTermBridge *> leaves;
        collectLeaves(tab.root, &leaves);
        for (VTermBridge *bridge : leaves) {
            QVariantMap entry;
            entry.insert(QStringLiteral("index"), index++);
            entry.insert(QStringLiteral("bridge"), QVariant::fromValue(bridge));
            entry.insert(QStringLiteral("title"), bridge->title());
            list.append(entry);
        }
    }
    return list;
}

QString SessionManager::displayTitle(int index) const
{
    if (index < 0 || index >= m_tabs.size())
        return QString();
    const Tab &tab = m_tabs.at(index);
    if (!tab.customTitle.isEmpty())
        return tab.customTitle;
    if (Node *focused = findNode(tab.root, tab.focusedId))
        return leafTitle(focused);
    return leafTitle(tab.root);
}

QString SessionManager::currentTitle() const
{
    if (m_tabs.isEmpty())
        return QString();
    return displayTitle(qBound(0, m_current, m_tabs.size() - 1));
}

int SessionManager::focusedPaneId() const
{
    const Tab *tab = currentTab();
    return tab ? tab->focusedId : 0;
}

SessionManager::Tab *SessionManager::currentTab()
{
    if (m_current < 0 || m_current >= m_tabs.size())
        return nullptr;
    return &m_tabs[m_current];
}

const SessionManager::Tab *SessionManager::currentTab() const
{
    if (m_current < 0 || m_current >= m_tabs.size())
        return nullptr;
    return &m_tabs[m_current];
}

VTermBridge *SessionManager::bridgeAt(int index) const
{
    QVector<VTermBridge *> leaves;
    for (const Tab &tab : m_tabs)
        collectLeaves(tab.root, &leaves);
    if (index < 0 || index >= leaves.size())
        return nullptr;
    return leaves.at(index);
}

void SessionManager::setCurrentIndex(int index)
{
    m_current = qBound(0, index, qMax(0, m_tabs.size() - 1));
    emit currentChanged();
    emit titleChanged();
}

void SessionManager::addSession()
{
    Tab tab;
    tab.root = makeLeaf();
    tab.focusedId = tab.root->id;
    m_tabs.append(tab);
    m_current = m_tabs.size() - 1;
    emit sessionsChanged();
    emit currentChanged();
    emit titleChanged();
}

void SessionManager::closeSession(int index)
{
    if (index < 0 || index >= m_tabs.size())
        return;
    if (m_tabs.size() == 1) {
        Tab &tab = m_tabs[0];
        tab.customTitle.clear();
        destroyNode(tab.root, true);
        tab.root = makeLeaf();
        tab.focusedId = tab.root->id;
        emit sessionsChanged();
        emit currentChanged();
        emit titleChanged();
        return;
    }
    destroyNode(m_tabs[index].root, true);
    m_tabs.removeAt(index);
    if (m_current > index)
        --m_current;
    if (m_current >= m_tabs.size())
        m_current = m_tabs.size() - 1;
    emit sessionsChanged();
    emit currentChanged();
    emit titleChanged();
}

void SessionManager::renameSession(int index, const QString &title)
{
    if (index < 0 || index >= m_tabs.size())
        return;
    const QString next = title.trimmed();
    if (m_tabs[index].customTitle == next)
        return;
    m_tabs[index].customTitle = next;
    emit sessionsChanged();
    emit titleChanged();
}

void SessionManager::restartAll()
{
    for (const Tab &tab : m_tabs) {
        QVector<VTermBridge *> leaves;
        collectLeaves(tab.root, &leaves);
        for (VTermBridge *bridge : leaves)
            bridge->restart();
    }
    emit sessionsChanged();
    emit titleChanged();
}

void SessionManager::focusPane(int paneId)
{
    for (int i = 0; i < m_tabs.size(); ++i) {
        Node *node = findNode(m_tabs[i].root, paneId);
        if (!node || node->split)
            continue;
        const bool changed = m_current != i || m_tabs[i].focusedId != paneId;
        m_current = i;
        m_tabs[i].focusedId = paneId;
        if (!changed)
            return;
        emit sessionsChanged();
        emit currentChanged();
        emit titleChanged();
        return;
    }
}

void SessionManager::splitFocused(const QString &orientation)
{
    Tab *tab = currentTab();
    if (!tab)
        return;
    Node *leaf = findNode(tab->root, tab->focusedId);
    if (!leaf || leaf->split)
        return;

    const QString axis = orientation == QLatin1String("horizontal")
        ? QStringLiteral("horizontal")
        : QStringLiteral("vertical");

    Node *kept = new Node;
    kept->id = leaf->id;
    kept->bridge = leaf->bridge;
    leaf->bridge = nullptr;

    Node *created = makeLeaf();
    leaf->id = m_nextId++;
    leaf->split = true;
    leaf->orientation = axis;
    leaf->ratio = 0.5;
    leaf->first = kept;
    leaf->second = created;
    tab->focusedId = created->id;

    emit sessionsChanged();
    emit currentChanged();
    emit titleChanged();
}

void SessionManager::splitPane(int paneId, const QString &orientation)
{
    focusPane(paneId);
    splitFocused(orientation);
}

void SessionManager::closePane(int paneId)
{
    focusPane(paneId);
    closeFocusedPane();
}

void SessionManager::closeFocusedPane()
{
    Tab *tab = currentTab();
    if (!tab || !tab->root)
        return;
    if (!tab->root->split) {
        closeSession(m_current);
        return;
    }

    Node *leaf = findNode(tab->root, tab->focusedId);
    Node *parent = findParent(tab->root, tab->focusedId);
    if (!leaf || leaf->split || !parent)
        return;

    Node *sibling = parent->first == leaf ? parent->second : parent->first;
    if (parent->first == leaf)
        parent->first = nullptr;
    else
        parent->second = nullptr;

    // Collapse the split into the surviving sibling, keeping the parent's id
    // so QML can keep addressing the same node after the tree shrinks.
    Node *doomed = leaf;
    parent->split = sibling->split;
    parent->orientation = sibling->orientation;
    parent->ratio = sibling->ratio;
    parent->bridge = sibling->bridge;
    parent->first = sibling->first;
    parent->second = sibling->second;
    sibling->bridge = nullptr;
    sibling->first = nullptr;
    sibling->second = nullptr;
    delete sibling;
    destroyNode(doomed, true);

    Node *focus = parent;
    while (focus && focus->split)
        focus = focus->first;
    tab->focusedId = focus ? focus->id : parent->id;

    emit sessionsChanged();
    emit currentChanged();
    emit titleChanged();
}

void SessionManager::setSplitRatio(int splitId, qreal ratio)
{
    for (Tab &tab : m_tabs) {
        Node *node = findNode(tab.root, splitId);
        if (!node || !node->split)
            continue;
        const qreal next = qBound(0.15, ratio, 0.85);
        if (qAbs(node->ratio - next) < 0.001)
            return;
        node->ratio = next;
        emit sessionsChanged();
        return;
    }
}
