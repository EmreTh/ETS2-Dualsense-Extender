#pragma once

#include <chrono>
#include <string>
#include "core/HapticTypes.h"
#include "core/MathUtil.h"
#include "core/Settings.h"
#include "telemetry/VehicleState.h"

class SurfaceEffect {
public:
    enum class SurfaceKind : int {
        PavedAsphalt = 0,
        Grass = 1,
        GravelDirt = 2,
        RumbleStrip = 3
    };

    void Reset();

    // Evaluates both off-road/grass/rumble-strip texture AND road expansion joints / bumps.
    MotorPulse Evaluate(const VehicleState& veh, const AppSettings& cfg, std::chrono::steady_clock::time_point now);

    MotorPulse EvaluateSurfacePreview(float elapsedSec, float sliderPercent, std::chrono::steady_clock::time_point now);
    static MotorPulse EvaluateRoadBumpPreview(float elapsedSec, float sliderPercent);

    static SurfaceKind ClassifySubstance(const std::string& substanceName);
    const std::string& LastDetectedSurface() const { return m_lastSurfaceName; }

private:
    void StepSurfacePulses(SurfaceKind kind, float speedMs, float roughness01, float sliderPercent,
                           std::chrono::steady_clock::time_point now, MotorPulse& ioPulse);

    bool m_active = false;
    float m_phase = 0.0f;
    std::chrono::steady_clock::time_point m_prevTime{};

    // Suspension delta & road joint tracking
    bool m_hasPrevSusp = false;
    float m_prevSusp[16]{};
    float m_prevLift[16]{};
    float m_prevVertAccelY = 0.0f;
    std::chrono::steady_clock::time_point m_jointEnd{};
    std::chrono::steady_clock::time_point m_jointCooldownEnd{};
    std::chrono::steady_clock::time_point m_notUprightSince{};
    float m_jointSeverity = 0.7f;
    bool m_jointHeavy = false;

    std::string m_lastSurfaceName = "asphalt";
};
