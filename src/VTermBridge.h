#pragma once

#include <QColor>
#include <QObject>
#include <vterm.h>

class Pty;

struct Cell {
    QString text;
    QColor fg;
    QColor bg;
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
public:
    explicit VTermBridge(QObject *parent = nullptr);
    ~VTermBridge() override;

    int rows() const;
    int cols() const;
    bool cursorVisible() const;
    int cursorRow() const;
    int cursorCol() const;
    QString title() const { return m_title; }

    Cell cell(int row, int col) const;

    Q_INVOKABLE void start();
    Q_INVOKABLE void sendKey(int key, int mods);
    Q_INVOKABLE void writeText(const QString &text);

    VTerm *vterm() const { return m_vt; }

signals:
    void geometryChanged();
    void cursorChanged();
    void titleChanged();

private:
    void feed(const char *data, int len);
    void drainOutput();
    void setCursorVisible(bool visible);

    VTerm *m_vt = nullptr;
    VTermState *m_state = nullptr;
    VTermScreen *m_screen = nullptr;
    Pty *m_pty = nullptr;
    bool m_cursorVisible = true;
    QString m_title;

    QColor colorOf(const VTermColor &c) const;
    static int stateSetTermProp(VTermProp prop, VTermValue *val, void *user);
};