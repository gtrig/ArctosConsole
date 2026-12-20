#include "TerminalView.h"

#include <QClipboard>
#include <QDebug>
#include <QFontMetricsF>
#include <QGuiApplication>
#include <QMetaObject>
#include <QMouseEvent>
#include <QMutexLocker>
#include <QPainter>
#include <QStringList>
#include <QWheelEvent>

#include <utility>

TerminalView::TerminalView(QQuickItem *parent)
    : QQuickPaintedItem(parent)
{
    setAcceptedMouseButtons(Qt::LeftButton | Qt::MiddleButton | Qt::RightButton);
    setAcceptHoverEvents(false);
    setOpaquePainting(false);
    setFillColor(Qt::transparent);
    setAntialiasing(false);
}

void TerminalView::setBridge(VTermBridge *bridge)
{
    if (m_bridge == bridge)
        return;
    if (m_bridge)
        disconnect(m_bridge, nullptr, this, nullptr);
    m_bridge = bridge;
    if (m_bridge) {
        connect(m_bridge, &VTermBridge::screenChanged, this, [this] { rebuildSnapshot(); });
        connect(m_bridge, &VTermBridge::geometryChanged, this, [this] {
            syncSize();
            rebuildSnapshot();
        });
        connect(m_bridge, &VTermBridge::cursorChanged, this, [this] { rebuildSnapshot(); });
        connect(m_bridge, &VTermBridge::scrollChanged, this, [this] { rebuildSnapshot(); });
    }
    clearSelection();
    syncSize();
    rebuildSnapshot();
}

void TerminalView::setFont(const QFont &font)
{
    QFont resolved = font;
    QStringList families = resolved.families();
    if (families.isEmpty() && !resolved.family().isEmpty())
        families.append(resolved.family());
    const QStringList fallbacks = {
        QStringLiteral("MesloLGS NF"),
        QStringLiteral("PowerlineSymbols"),
        QStringLiteral("Noto Sans Symbols"),
        QStringLiteral("Noto Sans Symbols2"),
        QStringLiteral("Noto Sans Mono"),
        QStringLiteral("DejaVu Sans Mono"),
        QStringLiteral("Ubuntu Mono"),
    };
    for (const QString &fallback : fallbacks) {
        if (!families.contains(fallback))
            families.append(fallback);
    }
    resolved.setFamilies(families);
    resolved.setStyleHint(QFont::Monospace);
    resolved.setFixedPitch(true);
    m_font = resolved;
    syncSize();
    rebuildSnapshot();
}

void TerminalView::setBackground(const QColor &color)
{
    m_background = color;
    setOpaquePainting(false);
    rebuildSnapshot();
}

int TerminalView::scrollOffset() const
{
    return m_bridge ? m_bridge->scrollOffset() : 0;
}

void TerminalView::setScrollOffset(int offset)
{
    if (m_bridge)
        m_bridge->setScrollOffset(offset);
    scheduleSnapshot();
}

TerminalView::Metrics TerminalView::metrics() const
{
    Metrics m;
    const QFontMetricsF fm(m_font);
    m.cellW = fm.horizontalAdvance(QLatin1Char('0'));
    m.cellH = fm.height();
    if (m.cellW <= 0 || m.cellH <= 0 || !m_bridge)
        return m;
    m.rows = int(height() / m.cellH);
    // Leave a few pixels so the last powerline glyph is not clipped.
    m.cols = int(qMax(qreal(0), width() - 8) / m.cellW);
    const int total = m_bridge->totalLines();
    m.firstLine = total - m.rows - m_bridge->scrollOffset();
    m.firstLine = qBound(0, m.firstLine, qMax(0, total - 1));
    return m;
}

bool TerminalView::cellAt(const QPointF &pos, int *line, int *col) const
{
    const Metrics m = metrics();
    if (m.cellW <= 0 || m.cellH <= 0 || m.rows <= 0 || m.cols <= 0)
        return false;
    *col = qBound(0, int(pos.x() / m.cellW), m.cols - 1);
    const int row = qBound(0, int(pos.y() / m.cellH), m.rows - 1);
    *line = m.firstLine + row;
    return true;
}

void TerminalView::normalizeSelection(int *startLine, int *startCol, int *endLine, int *endCol) const
{
    if (*startLine > *endLine || (*startLine == *endLine && *startCol > *endCol)) {
        qSwap(*startLine, *endLine);
        qSwap(*startCol, *endCol);
    }
}

