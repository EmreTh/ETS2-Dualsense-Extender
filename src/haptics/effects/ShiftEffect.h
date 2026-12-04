#pragma once

#include <chrono>
#include <functional>
#include <DS5State.h>
#include "core/HapticTypes.h"
#include "core/Settings.h"
#include "telemetry/VehicleState.h"

class ShiftEffect {
public:
    using KeyTapCallback = std::function<void(int triggerDir, int vkCode)>;

    struct Result {
        bool r1ClutchOverride = false;
        bool grindingFault = false;
        bool didUpshift = false;
        bool didDownshift = false;
        bool l1SingleOverride = false;
        DS5W::TriggerEffect leftTrigger{};
        DS5W::TriggerEffect rightTrigger{};
        MotorPulse bodyPulse{};
    };

    void Reset();

    Result Evaluate(const VehicleState& veh,
                    const DS5W::DS5InputState& dsIn,
                    bool controllerOk,
                    const AppSettings& cfg,
                    bool interactiveTestMode,
                    std::chrono::steady_clock::time_point now,
                    const KeyTapCallback& onKeyTap = nullptr);

    static MotorPulse SampleKaThunkJolt(float elapsedMs, float sliderPercent);

private:
    bool m_prevR1Held = false;
    bool m_r2WaitRelease = false;
    bool m_l2WaitRelease = false;
    bool m_r2Armed = false;
    bool m_l2Armed = false;

    int m_pendingTrigger = 0; // 0 = none, 1 = L2 (down), 2 = R2 (up)
    int m_pendingStartGear = 0;
    int m_pendingStartDisplayedGear = 0;
    float m_pendingStartWear = 0.0f;
    std::chrono::steady_clock::time_point m_pendingStartTime{};
    bool m_faultActive = false;
    std::chrono::steady_clock::time_point m_faultEndTime{};

    std::chrono::steady_clock::time_point m_joltStartTime{};
    std::chrono::steady_clock::time_point m_joltEndTime{};
    std::chrono::steady_clock::time_point m_upshiftBlockedUntil{};
};
