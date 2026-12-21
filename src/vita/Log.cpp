#include "Log.h"

#include <psp2/kernel/processmgr.h>

#include <cstdarg>
#include <cstdio>

namespace vita {

namespace {
std::FILE *logFile = nullptr;
}

double seconds() { return sceKernelGetProcessTimeWide() / 1e6; }

void openLog(const char *path) { logFile = std::fopen(path, "w"); }

void closeLog() {
    if (logFile)
        std::fclose(logFile);
    logFile = nullptr;
}

void logLine(const char *fmt, ...) {
    if (!logFile)
        return;
    std::fprintf(logFile, "[%8.3f] ", seconds());
    va_list args;
    va_start(args, fmt);
    std::vfprintf(logFile, fmt, args);
    va_end(args);
    std::fputc('\n', logFile);
    std::fflush(logFile);
}

} // namespace vita
