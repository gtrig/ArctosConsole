// Minimal declaration of the LayerShellQt::Window interface (libLayerShellQtInterface),
// matching the symbols exported by the Ubuntu package qml6-module-org-kde-layershell.
// Only the setters used by ArctosConsole are declared; no Q_OBJECT needed since
// we never construct or destroy the object (Window::get() returns an instance the
// library owns, and we only call its setters on it).
#pragma once

#include <QFlags>
#include <QMargins>
#include <QString>
#include <QWindow>

namespace LayerShellQt {

class Window {
public:
    enum Anchor {
        AnchorNone = 0,
        AnchorTop = 1,
        AnchorBottom = 2,
        AnchorLeft = 4,
        AnchorRight = 8,
    };
    Q_DECLARE_FLAGS(Anchors, Anchor)

    enum Layer {
        LayerBackground = 0,
        LayerBottom = 1,
        LayerTop = 2,
        LayerOverlay = 3,
    };

    enum KeyboardInteractivity {
        KeyboardInteractivityNone = 0,
        KeyboardInteractivityExclusive = 1,
        KeyboardInteractivityOnDemand = 2,
    };

    void setAnchors(Anchors anchors);
    void setLayer(Layer layer);
    void setKeyboardInteractivity(KeyboardInteractivity interactivity);
    void setScope(const QString &scope);

    static Window *get(QWindow *window);
};

} // namespace LayerShellQt