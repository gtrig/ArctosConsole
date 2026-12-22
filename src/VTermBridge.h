#pragma once

#include <QColor>
#include <QObject>
#include <QTimer>
#include <QVector>
#include <vterm.h>

class Pty;

struct Cell {
    QString text;
    QColor fg;
    QColor bg;
    int width = 1;
};

// Wraps a VTerm instance: feeds it bytes from the pty and exposes the screen
// state (cells, cursor, geometry) to the view layer.
class VTermBridge : public QObject {
    Q_OBJECT
    Q_PROPERTY(int rows READ rows NOTIFY geometryChanged)
    Q_PROPERTY(int cols READ cols NOTIFY geometryChanged)
    Q_PROPERTY(bool cursorVisible READ cursorVisible NOTIFY cursorChanged)
    Q_PROPERTY(int cursorRow READ cursorRow NOTIFY cursorChanged)
    Q_PROPERTY(int cursorCol READ cursorCol NOTIFY cursorChanged)
    Q_PROPERTY(QString title READ title NOTIFY titleChanged)
    Q_PROPERTY(int totalLines READ totalLines NOTIFY geometryChanged)
    Q_PROPERTY(int historyLines READ historyLines WRITE setHistoryLines NOTIFY historyLinesChanged)
    Q_PROPERTY(int scrollOffset READ scrollOffset WRITE setScrollOffset NOTIFY scrollChanged)
public:
    explicit VTermBridge(QObject *parent = nullptr);
    ~VTermBridge() override;

    int rows() const;
    int cols() const;
    bool cursorVisible() const;
    int cursorRow() const;
    int cursorCol() const;
    QString title() const { return m_title; }

    int scrollOffset() const;
    void setScrollOffset(int offset);

    Cell cell(int row, int col) const;
    int totalLines() const;
    int cursorLine() const;

    int historyLines() const { return m_historyCap; }
    void setHistoryLines(int lines);

    void resize(int rows, int cols);
    void refreshDefaultColors();

    Q_INVOKABLE void start();
    Q_INVOKABLE void restart();
    Q_INVOKABLE void sendKey(int key, int mods, const QString &text = QString());
    Q_INVOKABLE void writeText(const QString &text);
    Q_INVOKABLE void pasteText(const QString &text);

    VTerm *vterm() const { return m_vt; }

signals:
    void geometryChanged();
    void cursorChanged();
    void titleChanged();
    void scrollChanged();
    void historyLinesChanged();
    void screenChanged();
    // Emitted once when the shell process running in this bridge exits
    // (e.g. the user typed `exit`). SessionManager listens to this to close
    // the pane/tab holding this bridge.
    void processExited();

private:
    void feed(const char *data, int len);
    void drainOutput();
    void scanTitle(const char *data, size_t len);
    void onPtyExited();
    void setCursorVisible(bool visible);
    void scheduleRefresh();
    void flushRefresh();
    void resetScrollToBottom();

    enum ScanState { ScanText, ScanEsc, ScanOsc, ScanTitle, ScanTitleEnd };
    QColor colorOf(const VTermColor &c) const;
    static int sbPush(int cols, const VTermScreenCell *cells, void *user);
    static int sbPop(int cols, VTermScreenCell *cells, void *user);
    static int sbClear(void *user);

    VTerm *m_vt = nullptr;
    VTermState *m_state = nullptr;
    VTermScreen *m_screen = nullptr;
    Pty *m_pty = nullptr;
    bool m_cursorVisible = true;
    QString m_title;
    QByteArray m_scanBuf;
    ScanState m_scanState = ScanText;
    int m_scrollOffset = 0;
    QVector<QVector<Cell>> m_history;
    int m_historyCap = 1000;
    QColor m_defaultFg{255, 255, 255};
    QColor m_defaultBg{26, 27, 38};
    bool m_refreshQueued = false;
    bool m_processExited = false;
    QTimer m_ptyResizeTimer;
    int m_sbCapacity = 80;
    int m_lastRows = -1;
    int m_lastCols = -1;
    int m_lastHistory = -1;
};