#pragma once

#include <chrono>
#include <DS5State.h>
#include "core/HapticTypes.h"
#include "core/MathUtil.h"
#include "core/Settings.h"
#include "telemetry/VehicleState.h"

class StarterEngineEffect {
public:
    struct Result {
        StarterStage stage = StarterStage::IdleOff;
        MotorPulse bodyPulse{};
        bool highRpmTriggerActive = false;
        DS5W::TriggerEffect rightTriggerHighRpm{};
    };

    void Reset();

    Result Evaluate(const VehicleState& veh,
                    const AudioSyncMetrics& audio,
                    const AppSettings& cfg,
                    std::chrono::steady_clock::time_point now,
                    bool starterBtnHeld = false);

    MotorPulse EvaluateEnginePreview(float elapsedSec, const AppSettings& cfg, float dt);
    MotorPulse EvaluateAudioSyncPreview(float elapsedSec, const AppSettings& cfg, float dt);
    static MotorPulse EvaluateStarterPreview(float elapsedSec, float sliderPercent);
    static Result EvaluateHighRpmPreview(float elapsedSec, float sliderPercent);

    StarterStage Stage() const { return m_stage; }

private:
    MotorPulse ComputeRunningEngine(float rpm, float rpmMax, float throttle,
                                    const AudioSyncMetrics& audio,
                                    const AppSettings& cfg, float dt);

    StarterStage m_stage = StarterStage::IdleOff;
    bool m_hasPrev = false;
    bool m_prevElectric = false;
    bool m_prevEngineEnabled = false;
    bool m_prevStarterBtn = false;
    bool m_suppressBtnCrankUntilRelease = false;
    bool m_btnPressedWithElecOff = false;
    bool m_waitForZeroRpmAfterShutoff = false;
    std::chrono::steady_clock::time_point m_starterBtnSince{};
    std::chrono::steady_clock::time_point m_engineOnSince{};

    std::chrono::steady_clock::time_point m_crankStart{};
    std::chrono::steady_clock::time_point m_crankLastSignal{};
    std::chrono::steady_clock::time_point m_kickStart{};
    std::chrono::steady_clock::time_point m_kickEnd{};
    float m_nextKickAtSec = 0.0f;
    float m_kickPeriodSec = 0.20f;
    float m_crankWear01 = 0.0f;

    std::chrono::steady_clock::time_point m_lurchStart{};
    std::chrono::steady_clock::time_point m_lurchEnd{};

    std::chrono::steady_clock::time_point m_prevTick{};
    float m_prevRpm = 0.0f;
    bool m_rpmPrimed = false;
    float m_revActivity = 0.0f;
    float m_firingPhase = 0.0f;
    float m_pulseAmp = 0.85f;
    bool m_pulseSkip = false;
    float m_chopPhase = 0.0f;
    mathu::Rng m_rng{0x9E3779B9u};
};
