#pragma once

// Diagnostic logging is off unless ARCTOS_LOG, --log, or the logging setting
// turns it on. Critical errors still print.
namespace Log {
void install();
void setEnabled(bool enabled);
bool enabled();
}
