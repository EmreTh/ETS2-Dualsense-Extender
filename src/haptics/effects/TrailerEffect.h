#pragma once

#include <chrono>
#include "core/HapticTypes.h"
#include "core/Settings.h"
#include "telemetry/VehicleState.h"

class TrailerEffect {
public:
    enum class Mode : int {
        None = 0,
        Attaching = 1,
        Detaching = 2
    };

    void Reset();

    // Evaluates fifth-wheel coupling (attach) and uncoupling (detach) haptics.
    MotorPulse Evaluate(const VehicleState& veh, const AppSettings& cfg, std::chrono::steady_clock::time_point now);

    // 3.0s preview: plays Attach at 0.05s, then Detach at 1.10s.
    static MotorPulse EvaluatePreview(float elapsedSec, float sliderPercent);

    // Shared waveform shaping for attach (210ms) and detach (175ms).
    static MotorPulse SampleWaveform(Mode mode, float elapsedMs, float sliderPercent);

    Mode CurrentMode() const { return m_mode; }

private:
    bool m_hasPrev = false;
    bool m_prevAttached = false;
    Mode m_mode = Mode::None;
    std::chrono::steady_clock::time_point m_startTime{};
};