bool TerminalView::cellSelected(int line, int col) const
{
    if (!m_hasSelection)
        return false;
    int startLine = m_selStartLine;
    int startCol = m_selStartCol;
    int endLine = m_selEndLine;
    int endCol = m_selEndCol;
    normalizeSelection(&startLine, &startCol, &endLine, &endCol);
    if (line < startLine || line > endLine)
        return false;
    if (line == startLine && col < startCol)
        return false;
    if (line == endLine && col > endCol)
        return false;
    return true;
}

void TerminalView::setSelection(int startLine, int startCol, int endLine, int endCol)
{
    const bool had = m_hasSelection;
    m_selStartLine = startLine;
    m_selStartCol = startCol;
    m_selEndLine = endLine;
    m_selEndCol = endCol;
    m_hasSelection = !(startLine == endLine && startCol == endCol);
    if (had != m_hasSelection)
        emit selectionChanged();
    update();
}

void TerminalView::clearSelection()
{
    if (!m_hasSelection && !m_selecting)
        return;
    m_hasSelection = false;
    m_selecting = false;
    emit selectionChanged();
    update();
}

QString TerminalView::selectedText() const
{
    if (!m_bridge || !m_hasSelection)
        return QString();
    int startLine = m_selStartLine;
    int startCol = m_selStartCol;
    int endLine = m_selEndLine;
    int endCol = m_selEndCol;
    normalizeSelection(&startLine, &startCol, &endLine, &endCol);

    QString text;
    const int cols = qMax(1, m_bridge->cols());
    for (int line = startLine; line <= endLine; ++line) {
        const int from = (line == startLine) ? startCol : 0;
        const int to = (line == endLine) ? endCol : cols - 1;
        QString row;
        for (int col = from; col <= to; ++col) {
            const Cell cell = m_bridge->cell(line, col);
            if (cell.width == 0)
                continue;
            row += cell.text.isEmpty() ? QStringLiteral(" ") : cell.text;
        }
        while (row.endsWith(QLatin1Char(' ')))
            row.chop(1);
        text += row;
        if (line != endLine)
            text += QLatin1Char('\n');
    }
    return text;
}

void TerminalView::copySelection()
{
    const QString text = selectedText();
    if (text.isEmpty())
        return;
    if (QClipboard *clipboard = QGuiApplication::clipboard())
        clipboard->setText(text);
}

void TerminalView::pasteClipboard()
{
    if (!m_bridge)
        return;
    QClipboard *clipboard = QGuiApplication::clipboard();
    if (!clipboard)
        return;
    m_bridge->pasteText(clipboard->text());
    clearSelection();
}

void TerminalView::mousePressEvent(QMouseEvent *event)
{
    forceActiveFocus();
    if (event->button() == Qt::RightButton) {
        emit contextMenuRequested(event->position().x(), event->position().y());
        event->accept();
        return;
    }
    if (event->button() == Qt::MiddleButton) {
        pasteClipboard();
        event->accept();
        return;
    }
    if (event->button() != Qt::LeftButton || !m_bridge) {
        event->ignore();
        return;
    }
    int line = 0;
    int col = 0;
    if (!cellAt(event->position(), &line, &col)) {
        event->ignore();
        return;
    }
    m_selecting = true;
    setSelection(line, col, line, col);
    event->accept();
}

void TerminalView::mouseMoveEvent(QMouseEvent *event)
{
    if (!m_selecting) {
        event->ignore();
        return;
    }
    int line = 0;
    int col = 0;
    if (!cellAt(event->position(), &line, &col))
        return;
    setSelection(m_selStartLine, m_selStartCol, line, col);
    event->accept();
}

void TerminalView::mouseReleaseEvent(QMouseEvent *event)
{
    if (event->button() == Qt::LeftButton && m_selecting) {
        m_selecting = false;
        if (m_hasSelection)
            copySelection();
        event->accept();
        return;
    }
    event->ignore();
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
}

void TerminalView::geometryChange(const QRectF &newGeometry, const QRectF &oldGeometry)
{
    QQuickPaintedItem::geometryChange(newGeometry, oldGeometry);
    if (newGeometry.size() != oldGeometry.size()) {
        syncSize();
        scheduleSnapshot();
    }
}

