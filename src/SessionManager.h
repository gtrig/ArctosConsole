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
    Q_INVOKABLE VTermBridge *bridgeAt(int index) const;
    Q_INVOKABLE void focusPane(int paneId);
    Q_INVOKABLE void splitFocused(const QString &orientation);
    Q_INVOKABLE void splitPane(int paneId, const QString &orientation);
    Q_INVOKABLE void closeFocusedPane();
    Q_INVOKABLE void closePane(int paneId);
    Q_INVOKABLE void setSplitRatio(int splitId, qreal ratio);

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
    QVariantMap nodeMap(Node *node) const;
    QString displayTitle(int index) const;
    QString leafTitle(Node *node) const;
    void destroyNode(Node *node, bool deleteBridge);
    void watchBridge(VTermBridge *bridge);
    Tab *currentTab();
    const Tab *currentTab() const;

    QVector<Tab> m_tabs;
    int m_current = 0;
    int m_nextId = 1;
};
