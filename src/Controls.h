#pragma once

#include <QElapsedTimer>
#include <QPointer>
#include <QObject>

class QQuickWindow;

// Shared controller for the drawer window and the widget window.
// QML buttons call into it; it drives window visibility from C++.
class Controls : public QObject {
    Q_OBJECT
    Q_PROPERTY(bool drawerOpen READ drawerOpen NOTIFY stateChanged)
    Q_PROPERTY(bool settingsOpen READ settingsOpen NOTIFY stateChanged)
    Q_PROPERTY(bool overlayMode READ overlayMode NOTIFY stateChanged)
    Q_PROPERTY(int screenWidth READ screenWidth NOTIFY screenChanged)
    Q_PROPERTY(int screenHeight READ screenHeight NOTIFY screenChanged)
public:
    explicit Controls(QObject *parent = nullptr);

    bool drawerOpen() const { return m_drawerOpen; }
    bool settingsOpen() const { return m_settingsOpen; }
    bool overlayMode() const { return m_overlayMode; }
    int screenWidth() const { return m_screenWidth; }
    int screenHeight() const { return m_screenHeight; }

    void setRoot(QQuickWindow *window);
    void setWidget(QQuickWindow *window);
    void setOverlayMode(bool overlay);

    Q_INVOKABLE void prepareShow();
    Q_INVOKABLE void finishHide();
    Q_INVOKABLE void setInputRect(int x, int y, int w, int h);

public slots:
    void toggleDrawer();
    void openSettings();
    void closeSettings();
    void hideDrawer();
    void quit();
    void syncDrawer(bool open);

signals:
    void stateChanged();
    void screenChanged();

private:
    QPointer<QQuickWindow> m_root;
    QPointer<QQuickWindow> m_widget;
    bool m_drawerOpen = false;
    bool m_settingsOpen = false;
    bool m_overlayMode = false;
    int m_screenWidth = 0;
    int m_screenHeight = 0;
    QElapsedTimer m_toggleGuard;
};
