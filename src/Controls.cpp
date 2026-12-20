#include "Controls.h"

#include <QGuiApplication>
#include <QQuickWindow>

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

void Controls::toggleDrawer()
{
    m_drawerOpen = !m_drawerOpen;
    if (m_root) {
        m_root->setVisible(m_drawerOpen);
        if (m_drawerOpen) {
            // On Wayland a mapped-but-unraised surface can sit behind other
            // surfaces; raise and activate so the drawer actually composites.
            m_root->raise();
            m_root->requestActivate();
        }
    }
    emit stateChanged();
}

void Controls::openSettings()
{
    m_settingsOpen = true;
    m_drawerOpen = true;
    if (m_root)
        m_root->setVisible(true);
    emit stateChanged();
}

void Controls::closeSettings()
{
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