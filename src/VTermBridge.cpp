#include "VTermBridge.h"
#include "Pty.h"

#include <QColor>
#include <QSettings>

VTermBridge::VTermBridge(QObject *parent)
    : QObject(parent)
{
    m_vt = vterm_new(24, 80);
    vterm_set_utf8(m_vt, true);
    m_state = vterm_obtain_state(m_vt);
    m_screen = vterm_obtain_screen(m_vt);
    // The callback structs must outlive the constructor: libvterm keeps
    // the pointer, so they cannot be stack locals here.
    static VTermScreenCallbacks screenCb {};
    screenCb.sb_pushline = &VTermBridge::sbPush;
    screenCb.sb_popline = &VTermBridge::sbPop;
    screenCb.sb_clear = &VTermBridge::sbClear;
    vterm_screen_set_callbacks(m_screen, &screenCb, this);
    vterm_screen_enable_reflow(m_screen, true);
    vterm_screen_reset(m_screen, 1);

    // NOTE: no VTermStateCallbacks registration. Registering them makes
    // libvterm defer its own handling of the escape sequences bash emits
    // (e.g. DEC 2004 bracketed paste) through the callback struct, which
    // emptied the screen; titles are parsed from the raw pty bytes instead.

    const QSettings cfg(QStringLiteral("ArctosWebLabs"), QStringLiteral("arctosconsole"));
    const QColor bg = cfg.value(QStringLiteral("background"), QColor(26, 27, 38)).value<QColor>();
    VTermColor fg, vtBg;
    vterm_color_rgb(&fg, 255, 255, 255);
    vterm_color_rgb(&vtBg, bg.red(), bg.green(), bg.blue());
    vterm_state_set_default_colors(m_state, &fg, &vtBg);

    m_pty = new Pty(this);
    m_historyCap = QSettings(QStringLiteral("ArctosWebLabs"), QStringLiteral("arctosconsole"))
                         .value(QStringLiteral("historyLines"), 1000)
                         .toInt();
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

void VTermBridge::resize(int rows, int cols)
{
    // Resize both the vterm screen and the pty winsize; the ioctl sends
    // SIGWINCH to the shell so bash redraws its prompt after the screen reset.
    vterm_set_size(m_vt, rows, cols);
    m_pty->resize(rows, cols);
}

void VTermBridge::feed(const char *data, int len)
{
    scanTitle(data, size_t(len));
    vterm_input_write(m_vt, data, size_t(len));
    drainOutput();
    m_scrollOffset = qBound(0, m_scrollOffset, qMax(0, totalLines() - rows()));
    emit geometryChanged();
    emit cursorChanged();
    emit scrollChanged();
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

// Scan raw pty bytes for OSC title sequences (ESC ] 0;title BEL or ESC ] 0;title ESC \)
// and update m_title. Runs before vterm_input_write so the bytes are still intact.
void VTermBridge::scanTitle(const char *data, size_t len)
{
    for (size_t i = 0; i < len; ++i) {
        const char c = data[i];
        switch (m_scanState) {
        case ScanText:
            if (c == '\x1b')
                m_scanState = ScanEsc;
            break;
        case ScanEsc:
            m_scanState = (c == ']') ? ScanOsc : ScanText;
            break;
        case ScanOsc:
            if (c == ';')
                m_scanState = ScanTitle;
            else if (c >= '0' && c <= '9') {}
            else
                m_scanState = ScanText;
            break;
        case ScanTitle:
            if (c == '\a') {
                m_scanState = ScanText;
                m_title = QString::fromUtf8(m_scanBuf);
                emit titleChanged();
            } else if (c == '\x1b') {
                m_scanState = ScanTitleEnd;
            } else if (m_scanBuf.size() < 256) {
                m_scanBuf.append(c);
            }
            break;
        case ScanTitleEnd:
            m_scanState = ScanText;
            break;
        }
    }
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
    if (row < m_history.size()) {
        const QVector<Cell> &line = m_history.at(row);
        return (col >= 0 && col < line.size()) ? line.at(col) : Cell();
    }

    VTermScreenCell c {};
    vterm_screen_get_cell(m_screen, {row - m_history.size(), col}, &c);

    Cell out;
    out.text = c.chars[0] ? QString::fromUcs4(c.chars, 1) : QString();
    out.fg = colorOf(c.fg);
    out.bg = colorOf(c.bg);
    return out;
}

int VTermBridge::totalLines() const
{
    int r, c;
    vterm_get_size(m_vt, &r, &c);
    return m_history.size() + r;
}

int VTermBridge::cursorLine() const
{
    return m_history.size() + cursorRow();
}

int VTermBridge::scrollOffset() const
{
    return m_scrollOffset;
}

void VTermBridge::setScrollOffset(int offset)
{
    const int max = qMax(0, totalLines() - rows());
    m_scrollOffset = qBound(0, offset, max);
    emit scrollChanged();
}

void VTermBridge::setHistoryLines(int lines)
{
    m_historyCap = qMax(1, lines);
    emit historyLinesChanged();
}

int VTermBridge::sbPush(int cols, const VTermScreenCell *cells, void *user)
{
    auto *self = static_cast<VTermBridge *>(user);
    QVector<Cell> line;
    line.reserve(cols);
    for (int i = 0; i < cols; ++i) {
        const VTermScreenCell &c = cells[i];
        int len = 0;
        while (len < VTERM_MAX_CHARS_PER_CELL && c.chars[len])
            ++len;
        Cell out;
        out.text = len > 0 ? QString::fromUcs4(c.chars, len) : QString();
        out.fg = self->colorOf(c.fg);
        out.bg = self->colorOf(c.bg);
        line.append(out);
    }
    if (self->m_history.size() >= self->m_historyCap)
        self->m_history.removeFirst();
    self->m_history.append(line);
    return 1;
}

int VTermBridge::sbPop(int cols, VTermScreenCell *cells, void *user)
{
    auto *self = static_cast<VTermBridge *>(user);
    if (self->m_history.isEmpty())
        return 0;
    const QVector<Cell> &line = self->m_history.takeFirst();
    for (int i = 0; i < cols; ++i) {
        VTermScreenCell c {};
        const Cell &src = (i < line.size()) ? line.at(i) : Cell();
        if (!src.text.isEmpty())
            c.chars[0] = static_cast<uint32_t>(src.text.at(0).unicode());
        cells[i] = c;
    }
    return 1;
}

int VTermBridge::sbClear(void *user)
{
    auto *self = static_cast<VTermBridge *>(user);
    self->m_history.clear();
    self->m_scrollOffset = 0;
    emit self->scrollChanged();
    return 1;
}

QColor VTermBridge::colorOf(const VTermColor &c) const
{
    if (c.type & VTERM_COLOR_DEFAULT_MASK)
        return (c.type & VTERM_COLOR_DEFAULT_FG)
            ? QColor(255, 255, 255)
            : QSettings(QStringLiteral("ArctosWebLabs"), QStringLiteral("arctosconsole"))
                  .value(QStringLiteral("background"), QColor(26, 27, 38))
                  .value<QColor>();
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

void VTermBridge::sendKey(int key, int mods, const QString &text)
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
        // The event text is authoritative: it already accounts for shift and
        // caps-lock (QChar(key) alone would always yield the uppercase symbol).
        if (!text.isEmpty())
            seq = text;
        else {
            QChar ch(key);
            if (ch.isLetter() && !(mods & Qt::ShiftModifier))
                ch = ch.toLower();
            if (ch.isPrint())
                seq = QString(ch);
        }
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