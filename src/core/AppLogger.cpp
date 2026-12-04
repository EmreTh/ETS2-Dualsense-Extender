#include "core/AppLogger.h"

#include <windows.h>
#include <cstdarg>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <mutex>

namespace {
constexpr uintmax_t kMaxLogFileBytes = 1500000u;

std::mutex g_logMutex;
std::ofstream g_logFile;
std::filesystem::path g_logFilePath;
uintmax_t g_logBytesWritten = 0;
bool g_logEnabled = false;

void RotateLogLocked() {
    if (g_logFile.is_open()) {
        g_logFile.flush();
        g_logFile.close();
    }
    std::error_code ec;
    std::filesystem::path prevPath = g_logFilePath;
    prevPath += ".prev";
    std::filesystem::remove(prevPath, ec);
    std::filesystem::rename(g_logFilePath, prevPath, ec);
    g_logBytesWritten = 0;
    g_logFile.open(g_logFilePath, std::ios::out | std::ios::trunc);
    g_logEnabled = g_logFile.is_open();
    if (g_logEnabled) {
        const char* hdr = "=== Log rotated at runtime ===\n";
        g_logFile << hdr;
        g_logFile.flush();
        g_logBytesWritten = std::strlen(hdr);
    }
}
} // namespace

void AppLogger::InitNearExe(const char* filename) {
    std::lock_guard<std::mutex> lock(g_logMutex);
    if (g_logFile.is_open()) {
        g_logFile.close();
    }

    wchar_t exePath[MAX_PATH]{};
    DWORD len = GetModuleFileNameW(nullptr, exePath, MAX_PATH);
    std::filesystem::path outPath;
    if (len > 0 && len < MAX_PATH) {
        outPath = std::filesystem::path(exePath).parent_path() / (filename ? filename : "ets2_dualsense_log.txt");
    } else {
        outPath = std::filesystem::path(filename ? filename : "ets2_dualsense_log.txt");
    }

    g_logFilePath = outPath;
    std::error_code ec;
    uintmax_t existingSize = 0;
    if (std::filesystem::exists(outPath, ec)) {
        existingSize = std::filesystem::file_size(outPath, ec);
        if (ec) existingSize = 0;
        if (existingSize > kMaxLogFileBytes) {
            std::filesystem::path prevPath = outPath;
            prevPath += ".prev";
            std::filesystem::remove(prevPath, ec);
            std::filesystem::rename(outPath, prevPath, ec);
            existingSize = 0;
        }
    }

    g_logBytesWritten = existingSize;
    g_logFile.open(outPath, std::ios::out | std::ios::app);
    g_logEnabled = g_logFile.is_open();

    if (g_logEnabled) {
        SYSTEMTIME st{};
        GetLocalTime(&st);
        char hdr[128]{};
        const int n = std::snprintf(
            hdr, sizeof(hdr),
            "\n=== ETS2 DualSense Extender Session Start %04u-%02u-%02u %02u:%02u:%02u ===\n",
            st.wYear, st.wMonth, st.wDay, st.wHour, st.wMinute, st.wSecond);
        if (n > 0) {
            g_logFile << hdr;
            g_logFile.flush();
            g_logBytesWritten += static_cast<uintmax_t>(n);
        }
    }
}

void AppLogger::Shutdown() {
    std::lock_guard<std::mutex> lock(g_logMutex);
    if (g_logFile.is_open()) {
        g_logFile << "=== Session End ===\n";
        g_logFile.flush();
        g_logFile.close();
    }
    g_logEnabled = false;
}

void AppLogger::Write(const char* tag, const char* fmt, ...) {
    std::lock_guard<std::mutex> lock(g_logMutex);
    if (!g_logEnabled || !g_logFile.is_open() || !fmt) return;

    char msgBuf[1024]{};
    va_list args;
    va_start(args, fmt);
    const int msgLen = std::vsnprintf(msgBuf, sizeof(msgBuf), fmt, args);
    va_end(args);

    SYSTEMTIME st{};
    GetLocalTime(&st);
    char tsBuf[40]{};
    const int tsLen = std::snprintf(tsBuf, sizeof(tsBuf), "[%02u:%02u:%02u.%03u] [%s] ",
                                    st.wHour, st.wMinute, st.wSecond, st.wMilliseconds,
                                    tag ? tag : "INFO");

    g_logFile << tsBuf << msgBuf << '\n';
    g_logFile.flush();

    if (tsLen > 0) g_logBytesWritten += static_cast<uintmax_t>(tsLen);
    if (msgLen > 0) g_logBytesWritten += static_cast<uintmax_t>(msgLen) + 1u;
    if (g_logBytesWritten > kMaxLogFileBytes) {
        RotateLogLocked();
    }
}
