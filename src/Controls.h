#pragma once

#include <QPointer>
#include <QObject>

class QQuickWindow;

// Shared controller for the drawer window and the widget window.
// QML buttons call into it; it drives window visibility from C++.
class Controls : public QObject {
    Q_OBJECT
    Q_PROPERTY(bool drawerOpen READ drawerOpen NOTIFY stateChanged)
    Q_PROPERTY(bool settingsOpen READ settingsOpen NOTIFY stateChanged)
public:
    explicit Controls(QObject *parent = nullptr);

    bool drawerOpen() const { return m_drawerOpen; }
    bool settingsOpen() const { return m_settingsOpen; }

    void setRoot(QQuickWindow *window);
    void setWidget(QQuickWindow *window);

public slots:
    void toggleDrawer();
    void openSettings();
    void closeSettings();
    void quit();
    void syncDrawer(bool open);

signals:
    void stateChanged();

private:
    QPointer<QQuickWindow> m_root;
    QPointer<QQuickWindow> m_widget;
    bool m_drawerOpen = false;
    bool m_settingsOpen = false;
};