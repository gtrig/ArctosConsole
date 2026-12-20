#include "Pty.h"

#include <QSocketNotifier>
#include <QSettings>
#include <QDebug>

#include <cstdlib>
#include <pty.h>
#include <sys/ioctl.h>
#include <unistd.h>

Pty::Pty(QObject *parent)
    : QObject(parent)
{
}

Pty::~Pty()
{
    if (m_fd >= 0)
        close(m_fd);
    delete m_notifier;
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

    if (pid == 0) {
        // Child: exec the shell. argv[0] must be the shell's own name; with "sh"
        // zsh treats itself as a plain sh and skips the prompt setup (bare $ prompt).
        const QByteArray name = QString::fromUtf8(shellData).section('/', -1).toUtf8();
        setsid();
        execl(shell, name.constData(), (char *)nullptr);
        _exit(127);
    }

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
    char buf[4096];
    const ssize_t n = ::read(m_fd, buf, sizeof(buf));
    if (n > 0) {
        emit dataReady(QByteArray(buf, size_t(n)));
    } else if (n == 0)
        emit exited();
    // n < 0: EAGAIN handled by notifier; EIO means child exited.
}