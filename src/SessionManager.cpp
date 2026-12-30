#include "SessionManager.h"
#include "VTermBridge.h"

#include <QtGlobal>
#include <QVariantMap>
#include <QDebug>
#include "Log.h"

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
    // When the shell process behind this bridge exits (e.g. user typed `exit`),
    // close the pane holding it. If it is the only pane on the only tab,
    // closeSession respawns a fresh terminal instead of leaving an empty tab.
    connect(bridge, &VTermBridge::processExited, this,
            [this, bridge] { handleBridgeExited(bridge); });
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

void SessionManager::collectLeavesNodes(Node *node, QVector<Node *> *out) const
{
    if (!node)
        return;
    if (!node->split) {
        out->append(node);
        return;
    }
    collectLeavesNodes(node->first, out);
    collectLeavesNodes(node->second, out);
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

void SessionManager::restartFocusedPane()
{
    Tab *tab = currentTab();
    if (!tab || !tab->root)
        return;
    Node *leaf = findNode(tab->root, tab->focusedId);
    if (!leaf || leaf->split || !leaf->bridge)
        return;
    leaf->bridge->restart();
    emit sessionsChanged();
    emit currentChanged();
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
        if (Log::enabled())
            qDebug() << "focusPane" << paneId << "tab" << i << "changed" << changed
                     << "was" << m_tabs[i].focusedId << "current" << m_current;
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
    if (!leaf || leaf->split)
        return;
    collapseLeaf(tab, leaf);
}

SessionManager::Node *SessionManager::findNodeByBridge(Node *node, VTermBridge *bridge) const
{
    if (!node)
        return nullptr;
    if (!node->split && node->bridge == bridge)
        return node;
    if (Node *found = findNodeByBridge(node->first, bridge))
        return found;
    return findNodeByBridge(node->second, bridge);
}

void SessionManager::handleBridgeExited(VTermBridge *bridge)
{
    if (!bridge || m_tabs.isEmpty())
        return;
    for (int i = 0; i < m_tabs.size(); ++i) {
        Node *node = findNodeByBridge(m_tabs[i].root, bridge);
        if (!node)
            continue;
        if (!m_tabs[i].root->split) {
            // Single-leaf tab: closing it removes the tab, unless it is the
            // only tab, in which case closeSession spawns a fresh terminal.
            closeSession(i);
            return;
        }
        collapseLeaf(&m_tabs[i], node);
        return;
    }
}

void SessionManager::collapseLeaf(Tab *tab, Node *leaf)
{
    if (!tab || !tab->root || !leaf || leaf->split)
        return;
    Node *parent = findParent(tab->root, leaf->id);
    if (!parent)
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

void SessionManager::collectLeavesWithRect(Node *node, qreal x0, qreal y0, qreal x1, qreal y1,
                                           QVector<LeafRect> *out) const
{
    if (!node)
        return;
    if (!node->split) {
        out->append(LeafRect{node->id, x0, y0, x1, y1});
        return;
    }
    // "vertical" splits are side-by-side (first = left), "horizontal" splits
    // are stacked (first = top) — matching splitFocused().
    if (node->orientation == QLatin1String("vertical")) {
        const qreal mid = x0 + (x1 - x0) * node->ratio;
        collectLeavesWithRect(node->first, x0, y0, mid, y1, out);
        collectLeavesWithRect(node->second, mid, y0, x1, y1, out);
    } else {
        const qreal mid = y0 + (y1 - y0) * node->ratio;
        collectLeavesWithRect(node->first, x0, y0, x1, mid, out);
        collectLeavesWithRect(node->second, x0, mid, x1, y1, out);
    }
}

bool SessionManager::isDescendant(Node *node, int id) const
{
    if (!node)
        return false;
    if (node->id == id)
        return true;
    return isDescendant(node->first, id) || isDescendant(node->second, id);
}

void SessionManager::cyclePane(const QString &direction)
{
    Tab *tab = currentTab();
    if (!tab || !tab->root || !tab->root->split)
        return;
    QVector<Node *> leaves;
    collectLeavesNodes(tab->root, &leaves);
    if (leaves.size() < 2)
        return;
    int index = -1;
    for (int i = 0; i < leaves.size(); ++i) {
        if (leaves.at(i)->id == tab->focusedId) {
            index = i;
            break;
        }
    }
    if (index < 0)
        return;
    int next = direction == QLatin1String("previous")
        ? (index - 1 + leaves.size()) % leaves.size()
        : (index + 1) % leaves.size();
    focusPane(leaves.at(next)->id);
}

void SessionManager::moveTab(const QString &direction)
{
    if (m_tabs.isEmpty())
        return;
    int next = m_current;
    if (direction == QLatin1String("left"))
        next = (next <= 0) ? m_tabs.size() - 1 : next - 1;
    else if (direction == QLatin1String("right"))
        next = (next >= m_tabs.size() - 1) ? 0 : next + 1;
    else
        return;
    if (next != m_current) {
        m_current = next;
        emit currentChanged();
        emit titleChanged();
    }
}

void SessionManager::moveFocus(const QString &direction, bool wrap)
{
    Tab *tab = currentTab();
    if (Log::enabled())
        qDebug() << "moveFocus" << direction << "wrap" << wrap
                 << "current" << (tab ? tab->focusedId : -1)
                 << "currentIndex" << m_current;
    if (!tab || !tab->root || !tab->root->split)
        return;

    QVector<LeafRect> leaves;
    collectLeavesWithRect(tab->root, 0.0, 0.0, 1.0, 1.0, &leaves);
    const LeafRect *current = nullptr;
    for (const LeafRect &leaf : leaves) {
        if (leaf.id == tab->focusedId) {
            current = &leaf;
            break;
        }
    }
    if (!current)
        return;

    const qreal eps = 1e-9;
    const LeafRect *best = nullptr;
    qreal bestGap = 0.0;
    qreal bestOverlap = 0.0;

    for (const LeafRect &leaf : leaves) {
        if (leaf.id == tab->focusedId)
            continue;
        qreal gap = 0.0;
        qreal overlap = 0.0;
        if (direction == QLatin1String("left")) {
            if (leaf.x1 > current->x0 + eps)
                continue;
            gap = current->x0 - leaf.x1;
            overlap = qMin(current->y1, leaf.y1) - qMax(current->y0, leaf.y0);
        } else if (direction == QLatin1String("right")) {
            if (leaf.x0 < current->x1 - eps)
                continue;
            gap = leaf.x0 - current->x1;
            overlap = qMin(current->y1, leaf.y1) - qMax(current->y0, leaf.y0);
        } else if (direction == QLatin1String("up")) {
            if (leaf.y1 > current->y0 + eps)
                continue;
            gap = current->y0 - leaf.y1;
            overlap = qMin(current->x1, leaf.x1) - qMax(current->x0, leaf.x0);
        } else if (direction == QLatin1String("down")) {
            if (leaf.y0 < current->y1 - eps)
                continue;
            gap = leaf.y0 - current->y1;
            overlap = qMin(current->x1, leaf.x1) - qMax(current->x0, leaf.x0);
        } else {
            return;
        }
        if (overlap <= 0.0)
            continue;
        // Prefer the nearest edge, then the largest overlapping interval.
        if (!best || gap < bestGap - eps || (qAbs(gap - bestGap) <= eps && overlap > bestOverlap)) {
            best = &leaf;
            bestGap = gap;
            bestOverlap = overlap;
        }
    }
    if (best)
        focusPane(best->id);
    else if (wrap) {
        // Wrap to the extreme leaf in the requested direction: rightmost for
        // left, leftmost for right, bottommost for up, topmost for down.
        const LeafRect *extreme = nullptr;
        for (const LeafRect &leaf : leaves) {
            if (leaf.id == tab->focusedId)
                continue;
            if (direction == QLatin1String("left") && (!extreme || leaf.x1 > extreme->x1))
                extreme = &leaf;
            else if (direction == QLatin1String("right") && (!extreme || leaf.x0 < extreme->x0))
                extreme = &leaf;
            else if (direction == QLatin1String("up") && (!extreme || leaf.y1 > extreme->y1))
                extreme = &leaf;
            else if (direction == QLatin1String("down") && (!extreme || leaf.y0 < extreme->y0))
                extreme = &leaf;
        }
        if (extreme)
            focusPane(extreme->id);
    }
}

int SessionManager::equalizeSplitGroup(Node *node, const QString &orientation, bool *changed)
{
    if (!node || !node->split || node->orientation != orientation)
        return 1;
    const int w1 = equalizeSplitGroup(node->first, orientation, changed);
    const int w2 = equalizeSplitGroup(node->second, orientation, changed);
    const qreal next = qreal(w1) / qreal(w1 + w2);
    if (qAbs(node->ratio - next) > 0.001) {
        node->ratio = next;
        *changed = true;
    }
    return w1 + w2;
}

void SessionManager::toggleSplitRatio(int splitId)
{
    for (Tab &tab : m_tabs) {
        Node *node = findNode(tab.root, splitId);
        if (!node || !node->split)
            continue;
        const QString orientation = node->orientation;
        Node *groupRoot = node;
        while (Node *parent = findParent(tab.root, groupRoot->id)) {
            if (!parent->split || parent->orientation != orientation)
                break;
            groupRoot = parent;
        }
        bool changed = false;
        equalizeSplitGroup(groupRoot, orientation, &changed);
        if (changed)
            emit sessionsChanged();
        return;
    }
}

void SessionManager::nudgeFocusedSplit(const QString &direction)
{
    Tab *tab = currentTab();
    if (!tab || !tab->root)
        return;
    Node *leaf = findNode(tab->root, tab->focusedId);
    if (!leaf || leaf->split)
        return;
    Node *parent = findParent(tab->root, leaf->id);
    if (!parent || !parent->split)
        return;
    qreal delta = 0.0;
    if (parent->orientation == QLatin1String("vertical")) {
        if (direction == QLatin1String("left"))
            delta = -0.05;
        else if (direction == QLatin1String("right"))
            delta = 0.05;
    } else {
        if (direction == QLatin1String("up"))
            delta = -0.05;
        else if (direction == QLatin1String("down"))
            delta = 0.05;
    }
    if (delta != 0.0)
        setSplitRatio(parent->id, parent->ratio + delta);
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
