#pragma once

#include <chrono>
#include <windows.h>
#include "telemetry/VehicleState.h"

class ScsTelemetryReader {
public:
    ScsTelemetryReader() = default;
    ~ScsTelemetryReader();

    ScsTelemetryReader(const ScsTelemetryReader&) = delete;
    ScsTelemetryReader& operator=(const ScsTelemetryReader&) = delete;

    bool TryConnect();
    void Close();
    bool IsConnected() const { return m_pMapView != nullptr; }

    VehicleState Read(std::chrono::steady_clock::time_point now);

    static bool QueryEts2Foreground(uint32_t& outPid);

private:
    HANDLE m_hMapFile = nullptr;
    const void* m_pMapView = nullptr;
    uint64_t m_prevSimTime = 0;
    std::chrono::steady_clock::time_point m_lastSimTimeChange{};
    bool m_hasPrevSimTime = false;
};
