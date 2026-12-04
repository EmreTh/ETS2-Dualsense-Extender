#pragma once

#include <chrono>
#include <DS5State.h>
#include "core/HapticTypes.h"
#include "core/Settings.h"
#include "telemetry/VehicleState.h"

// Synthesizes cabin & stationary telemetry haptics:
//  - Parking brake mechanical lock / pneumatic release + trigger hold
//  - Turn signal & hazard directional tick-tock relay feedback (L/R motors)
//  - Refueling liquid resonance & slosh flow + full-tank nozzle shutoff click
class CabinAuxEffect {
public:
    struct Result {
        MotorPulse bodyPulse{};
        bool parkHoldActive = false;
        DS5W::TriggerEffect leftTrigger{};
        DS5W::TriggerEffect rightTrigger{};
        bool refuelingActive = false;
    };

    struct PreviewResult {
        MotorPulse bodyPulse{};
        DS5W::TriggerEffect leftTrigger{};
        DS5W::TriggerEffect rightTrigger{};
        bool highlightAmberLed = false;
        float simulatedFuelRatio = -1.0f; // >= 0 during refuel preview
    };

    void Reset();

    Result Evaluate(const VehicleState& veh,
                    const AppSettings& cfg,
                    std::chrono::steady_clock::time_point now);

    static PreviewResult EvaluateParkBrakePreview(float elapsedSec, float sliderPercent);
    static PreviewResult EvaluateBlinkerPreview(float elapsedSec, float sliderPercent);
    static PreviewResult EvaluateRefuelPreview(float elapsedSec, float sliderPercent);

private:
    // Parking brake state
    bool m_hasPrevParkBrake = false;
    bool m_prevParkBrake = false;
    int m_parkEventDir = 0; // +1 engage, -1 release
    std::chrono::steady_clock::time_point m_parkEventStart{};
    std::chrono::steady_clock::time_point m_parkEventEnd{};

    // Blinker / hazard state
    bool m_hasPrevBlinker = false;
    bool m_prevLeftOn = false;
    bool m_prevRightOn = false;
    int m_blinkerSide = 0; // -1 left, +1 right, 0 both/hazard
    bool m_blinkerTickOn = true;
    std::chrono::steady_clock::time_point m_blinkerStart{};
    std::chrono::steady_clock::time_point m_blinkerEnd{};

    // Refueling liquid flow state
    bool m_hasPrevFuel = false;
    float m_prevFuelLiters = 0.0f;
    float m_prevFuelRatio = 1.0f;
    bool m_prevRefuelFlag = false;
    float m_flowEnv = 0.0f;
    std::chrono::steady_clock::time_point m_prevEvalTime{};
    std::chrono::steady_clock::time_point m_refuelStart{};
    std::chrono::steady_clock::time_point m_refuelActiveUntil{};
    std::chrono::steady_clock::time_point m_nozzleClickEnd{};
};
