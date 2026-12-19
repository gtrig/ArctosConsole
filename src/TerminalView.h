#pragma once

#include <QFont>
#include <QQuickPaintedItem>

#include "VTermBridge.h"

class VTermBridge;
class QWheelEvent;

// Paints the vterm cell grid with a painter; cells come from VTermBridge.
// Scrollback lines above the current screen are drawn when scrolled up.
class TerminalView : public QQuickPaintedItem {
    Q_OBJECT
    Q_PROPERTY(VTermBridge *bridge READ bridge WRITE setBridge)
    Q_PROPERTY(QFont font READ font WRITE setFont)
    Q_PROPERTY(QColor background READ background WRITE setBackground)
    Q_PROPERTY(int scrollOffset READ scrollOffset WRITE setScrollOffset NOTIFY scrollOffsetChanged)
public:
    explicit TerminalView(QQuickItem *parent = nullptr);

    void paint(QPainter *painter) override;
    void wheelEvent(QWheelEvent *event) override;

    VTermBridge *bridge() const { return m_bridge; }
    void setBridge(VTermBridge *bridge);

    QFont font() const { return m_font; }
    void setFont(const QFont &font);

    QColor background() const { return m_background; }
    void setBackground(const QColor &color);

    int scrollOffset() const;
    void setScrollOffset(int offset);

signals:
    void scrollOffsetChanged();

private:
    VTermBridge *m_bridge = nullptr;
    QFont m_font{QStringLiteral("Monospace")};
    QColor m_background{26, 27, 38};
};