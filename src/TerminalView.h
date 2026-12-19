#pragma once

#include <QFont>
#include <QQuickPaintedItem>

#include "VTermBridge.h"

// Paints the vterm cell grid with a painter; cells come from VTermBridge.
class TerminalView : public QQuickPaintedItem {
    Q_OBJECT
    Q_PROPERTY(VTermBridge *bridge READ bridge WRITE setBridge)
    Q_PROPERTY(QFont font READ font WRITE setFont)
public:
    explicit TerminalView(QQuickItem *parent = nullptr);

    void paint(QPainter *painter) override;

    VTermBridge *bridge() const { return m_bridge; }
    void setBridge(VTermBridge *bridge);

    QFont font() const { return m_font; }
    void setFont(const QFont &font);

private:
    VTermBridge *m_bridge = nullptr;
    QFont m_font{QStringLiteral("Monospace")};
};