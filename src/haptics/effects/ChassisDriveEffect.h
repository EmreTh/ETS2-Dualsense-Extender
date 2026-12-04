#pragma once

#include <chrono>
#include <DS5State.h>
#include "core/HapticTypes.h"
#include "core/Settings.h"
#include "telemetry/VehicleState.h"

class ChassisDriveEffect {
public:
    struct Result {
        bool absActive = false;
        bool brakeOverheatActive = false;
        bool cruiseControlActive = false;
        bool boggingActive = false;
        bool wheelspinActive = false;
        DS5W::TriggerEffect leftTrigger{};
        DS5W::TriggerEffect rightTrigger{};
    };

    void Reset();

    Result Evaluate(const VehicleState& veh,
                    const AppSettings& cfg,
                    std::chrono::steady_clock::time_point now);

    static DS5W::TriggerEffect PreviewBrakeStiffness(float sliderPercent,
                                                     float twoStageSliderPct = 85.0f,
                                                     float splitPct = 50.0f,
                                                     bool twoStage = false);
    static DS5W::TriggerEffect PreviewEngineOffBrake(float sliderPercent);
    static DS5W::TriggerEffect PreviewAbs(float sliderPercent);
    static DS5W::TriggerEffect PreviewThrottle(float sliderPercent,
                                                 float twoStageSliderPct = 85.0f,
                                                 float splitPct = 50.0f,
                                                 bool twoStage = false);
    static DS5W::TriggerEffect PreviewHillStrain(float sliderPercent);
    static DS5W::TriggerEffect PreviewWheelspin(float sliderPercent);
    static Result EvaluateTwoStagePreview(const AppSettings& cfg);

private:
    int m_prevGear = 0;
    bool m_brakeOverheated = false;
    std::chrono::steady_clock::time_point m_highTempSince{};
    std::chrono::steady_clock::time_point m_postShiftSuppressEnd{};
    std::chrono::steady_clock::time_point m_absHoldEnd{};
};
