#pragma once

#include <chrono>
#include <DS5State.h>
#include "core/Settings.h"
#include "telemetry/VehicleState.h"

class LedEffect {
public:
    enum class NotifKind : int {
        None = 0,
        Fine,
        Tollgate,
        FerryTrain,
        JobDelivered,
        JobCancelled
    };

    void Reset();

    void Apply(const VehicleState& veh,
               const AppSettings& cfg,
               std::chrono::steady_clock::time_point now,
               DS5W::DS5OutputState& ioOut);

    static bool IsCriticalWarning(const VehicleState& veh);
    static void ApplyPreview(float elapsedSec, const AppSettings& cfg, DS5W::DS5OutputState& ioOut);
    static void ApplyRolePreview(LedColorRole role,
                                 float elapsedSec,
                                 bool solidDragPreview,
                                 const AppSettings& cfg,
                                 DS5W::DS5OutputState& ioOut);

private:
    bool m_hasPrevEvents = false;
    bool m_prevFined = false;
    bool m_prevTollgate = false;
    bool m_prevFerry = false;
    bool m_prevTrain = false;
    bool m_prevJobDelivered = false;
    bool m_prevJobCancelled = false;
    bool m_overSpeedLatched = false;

    bool m_hasPrevGameTime = false;
    uint32_t m_prevGameTimeMinutes = 0;
    int m_prevRestStopMinutes = 0;

    NotifKind m_activeNotifKind = NotifKind::None;
    std::chrono::steady_clock::time_point m_notifFlashStart{};
    std::chrono::steady_clock::time_point m_notifFlashEnd{};
    std::chrono::steady_clock::time_point m_speedLimitFlashStart{};
    std::chrono::steady_clock::time_point m_speedLimitFlashEnd{};
    std::chrono::steady_clock::time_point m_speedLimitCooldownEnd{};
    std::chrono::steady_clock::time_point m_sleepFlashStart{};
    std::chrono::steady_clock::time_point m_sleepFlashEnd{};
};
