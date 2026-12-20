#include "Log.h"

#include <QtGlobal>

namespace {

bool g_enabled = false;
QtMessageHandler g_previous = nullptr;

void handler(QtMsgType type, const QMessageLogContext &context, const QString &message)
{
    if (!g_enabled && type != QtCriticalMsg && type != QtFatalMsg)
        return;
    if (g_previous)
        g_previous(type, context, message);
}

} // namespace

void Log::install()
{
    g_previous = qInstallMessageHandler(handler);
}

void Log::setEnabled(bool enabled)
{
    g_enabled = enabled;
}

bool Log::enabled()
{
    return g_enabled;
}
