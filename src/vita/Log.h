// The app's log, ux0:data/pocketwormhole/log.txt: written anew each run,
// one line at a time, each flushed at once so that a crash or a kill keeps
// it.
#pragma once

namespace vita {

// Seconds since the app started
double seconds();

// Opens the log (its folder must exist); logLine does nothing before
void openLog(const char *path);
void closeLog();

// One line, with the time in front. The Vita's C library knows no %zu (it
// printed "zu" on 2026-12-20) nor, likely, %llu: cast sizes to unsigned and
// print them with %u.
void logLine(const char *fmt, ...) __attribute__((format(printf, 1, 2)));

} // namespace vita
