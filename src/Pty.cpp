#include "Pty.h"

#include <QSocketNotifier>
#include <QSettings>
#include <QDebug>

#include <cerrno>
#include <cstring>

#include <csignal>
#include <cstdlib>
#include <fcntl.h>
#include <pty.h>
#include <sys/ioctl.h>
#include <sys/wait.h>
#include <unistd.h>

Pty::Pty(QObject *parent)
    : QObject(parent)
{
}

Pty::~Pty()
{
    stop();
}

void Pty::stop()
{
    if (m_notifier) {
        m_notifier->setEnabled(false);
        delete m_notifier;
        m_notifier = nullptr;
    }
    if (m_fd >= 0) {
        close(m_fd);
        m_fd = -1;
    }
    if (m_pid > 0) {
        kill(m_pid, SIGHUP);
        waitpid(m_pid, nullptr, 0);
        m_pid = -1;
    }
}

bool Pty::start()
{
    if (m_fd >= 0)
        return true;

    QByteArray shellData = QSettings(QStringLiteral("ArctosWebLabs"), QStringLiteral("arctosconsole"))
                              .value(QStringLiteral("shell"))
                              .toString()
                              .toUtf8();
    // Prefer zsh/bash over plain sh: dash does not redraw its prompt after a resize,
    // while bash/zsh redraw on SIGWINCH. Fall back to whatever $SHELL names.
    if (shellData.isEmpty()) {
        shellData = access("/bin/zsh", R_OK) == 0 ? QByteArray("/bin/zsh")
                                                : QByteArray("/bin/bash");
    }
    const char *shell = shellData.isEmpty() ? "/bin/sh" : shellData.constData();

    struct winsize ws {};
    ws.ws_row = 24;
    ws.ws_col = 80;

    const pid_t pid = forkpty(&m_fd, nullptr, nullptr, &ws);
    if (pid == -1) {
        m_error = QStringLiteral("forkpty failed");
        return false;
    }
    m_pid = pid;

    if (pid == 0) {
        // Child: exec the shell. argv[0] must be the shell's own name; with "sh"
        // zsh treats itself as a plain sh and skips the prompt setup (bare $ prompt).
        const QByteArray name = QString::fromUtf8(shellData).section('/', -1).toUtf8();
        setsid();
        // GUI launches often inherit TERM=dumb or no TERM at all. Powerlevel10k
        // then drops 256-color segments, cursor placement, and the right prompt.
        setenv("TERM", "xterm-256color", 1);
        setenv("COLORTERM", "truecolor", 1);
        const char *lang = getenv("LANG");
        if (!lang || !strstr(lang, "UTF-8"))
            setenv("LANG", "C.UTF-8", 1);
        execl(shell, name.constData(), (char *)nullptr);
        _exit(127);
    }

    const int flags = fcntl(m_fd, F_GETFL, 0);
    if (flags >= 0)
        fcntl(m_fd, F_SETFL, flags | O_NONBLOCK);

    m_notifier = new QSocketNotifier(m_fd, QSocketNotifier::Read);
    m_notifier->setEnabled(true);
    connect(m_notifier, &QSocketNotifier::activated, this, &Pty::readReady);
    return true;
}

void Pty::write(const char *data, int len)
{
    if (m_fd < 0)
        return;
    const ssize_t written = ::write(m_fd, data, len);
    (void)written;
}

void Pty::resize(int rows, int cols)
{
    if (m_fd < 0)
        return;
    struct winsize ws {};
    ws.ws_row = rows;
    ws.ws_col = cols;
    ioctl(m_fd, TIOCSWINSZ, &ws);
}

void Pty::readReady()
{
    QByteArray chunk;
    char buf[8192];
    while (m_fd >= 0) {
        const ssize_t n = ::read(m_fd, buf, sizeof(buf));
        if (n > 0) {
            chunk.append(buf, int(n));
            continue;
        }
        if (n < 0 && (errno == EAGAIN || errno == EWOULDBLOCK))
            break;
        if (n == 0 || (n < 0 && errno == EIO)) {
            if (m_notifier)
                m_notifier->setEnabled(false);
            if (m_fd >= 0) {
                close(m_fd);
                m_fd = -1;
            }
            if (m_pid > 0) {
                waitpid(m_pid, nullptr, WNOHANG);
                m_pid = -1;
            }
            if (!chunk.isEmpty())
                emit dataReady(chunk);
            emit exited();
            return;
        }
        break;
    }
    if (!chunk.isEmpty())
        emit dataReady(chunk);
}