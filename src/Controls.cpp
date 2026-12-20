#include "Controls.h"

#include "LayerShellQt.h"

#include <QCursor>
#include <QGuiApplication>
#include <QPoint>
#include <QQuickWindow>
#include <QRegion>
#include <QScreen>

Controls::Controls(QObject *parent)
    : QObject(parent)
{
}

void Controls::setRoot(QQuickWindow *window)
{
    m_root = window;
}

void Controls::setWidget(QQuickWindow *window)
{
    m_widget = window;
}

void Controls::setOverlayMode(bool overlay)
{
    if (m_overlayMode == overlay)
        return;
    m_overlayMode = overlay;
    emit stateChanged();
}

void Controls::prepareShow()
{
    QScreen *screen = QGuiApplication::screenAt(QCursor::pos());
    if (!screen)
        screen = QGuiApplication::primaryScreen();
    if (!screen)
        return;

    if (m_screenWidth != screen->geometry().width() || m_screenHeight != screen->geometry().height()) {
        m_screenWidth = screen->geometry().width();
        m_screenHeight = screen->geometry().height();
        emit screenChanged();
    }

    if (!m_root)
        return;

    m_root->setScreen(screen);
    if (m_overlayMode) {
        // Fullscreen would pin to y=0, but xdg-shell forces a black backdrop
        // behind a non-opaque fullscreen surface. A maximized transparent
        // window stays on the active output and leaves the desktop visible.
        m_root->setFlag(Qt::FramelessWindowHint, true);
        m_root->setFlag(Qt::WindowStaysOnTopHint, true);
        if (m_root->visibility() == QWindow::FullScreen)
            m_root->setVisibility(QWindow::Windowed);
        m_root->setGeometry(screen->geometry());
        m_root->setVisibility(QWindow::Maximized);
    } else {
        auto *ls = LayerShellQt::Window::get(m_root);
        ls->setScreen(screen);
        ls->setWantsToBeOnActiveScreen(true);
        m_root->setPosition(QPoint(screen->geometry().center().x() - m_root->width() / 2,
                                   screen->geometry().top()));
    }
}

void Controls::finishHide()
{
    if (m_root)
        m_root->setVisible(false);
}

void Controls::setInputRect(int x, int y, int w, int h)
{
    if (!m_root)
        return;
    if (!m_overlayMode) {
        m_root->setMask(QRegion());
        return;
    }
    const int top = qMax(0, y);
    const int height = qMax(1, h + qMin(0, y));
    m_root->setMask(QRegion(x, top, qMax(1, w), height));
}

void Controls::toggleDrawer()
{
    // The system shortcut and the focused terminal can both see the same
    // combination. Ignore the second delivery so open is not undone at once.
    if (m_toggleGuard.isValid() && m_toggleGuard.elapsed() < 250)
        return;
    m_toggleGuard.start();

    m_drawerOpen = !m_drawerOpen;
    if (m_drawerOpen)
        prepareShow();
    emit stateChanged();
}

void Controls::openSettings()
{
    m_settingsOpen = true;
    if (!m_drawerOpen) {
        m_drawerOpen = true;
        prepareShow();
    }
    emit stateChanged();
}

void Controls::closeSettings()
{
    m_settingsOpen = false;
    emit stateChanged();
}

void Controls::hideDrawer()
{
    if (!m_drawerOpen)
        return;
    m_drawerOpen = false;
    m_settingsOpen = false;
    emit stateChanged();
}

void Controls::quit()
{
    qApp->quit();
}

void Controls::syncDrawer(bool open)
{
    m_drawerOpen = open;
}
