#pragma once

#include <QObject>
#include <QString>
#include <QVariantList>
#include <QVariantMap>
#include <QVector>

class VTermBridge;

// Owns tabbed terminal workspaces. Each tab is a split tree of live shells.
// QML binds to tabs() for the pane layout and tab bar.
class SessionManager : public QObject {
    Q_OBJECT
    Q_PROPERTY(QVariantList tabs READ tabs NOTIFY sessionsChanged)
    Q_PROPERTY(int tabCount READ tabCount NOTIFY sessionsChanged)
    Q_PROPERTY(QVariantList sessions READ sessions NOTIFY sessionsChanged)
    Q_PROPERTY(QString currentTitle READ currentTitle NOTIFY titleChanged)
    Q_PROPERTY(int currentIndex READ currentIndex WRITE setCurrentIndex NOTIFY currentChanged)
    Q_PROPERTY(int focusedPaneId READ focusedPaneId NOTIFY currentChanged)
public:
    explicit SessionManager(QObject *parent = nullptr);
    ~SessionManager() override;

    QVariantList tabs() const;
    int tabCount() const { return m_tabs.size(); }
    QVariantList sessions() const;
    QString currentTitle() const;
    int currentIndex() const { return m_current; }
    int focusedPaneId() const;
    void setCurrentIndex(int index);

    Q_INVOKABLE void addSession();
    Q_INVOKABLE void closeSession(int index);
    Q_INVOKABLE void renameSession(int index, const QString &title);
    Q_INVOKABLE void restartAll();
    // Restart only the focused leaf of the current tab (resets its screen
    // and history and starts a fresh shell).
    Q_INVOKABLE void restartFocusedPane();
    Q_INVOKABLE VTermBridge *bridgeAt(int index) const;
    Q_INVOKABLE void focusPane(int paneId);
    Q_INVOKABLE void splitFocused(const QString &orientation);
    Q_INVOKABLE void splitPane(int paneId, const QString &orientation);
    Q_INVOKABLE void closeFocusedPane();
    Q_INVOKABLE void closePane(int paneId);
    Q_INVOKABLE void setSplitRatio(int splitId, qreal ratio);
    // Move focus to the leaf in the given direction ("left", "right", "up",
    // "down") within the current tab's split tree, geometrically. No-op if
    // there is no adjacent leaf in that direction, unless wrap is enabled,
    // in which case focus wraps to the extreme leaf in that direction.
    Q_INVOKABLE void moveFocus(const QString &direction, bool wrap = false);
    // Move to the previous ("left") or next ("right") tab, wrapping around.
    Q_INVOKABLE void moveTab(const QString &direction);
    // Cycle through the leaves of the current tab in left-to-right,
    // top-to-bottom order: "next" moves to the next leaf, "previous" to
    // the previous one, wrapping around. No-op on a single-leaf tab.
    Q_INVOKABLE void cyclePane(const QString &direction);
    // Double-click divider behaviour: equalize all cells in the contiguous
    // row (vertical splits) or column (horizontal splits) containing splitId.
    Q_INVOKABLE void toggleSplitRatio(int splitId);
    // Nudge the parent split of the focused leaf by ±0.05 in the given
    // direction ("left", "right", "up", "down"): left/up shrink the first
    // child, right/down grow it. Clamped to 0.15..0.85 by setSplitRatio.
    Q_INVOKABLE void nudgeFocusedSplit(const QString &direction);

signals:
    void sessionsChanged();
    void titleChanged();
    void currentChanged();

private:
    struct Node {
        int id = 0;
        bool split = false;
        QString orientation;
        qreal ratio = 0.5;
        Node *first = nullptr;
        Node *second = nullptr;
        VTermBridge *bridge = nullptr;
    };

    struct Tab {
        QString customTitle;
        Node *root = nullptr;
        int focusedId = 0;
    };

    Node *makeLeaf();
    Node *findNode(Node *node, int id) const;
    Node *findParent(Node *node, int id) const;
    void collectLeaves(Node *node, QVector<VTermBridge *> *out) const;
    void collectLeavesNodes(Node *node, QVector<Node *> *out) const;
    QVariantMap nodeMap(Node *node) const;
    QString displayTitle(int index) const;
    QString leafTitle(Node *node) const;
    void destroyNode(Node *node, bool deleteBridge);
    void watchBridge(VTermBridge *bridge);
    void handleBridgeExited(VTermBridge *bridge);
    Node *findNodeByBridge(Node *node, VTermBridge *bridge) const;
    void collapseLeaf(Tab *tab, Node *leaf);
    struct LeafRect {
        int id = 0;
        qreal x0 = 0;
        qreal y0 = 0;
        qreal x1 = 1;
        qreal y1 = 1;
    };
    void collectLeavesWithRect(Node *node, qreal x0, qreal y0, qreal x1, qreal y1,
                               QVector<LeafRect> *out) const;
    bool isDescendant(Node *node, int id) const;
    int equalizeSplitGroup(Node *node, const QString &orientation, bool *changed);
    Tab *currentTab();
    const Tab *currentTab() const;

    QVector<Tab> m_tabs;
    int m_current = 0;
    int m_nextId = 1;
};