void TerminalView::syncSize()
{
    if (!m_bridge)
        return;
    const Metrics m = metrics();
    if (m.rows <= 0 || m.cols <= 0) {
        qDebug("[resize] collapsed: item=%dx%d rows=%d cols=%d cell=%.2fx%.2f",
               int(width()), int(height()), m.rows, m.cols, m.cellW, m.cellH);
        return;
    }
    m_bridge->resize(m.rows, m.cols);
}

void TerminalView::scheduleSnapshot()
{
    if (m_snapshotQueued)
        return;
    m_snapshotQueued = true;
    QMetaObject::invokeMethod(this, [this] {
        m_snapshotQueued = false;
        rebuildSnapshot();
    }, Qt::QueuedConnection);
}

void TerminalView::rebuildSnapshot()
{
    Snapshot next;
    if (m_bridge) {
        m_bridge->refreshDefaultColors();
        const Metrics m = metrics();
        next.rows = m.rows;
        next.cols = m.cols;
        next.firstLine = m.firstLine;
        next.cellW = m.cellW;
        next.cellH = m.cellH;
        next.cursorLine = m_bridge->cursorLine();
        next.cursorCol = m_bridge->cursorCol();
        next.scrollOffset = m_bridge->scrollOffset();
        next.cursorVisible = m_bridge->cursorVisible();
        if (m.rows > 0 && m.cols > 0) {
            next.cells.resize(m.rows * m.cols);
            const int total = m_bridge->totalLines();
            for (int r = 0; r < m.rows; ++r) {
                const int line = m.firstLine + r;
                for (int c = 0; c < m.cols; ++c) {
                    next.cells[r * m.cols + c] = (line < total) ? m_bridge->cell(line, c) : Cell();
                }
            }
        }
    }

    {
        QMutexLocker lock(&m_snapshotMutex);
        m_snapshot = std::move(next);
    }
    update();
}

void TerminalView::paint(QPainter *painter)
{
    Snapshot snap;
    {
        QMutexLocker lock(&m_snapshotMutex);
        snap = m_snapshot;
    }
    if (snap.cellW <= 0 || snap.cellH <= 0 || snap.rows <= 0 || snap.cols <= 0)
        return;

    painter->setFont(m_font);
    painter->setRenderHint(QPainter::TextAntialiasing, true);

    for (int r = 0; r < snap.rows; ++r) {
        const int line = snap.firstLine + r;
        for (int c = 0; c < snap.cols; ++c) {
            const Cell &cc = snap.cells.at(r * snap.cols + c);
            if (cc.width == 0)
                continue;
            const int span = qMax(1, cc.width);
            const QRectF cellRect(c * snap.cellW, r * snap.cellH, snap.cellW * span, snap.cellH);
            QColor bg = cc.bg;
            QColor fg = cc.fg;
            const bool selected = cellSelected(line, c);
            if (selected) {
                bg = QColor(122, 162, 247, 90);
                fg = QColor(192, 202, 245);
            }
            const bool defaultBg = bg.red() == m_background.red()
                && bg.green() == m_background.green()
                && bg.blue() == m_background.blue();
            if (selected || !defaultBg)
                painter->fillRect(cellRect, bg);
            if (!cc.text.isEmpty()) {
                const bool clip = span > 1 || cc.text.size() > 1;
                if (clip)
                    painter->setClipRect(cellRect);
                painter->setPen(fg);
                painter->drawText(cellRect, Qt::AlignLeft | Qt::AlignVCenter, cc.text);
                if (clip)
                    painter->setClipping(false);
            }
            if (span > 1)
                c += span - 1;
        }
    }

    if (snap.cursorVisible && snap.scrollOffset == 0) {
        const int line = snap.cursorLine;
        if (line >= snap.firstLine && line - snap.firstLine < snap.rows) {
            const int col = snap.cursorCol;
            const int index = (line - snap.firstLine) * snap.cols + col;
            const Cell under = (col >= 0 && col < snap.cols && index < snap.cells.size())
                ? snap.cells.at(index)
                : Cell();
            const int span = qMax(1, under.width);
            const QRectF cursorRect(col * snap.cellW, (line - snap.firstLine) * snap.cellH,
                                    snap.cellW * span, snap.cellH);
            painter->fillRect(cursorRect, QColor(192, 202, 245));
            if (!under.text.isEmpty()) {
                painter->setClipRect(cursorRect);
                painter->setPen(m_background.alpha() == 255 ? m_background : QColor(26, 27, 38));
                painter->drawText(cursorRect, Qt::AlignLeft | Qt::AlignVCenter, under.text);
                painter->setClipping(false);
            }
        }
    }
}
