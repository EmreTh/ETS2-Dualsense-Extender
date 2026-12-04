#pragma once

#include <chrono>
#include "core/HapticTypes.h"
#include "core/Settings.h"
#include "telemetry/VehicleState.h"

class CrashEffect {
public:
    void Reset();

    MotorPulse Evaluate(const VehicleState& veh, const AppSettings& cfg, std::chrono::steady_clock::time_point now);
    static MotorPulse EvaluatePreview(float sliderPercent);

    bool IsLatched() const { return m_latched; }
    bool IsUpright() const { return m_upright; }
    bool WasCrashDetectedThisTick() const { return m_crashDetectedThisTick; }

private:
    float m_prevDamageSum = -1.0f;
    float m_prevSpeedMs = 0.0f;
    float m_prevHorizAccel = 0.0f;
    float m_prevForwardVelMs = 0.0f;
    float m_impactScale = 1.0f;
    bool m_hasPrevSpeed = false;
    bool m_latched = false;
    bool m_upright = true;
    bool m_tipOverMuted = false;
    bool m_crashDetectedThisTick = false;
    std::chrono::steady_clock::time_point m_prevSampleTime{};
    std::chrono::steady_clock::time_point m_stableSince{};
    std::chrono::steady_clock::time_point m_ungroundedSince{};
    std::chrono::steady_clock::time_point m_uprightSince{};
    std::chrono::steady_clock::time_point m_thudStartTime{};
    std::chrono::steady_clock::time_point m_thudEndTime{};
    std::chrono::steady_clock::time_point m_cooldownEndTime{};
    std::chrono::steady_clock::time_point m_detectCooldownEndTime{};
};
