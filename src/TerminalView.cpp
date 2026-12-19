#include "TerminalView.h"

#include <QPainter>
#include <QWheelEvent>

TerminalView::TerminalView(QQuickItem *parent)
    : QQuickPaintedItem(parent)
{
    setAcceptedMouseButtons(Qt::LeftButton);
}

void TerminalView::setBridge(VTermBridge *bridge)
{
    if (m_bridge == bridge)
        return;
    m_bridge = bridge;
    if (m_bridge) {
        connect(m_bridge, &VTermBridge::geometryChanged, this, [this] { update(); });
        connect(m_bridge, &VTermBridge::cursorChanged, this, [this] { update(); });
        connect(m_bridge, &VTermBridge::scrollChanged, this, [this] { update(); });
    }
    update();
}

void TerminalView::setFont(const QFont &font)
{
    m_font = font;
    update();
}

void TerminalView::setBackground(const QColor &color)
{
    m_background = color;
    update();
}

int TerminalView::scrollOffset() const
{
    return m_bridge ? m_bridge->scrollOffset() : 0;
}

void TerminalView::setScrollOffset(int offset)
{
    if (m_bridge)
        m_bridge->setScrollOffset(offset);
    update();
}

void TerminalView::wheelEvent(QWheelEvent *event)
{
    if (!m_bridge)
        return;
    int lines = event->angleDelta().y() / 120;
    if (lines == 0 && event->angleDelta().y() != 0)
        lines = event->angleDelta().y() > 0 ? 1 : -1;
    if (lines == 0)
        return;
    m_bridge->setScrollOffset(m_bridge->scrollOffset() - lines);
    event->accept();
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

    const bool opaqueBg = m_background.alpha() == 255;

    // Keep the vterm geometry in sync with the drawable area.
    if (rows != m_bridge->rows() || cols != m_bridge->cols())
        m_bridge->resize(rows, cols);

    const int total = m_bridge->totalLines();
    int firstLine = total - rows - m_bridge->scrollOffset();
    firstLine = qBound(0, firstLine, qMax(0, total - 1));

    for (int r = 0; r < rows; ++r) {
        const int line = firstLine + r;
        const QRectF rect(0, r * cellH, width(), cellH);
        if (line >= total) {
            if (opaqueBg)
                painter->fillRect(rect, m_background);
            continue;
        }
        for (int c = 0; c < cols; ++c) {
            const Cell cc = m_bridge->cell(line, c);
            const QRectF cellRect(c * cellW, r * cellH, cellW, cellH);
            if (opaqueBg)
                painter->fillRect(cellRect, cc.bg);
            if (!cc.text.isEmpty()) {
                painter->setPen(cc.fg);
                painter->drawText(cellRect, Qt::AlignCenter, cc.text);
            }
        }
    }

    if (m_bridge->cursorVisible()) {
        const int line = m_bridge->cursorLine();
        if (line >= firstLine && line - firstLine < rows) {
            const QRectF cursorRect(m_bridge->cursorCol() * cellW,
                                    (line - firstLine) * cellH, cellW, cellH);
            painter->setPen(QColor(255, 255, 255, 160));
            painter->drawRect(cursorRect);
        }
    }
}