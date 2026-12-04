#pragma once

class AppLogger {
public:
    static void InitNearExe(const char* filename = "ets2_dualsense_log.txt");
    static void Shutdown();

    static void Write(const char* tag, const char* fmt, ...);
};
