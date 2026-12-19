#include "TerminalView.h"
#include "VTermBridge.h"

#include <QPainter>

TerminalView::TerminalView(QQuickItem *parent)
    : QQuickPaintedItem(parent)
{
}

void TerminalView::setBridge(VTermBridge *bridge)
{
    if (m_bridge == bridge)
        return;
    m_bridge = bridge;
    if (m_bridge) {
        connect(m_bridge, &VTermBridge::geometryChanged, this, [this] { update(); });
        connect(m_bridge, &VTermBridge::cursorChanged, this, [this] { update(); });
    }
    update();
}

void TerminalView::setFont(const QFont &font)
{
    m_font = font;
    update();
}

void TerminalView::paint(QPainter *painter)
{
    if (!m_bridge)
        return;

    const QFontMetricsF fm(m_font);
    const qreal cellW = fm.horizontalAdvance(QLatin1Char('0'));
    const qreal cellH = fm.height();
    if (cellW <= 0 || cellH <= 0)
        return;

    const int rows = int(height() / cellH);
    const int cols = int(width() / cellW);
    if (rows <= 0 || cols <= 0)
        return;

    // Keep the vterm geometry in sync with the drawable area.
    if (rows != m_bridge->rows() || cols != m_bridge->cols())
        vterm_set_size(m_bridge->vterm(), rows, cols);

    const QRectF cellRect(0, 0, cellW, cellH);
    for (int r = 0; r < rows; ++r) {
        for (int c = 0; c < cols; ++c) {
            const Cell cell = m_bridge->cell(r, c);
            const QRectF rect(c * cellW, r * cellH, cellW, cellH);
            painter->fillRect(rect, cell.bg);
            if (!cell.text.isEmpty())
                painter->drawText(rect, cell.text);
        }
    }

    if (m_bridge->cursorVisible()) {
        const QRectF cursorRect(m_bridge->cursorCol() * cellW,
                                m_bridge->cursorRow() * cellH, cellW, cellH);
        painter->setPen(QColor(255, 255, 255, 160));
        painter->drawRect(cursorRect);
    }
}