#include "VTermBridge.h"
#include "Pty.h"

#include <QColor>

VTermBridge::VTermBridge(QObject *parent)
    : QObject(parent)
{
    m_vt = vterm_new(24, 80);
    vterm_set_utf8(m_vt, true);
    m_state = vterm_obtain_state(m_vt);
    m_screen = vterm_obtain_screen(m_vt);
    vterm_screen_set_callbacks(m_screen, nullptr, this);
    vterm_screen_enable_reflow(m_screen, true);
    vterm_screen_reset(m_screen, 1);

    VTermStateCallbacks stateCb {};
    stateCb.settermprop = &VTermBridge::stateSetTermProp;
    vterm_state_set_callbacks(m_state, &stateCb, this);

    VTermColor fg, bg;
    vterm_color_rgb(&fg, 255, 255, 255);
    vterm_color_rgb(&bg, 0, 0, 0);
    vterm_state_set_default_colors(m_state, &fg, &bg);

    m_pty = new Pty(this);
    connect(m_pty, &Pty::dataReady, this, [this](const QByteArray &data) {
        feed(data.constData(), data.size());
    });
    connect(m_pty, &Pty::exited, this, [this] {
        emit geometryChanged();
        emit cursorChanged();
    });
}

VTermBridge::~VTermBridge()
{
    if (m_vt)
        vterm_free(m_vt);
}

void VTermBridge::start()
{
    m_pty->start();
}

void VTermBridge::feed(const char *data, int len)
{
    vterm_input_write(m_vt, data, size_t(len));
    drainOutput();
    emit geometryChanged();
    emit cursorChanged();
}

void VTermBridge::drainOutput()
{
    const size_t avail = vterm_output_get_buffer_current(m_vt);
    if (avail == 0)
        return;
    char buf[4096];
    const size_t n = vterm_output_read(m_vt, buf, int(qMin(size_t(4096), avail)));
    if (n > 0)
        m_pty->write(buf, int(n));
}

int VTermBridge::stateSetTermProp(VTermProp prop, VTermValue *val, void *user)
{
    auto *self = static_cast<VTermBridge *>(user);
    if (prop == VTERM_PROP_TITLE && val->string.str)
        self->m_title = QString::fromUtf8(val->string.str, val->string.len);
    return 1;
}

int VTermBridge::rows() const
{
    int r, c;
    vterm_get_size(m_vt, &r, &c);
    return r;
}

int VTermBridge::cols() const
{
    int r, c;
    vterm_get_size(m_vt, &r, &c);
    return c;
}

bool VTermBridge::cursorVisible() const { return m_cursorVisible; }

int VTermBridge::cursorRow() const
{
    VTermPos pos;
    vterm_state_get_cursorpos(m_state, &pos);
    return pos.row;
}

int VTermBridge::cursorCol() const
{
    VTermPos pos;
    vterm_state_get_cursorpos(m_state, &pos);
    return pos.col;
}

Cell VTermBridge::cell(int row, int col) const
{
    VTermScreenCell c {};
    vterm_screen_get_cell(m_screen, {row, col}, &c);

    Cell out;
    out.text = QString::fromUcs4(c.chars, 1);
    out.fg = colorOf(c.fg);
    out.bg = colorOf(c.bg);
    return out;
}

QColor VTermBridge::colorOf(const VTermColor &c) const
{
    if (c.type & VTERM_COLOR_DEFAULT_MASK)
        return (c.type & VTERM_COLOR_DEFAULT_FG) ? QColor(255, 255, 255) : QColor(0, 0, 0);
    VTermColor col = c;
    vterm_state_convert_color_to_rgb(m_state, &col);
    if (VTERM_COLOR_IS_INDEXED(&col)) {
        VTermColor pal;
        vterm_state_get_palette_color(m_state, col.indexed.idx, &pal);
        vterm_state_convert_color_to_rgb(m_state, &pal);
        return QColor(pal.rgb.red, pal.rgb.green, pal.rgb.blue);
    }
    return QColor(col.rgb.red, col.rgb.green, col.rgb.blue);
}

void VTermBridge::sendKey(int key, int mods)
{
    QString seq;
    switch (key) {
    case Qt::Key_Return: seq = QStringLiteral("\r"); break;
    case Qt::Key_Back: seq = QStringLiteral("\x7f"); break;
    case Qt::Key_Tab: seq = QStringLiteral("\t"); break;
    case Qt::Key_Escape: seq = QStringLiteral("\x1b"); break;
    case Qt::Key_Up: seq = QStringLiteral("\x1b[A"); break;
    case Qt::Key_Down: seq = QStringLiteral("\x1b[B"); break;
    case Qt::Key_Left: seq = QStringLiteral("\x1b[D"); break;
    case Qt::Key_Right: seq = QStringLiteral("\x1b[C"); break;
    default: break;
    }
    if (seq.isEmpty()) {
        const QChar ch(key);
        if (ch.isPrint())
            seq = QString(ch);
    }
    if (mods & Qt::ControlModifier && key >= Qt::Key_A && key <= Qt::Key_Z) {
        const char c = char(key - Qt::Key_A + 1);
        m_pty->write(&c, 1);
        return;
    }
    if (!seq.isEmpty()) {
        const QByteArray utf8 = seq.toUtf8();
        m_pty->write(utf8.constData(), utf8.size());
    }
}

void VTermBridge::writeText(const QString &text)
{
    const QByteArray utf8 = text.toUtf8();
    m_pty->write(utf8.constData(), utf8.size());
}

void VTermBridge::setCursorVisible(bool visible)
{
    m_cursorVisible = visible;
    emit cursorChanged();
}