#include "VTermBridge.h"
#include "Pty.h"

#include <QColor>
#include <QMetaObject>
#include <QSettings>
#include <QDebug>
#include "Log.h"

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
    // Reflow rewraps the live prompt before the shell sees SIGWINCH. zsh/p10k
    // then redraw from the old prompt height and leave the wrapped fragments
    // behind, which stack into extra lines on every resize. The shell redraws
    // the prompt itself once the winsize settles, so keep the grid clipped.
    vterm_screen_enable_reflow(m_screen, false);
    vterm_screen_reset(m_screen, 1);

    m_ptyResizeTimer.setSingleShot(true);
    m_ptyResizeTimer.setInterval(50);
    connect(&m_ptyResizeTimer, &QTimer::timeout, this, [this] {
        m_pty->resize(rows(), cols());
    });

    // NOTE: no VTermStateCallbacks registration. Registering them makes
    // libvterm defer its own handling of the escape sequences bash emits
    // (e.g. DEC 2004 bracketed paste) through the callback struct, which
    // emptied the screen; titles are parsed from the raw pty bytes instead.

    refreshDefaultColors();
    VTermColor fg, vtBg;
    vterm_color_rgb(&fg, m_defaultFg.red(), m_defaultFg.green(), m_defaultFg.blue());
    vterm_color_rgb(&vtBg, m_defaultBg.red(), m_defaultBg.green(), m_defaultBg.blue());
    vterm_state_set_default_colors(m_state, &fg, &vtBg);

    m_pty = new Pty(this);
    m_historyCap = QSettings(QStringLiteral("ArctosWebLabs"), QStringLiteral("arctosconsole"))
                         .value(QStringLiteral("historyLines"), 1000)
                         .toInt();
    connect(m_pty, &Pty::dataReady, this, [this](const QByteArray &data) {
        feed(data.constData(), data.size());
    });
    connect(m_pty, &Pty::exited, this, &VTermBridge::onPtyExited);
}

VTermBridge::~VTermBridge()
{
    if (m_vt)
        vterm_free(m_vt);
}

void VTermBridge::start()
{
    if (m_title.isEmpty()) {
        const QString shell = QSettings(QStringLiteral("ArctosWebLabs"), QStringLiteral("arctosconsole"))
                                  .value(QStringLiteral("shell"), QStringLiteral("/bin/zsh"))
                                  .toString();
        m_title = shell.section(QLatin1Char('/'), -1);
        if (m_title.isEmpty())
            m_title = QStringLiteral("shell");
        emit titleChanged();
    }
    m_processExited = false;
    m_pty->start();
    // The view may already have resized the vterm before the pty existed.
    m_pty->resize(rows(), cols());
}

void VTermBridge::restart()
{
    m_pty->stop();
    m_history.clear();
    m_scrollOffset = 0;
    m_title.clear();
    vterm_screen_reset(m_screen, 1);
    start();
    emit geometryChanged();
    emit cursorChanged();
    emit scrollChanged();
}

void VTermBridge::refreshDefaultColors()
{
    const QSettings cfg(QStringLiteral("ArctosWebLabs"), QStringLiteral("arctosconsole"));
    m_defaultBg = cfg.value(QStringLiteral("background"), QColor(26, 27, 38)).value<QColor>();
    m_defaultFg = cfg.value(QStringLiteral("foreground"), QColor(255, 255, 255)).value<QColor>();
}

void VTermBridge::resize(int rows, int cols)
{
    // Resize the vterm screen immediately so the view grid matches the pane.
    // SIGWINCH is deferred until the size stops changing: a drag would
    // otherwise redraw the prompt at every intermediate column and leave
    // fragments behind.
    if (rows <= 0 || cols <= 0)
        return;
    if (rows == this->rows() && cols == this->cols())
        return;
    // sb_popline is invoked with the old column count. On shrink, libvterm
    // 0.3.3 still has the old scratch buffer; on grow it has already allocated
    // the new width. Allow pops to fill whichever size the callback is given,
    // without writing past the buffer that exists during the call.
    m_sbCapacity = qMax(this->cols(), cols);
    vterm_set_size(m_vt, rows, cols);
    m_scrollOffset = qBound(0, m_scrollOffset, qMax(0, totalLines() - this->rows()));
    m_ptyResizeTimer.start();
    scheduleRefresh();
}

void VTermBridge::feed(const char *data, int len)
{
    scanTitle(data, size_t(len));
    vterm_input_write(m_vt, data, size_t(len));
    drainOutput();
    m_scrollOffset = qBound(0, m_scrollOffset, qMax(0, totalLines() - rows()));
    scheduleRefresh();
}

