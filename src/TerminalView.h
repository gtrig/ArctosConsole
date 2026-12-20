#pragma once

#include <QFont>
#include <QMutex>
#include <QPointF>
#include <QQuickPaintedItem>
#include <QVector>

#include "VTermBridge.h"

class VTermBridge;
class QWheelEvent;
class QMouseEvent;

// Paints the vterm cell grid with a painter; cells come from VTermBridge.
// Scrollback lines above the current screen are drawn when scrolled up.
class TerminalView : public QQuickPaintedItem {
    Q_OBJECT
    Q_PROPERTY(VTermBridge *bridge READ bridge WRITE setBridge)
    Q_PROPERTY(QFont font READ font WRITE setFont)
    Q_PROPERTY(QColor background READ background WRITE setBackground)
    Q_PROPERTY(int scrollOffset READ scrollOffset WRITE setScrollOffset NOTIFY scrollOffsetChanged)
    Q_PROPERTY(bool hasSelection READ hasSelection NOTIFY selectionChanged)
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
    bool hasSelection() const { return m_hasSelection; }

    Q_INVOKABLE void copySelection();
    Q_INVOKABLE void pasteClipboard();
    Q_INVOKABLE void clearSelection();

signals:
    void scrollOffsetChanged();
    void selectionChanged();
    void contextMenuRequested(qreal x, qreal y);

protected:
    void mousePressEvent(QMouseEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;
    void geometryChange(const QRectF &newGeometry, const QRectF &oldGeometry) override;

private:
    struct Snapshot {
        int rows = 0;
        int cols = 0;
        int firstLine = 0;
        int cursorLine = 0;
        int cursorCol = 0;
        int scrollOffset = 0;
        bool cursorVisible = true;
        qreal cellW = 0;
        qreal cellH = 0;
        QVector<Cell> cells;
    };

    struct Metrics {
        qreal cellW = 0;
        qreal cellH = 0;
        int rows = 0;
        int cols = 0;
        int firstLine = 0;
    };

    Metrics metrics() const;
    bool cellAt(const QPointF &pos, int *line, int *col) const;
    bool cellSelected(int line, int col) const;
    QString selectedText() const;
    void setSelection(int startLine, int startCol, int endLine, int endCol);
    void normalizeSelection(int *startLine, int *startCol, int *endLine, int *endCol) const;
    void syncSize();
    void scheduleSnapshot();
    void rebuildSnapshot();

    VTermBridge *m_bridge = nullptr;
    QFont m_font{QStringLiteral("Monospace")};
    QColor m_background{26, 27, 38};
    bool m_hasSelection = false;
    bool m_selecting = false;
    int m_selStartLine = 0;
    int m_selStartCol = 0;
    int m_selEndLine = 0;
    int m_selEndCol = 0;
    bool m_snapshotQueued = false;
    QMutex m_snapshotMutex;
    Snapshot m_snapshot;
};
