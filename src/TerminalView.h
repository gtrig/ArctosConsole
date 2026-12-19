#pragma once

#include <QQuickPaintedItem>

class VTermBridge;

// Paints the vterm cell grid with a painter; cells come from VTermBridge.
class TerminalView : public QQuickPaintedItem {
    Q_OBJECT
    Q_PROPERTY(VTermBridge *bridge READ bridge WRITE setBridge)
public:
    explicit TerminalView(QQuickItem *parent = nullptr);

    void paint(QPainter *painter) override;

    VTermBridge *bridge() const { return m_bridge; }
    void setBridge(VTermBridge *bridge);

private:
    VTermBridge *m_bridge = nullptr;
};