void VTermBridge::onPtyExited()
{
    emit geometryChanged();
    emit cursorChanged();
    if (m_processExited)
        return;
    m_processExited = true;
    emit processExited();
}

void VTermBridge::scheduleRefresh()
{
    if (m_refreshQueued)
        return;
    m_refreshQueued = true;
    QMetaObject::invokeMethod(this, [this] { flushRefresh(); }, Qt::QueuedConnection);
}

void VTermBridge::flushRefresh()
{
    m_refreshQueued = false;
    refreshDefaultColors();
    const int hist = m_history.size();
    const int r = rows();
    const int c = cols();
    if (hist != m_lastHistory || r != m_lastRows || c != m_lastCols) {
        m_lastHistory = hist;
        m_lastRows = r;
        m_lastCols = c;
        emit geometryChanged();
    }
    emit screenChanged();
    emit cursorChanged();
    emit scrollChanged();
}

void VTermBridge::drainOutput()
{
    char buf[4096];
    while (true) {
        const size_t avail = vterm_output_get_buffer_current(m_vt);
        if (avail == 0)
            return;
        const size_t n = vterm_output_read(m_vt, buf, int(qMin(size_t(4096), avail)));
        if (n == 0)
            return;
        m_pty->write(buf, int(n));
    }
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
    vterm_screen_get_cell(m_screen, {row - int(m_history.size()), col}, &c);

    Cell out;
    int len = 0;
    while (len < VTERM_MAX_CHARS_PER_CELL && c.chars[len])
        ++len;
    out.text = len > 0 ? QString::fromUcs4(reinterpret_cast<const char32_t *>(c.chars), len) : QString();
    out.fg = colorOf(c.fg);
    out.bg = colorOf(c.bg);
    out.width = c.width > 0 ? c.width : 1;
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
    const int next = qBound(0, offset, max);
    if (m_scrollOffset == next)
        return;
    m_scrollOffset = next;
    emit scrollChanged();
    emit screenChanged();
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
        // libvterm marks the cell after a wide glyph with chars[0] == -1; store it
        // empty so the backfill copy replays it as blank rather than a stray glyph.
        while (len < VTERM_MAX_CHARS_PER_CELL && c.chars[len] && c.chars[len] != (uint32_t)-1)
            ++len;
        Cell out;
        out.text = len > 0 ? QString::fromUcs4(reinterpret_cast<const char32_t *>(c.chars), len) : QString();
        out.fg = self->colorOf(c.fg);
        out.bg = self->colorOf(c.bg);
        out.width = c.width > 0 ? c.width : 1;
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
    // Stack semantics: the push stored lines top-first, and libvterm's
    // resize backfill refills the screen bottom-up, so pop the most recent
    // line to restore the original layout.
    const QVector<Cell> &line = self->m_history.takeLast();
    // sbPush stored one cell per column, including the blank cell after a wide
    // glyph, so restore them at the same indices. libvterm's copy loop then
    // steps by width and lands on the glyph that belongs in that column.
    const int n = qMin(cols, self->m_sbCapacity);
    for (int i = 0; i < n; ++i) {
        VTermScreenCell c {};
        const Cell &src = (i < line.size()) ? line.at(i) : Cell();
        if (!src.text.isEmpty())
            c.chars[0] = static_cast<uint32_t>(src.text.at(0).unicode());
        // Width 0 would make the backfill copy loop spin; every stored cell
        // occupies at least one column.
        c.width = src.width > 0 ? src.width : 1;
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
        return (c.type & VTERM_COLOR_DEFAULT_FG) ? m_defaultFg : m_defaultBg;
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
    // Bare modifier presses carry no terminal input; never send them to the pty.
    if (key == Qt::Key_Shift || key == Qt::Key_Control || key == Qt::Key_Alt
            || key == Qt::Key_Meta || key == Qt::Key_AltGr)
        return;

    int modBits = VTERM_MOD_NONE;
    if (mods & Qt::ShiftModifier)
        modBits |= VTERM_MOD_SHIFT;
    if (mods & Qt::AltModifier)
        modBits |= VTERM_MOD_ALT;
    if (mods & Qt::ControlModifier)
        modBits |= VTERM_MOD_CTRL;
    const auto vtMod = static_cast<VTermModifier>(modBits);

    VTermKey vtKey = VTERM_KEY_NONE;
    switch (key) {
    case Qt::Key_Return:
    case Qt::Key_Enter:     vtKey = VTERM_KEY_ENTER; break;
    case Qt::Key_Tab:       vtKey = VTERM_KEY_TAB; break;
    case Qt::Key_Backtab:
        resetScrollToBottom();
        vterm_keyboard_key(m_vt, VTERM_KEY_TAB, static_cast<VTermModifier>(modBits | VTERM_MOD_SHIFT));
        drainOutput();
        return;
    case Qt::Key_Backspace:
    case Qt::Key_Back:
        if ((mods & Qt::ControlModifier) && !(mods & Qt::AltModifier)) {
            resetScrollToBottom();
            const char c = '\x08';
            m_pty->write(&c, 1);
            return;
        }
        vtKey = VTERM_KEY_BACKSPACE;
        break;
    case Qt::Key_Escape:    vtKey = VTERM_KEY_ESCAPE; break;
    case Qt::Key_Up:        vtKey = VTERM_KEY_UP; break;
    case Qt::Key_Down:      vtKey = VTERM_KEY_DOWN; break;
    case Qt::Key_Left:      vtKey = VTERM_KEY_LEFT; break;
    case Qt::Key_Right:     vtKey = VTERM_KEY_RIGHT; break;
    case Qt::Key_Insert:    vtKey = VTERM_KEY_INS; break;
    case Qt::Key_Delete:    vtKey = VTERM_KEY_DEL; break;
    case Qt::Key_Home:      vtKey = VTERM_KEY_HOME; break;
    case Qt::Key_End:       vtKey = VTERM_KEY_END; break;
    case Qt::Key_PageUp:    vtKey = VTERM_KEY_PAGEUP; break;
    case Qt::Key_PageDown:  vtKey = VTERM_KEY_PAGEDOWN; break;
    default:
        if (key >= Qt::Key_F1 && key <= Qt::Key_F12)
            vtKey = static_cast<VTermKey>(VTERM_KEY_FUNCTION_0 + (key - Qt::Key_F1 + 1));
        break;
    }

    if (vtKey != VTERM_KEY_NONE) {
        resetScrollToBottom();
        vterm_keyboard_key(m_vt, vtKey, vtMod);
        drainOutput();
        return;
    }

    if (mods & Qt::ControlModifier) {
        char ctrl = -1;
        if (key >= Qt::Key_A && key <= Qt::Key_Z)
            ctrl = char(key - Qt::Key_A + 1);
        else if (key == Qt::Key_Space || key == Qt::Key_At || key == Qt::Key_2)
            ctrl = '\x00';
        else if (key == Qt::Key_BracketLeft)
            ctrl = '\x1b';
        else if (key == Qt::Key_Backslash)
            ctrl = '\x1c';
        else if (key == Qt::Key_BracketRight)
            ctrl = '\x1d';
        else if (key == Qt::Key_AsciiCircum || key == Qt::Key_6)
            ctrl = '\x1e';
        else if (key == Qt::Key_Underscore || key == Qt::Key_Minus)
            ctrl = '\x1f';

        if (ctrl != -1) {
            resetScrollToBottom();
            if (mods & Qt::AltModifier) {
                const char esc = '\x1b';
                m_pty->write(&esc, 1);
            }
            m_pty->write(&ctrl, 1);
            return;
        }
    }

    if (!text.isEmpty()) {
        resetScrollToBottom();
        QByteArray utf8 = text.toUtf8();
        if (mods & Qt::AltModifier)
            utf8.prepend('\x1b');
        m_pty->write(utf8.constData(), utf8.size());
    }
}

void VTermBridge::resetScrollToBottom()
{
    if (m_scrollOffset == 0)
        return;
    m_scrollOffset = 0;
    emit scrollChanged();
    emit screenChanged();
}

void VTermBridge::writeText(const QString &text)
{
    // Typing while scrolled up must snap the view to the bottom so the
    // cursor is visible; otherwise input appears in history and the
    // cursor is hidden behind scrollOffset.
    resetScrollToBottom();
    const QByteArray utf8 = text.toUtf8();
    m_pty->write(utf8.constData(), utf8.size());
}

void VTermBridge::pasteText(const QString &text)
{
    if (text.isEmpty())
        return;
    QString normalized = text;
    normalized.replace(QStringLiteral("\r\n"), QStringLiteral("\n"));
    normalized.replace(QLatin1Char('\r'), QLatin1Char('\n'));
    // Bracketed paste keeps shells from executing intermediate newlines
    // until the paste is complete.
    writeText(QStringLiteral("\x1b[200~") + normalized + QStringLiteral("\x1b[201~"));
}

void VTermBridge::setCursorVisible(bool visible)
{
    m_cursorVisible = visible;
    emit cursorChanged();
}