#pragma once

#include <cstdint>
#include <string>
#include <DS5State.h>

// Hardware Gear Protection Cap: 82% of 255 = 209 (~210 out of 255)
constexpr uint8_t kHardwareSafetyCap = 210;

inline uint8_t ClampSafeByte(int v) {
    if (v <= 0) return 0;
    if (v >= static_cast<int>(kHardwareSafetyCap)) return kHardwareSafetyCap;
    return static_cast<uint8_t>(v);
}

inline uint8_t ScaleSafeForce(float norm01, float sliderPercent) {
    if (norm01 <= 0.0f || sliderPercent <= 0.0f) return 0;
    const float n = (norm01 > 1.0f) ? 1.0f : norm01;
    const float s = (sliderPercent > 100.0f) ? 1.0f : (sliderPercent / 100.0f);
    const int raw = static_cast<int>(n * s * static_cast<float>(kHardwareSafetyCap) + 0.5f);
    return ClampSafeByte(raw);
}

enum class TestEffectType : int {
    None = 0,
    BrakeStiffness = 1,
    AbsIntensity = 2,
    ThrottleResistance = 3,
    HillStrain = 4,
    GearShift = 5,
    SurfaceRumble = 6,
    RoadBumps = 7,
    TrailerCoupling = 8,
    EngineHum = 9,
    HighRpmChop = 10,
    StarterCrank = 11,
    CrashImpact = 12,
    LightbarSweep = 13,
    UsbAudioCh34Test = 14,
    Wheelspin = 15,
    AudioSyncPreview = 16,
    ParkBrake = 17,
    Blinker = 18,
    Refuel = 19,
    TwoStagePedals = 20,
    EngineOffBrake = 21,
    LedColorPreview = 22
};

enum class StarterStage : int {
    IdleOff = 0,
    Cranking = 1,
    CatchLurch = 2,
    Running = 3
};

enum class UsbAudioStatus : int {
    DisabledHidMode = 0,
    Active4Ch = 1,
    FallbackStereoOrMissing = 2,
    DeviceMutedOrError = 3
};

struct MotorPulse {
    float left01 = 0.0f;      // 0..1 normalized heavy/low-freq actuator
    float right01 = 0.0f;     // 0..1 normalized crisp/high-freq actuator
    float freqHz = 55.0f;     // fundamental frequency for USB Audio VCM synthesis
};

struct AudioSyncMetrics {
    bool captureReady = false;
    bool ets2ProcessAudioDetected = false;
    float lowBand01 = 0.0f;       // 25..95 Hz (starter, diesel combustion, impacts)
    float midBand01 = 0.0f;       // 95..320 Hz (exhaust load, gravel/grass texture)
    float transient01 = 0.0f;     // sudden onset spike (starter kick, bump, clunk)
    float estFundamentalHz = 50.0f;
};

struct RuntimeSnapshot {
    bool telemetryConnected = false;
    bool controllerConnected = false;
    bool sdkActive = false;
    bool pausedOrBackground = true;

    float speedKmh = 0.0f;
    float speedMs = 0.0f;
    float engineRpm = 0.0f;
    float engineRpmMax = 2400.0f;
    int engineGear = 0;
    int displayedGear = 0;
    float clutchPercent = 0.0f;
    float transmissionWearPercent = 0.0f;
    float airPressurePsi = 0.0f;
    float fuelPercent = 0.0f;
    float brakeTempC = 20.0f;
    float speedLimitKmh = 0.0f;

    bool r1ClutchHeld = false;
    bool parkBrakeActive = false;
    bool cruiseControlActive = false;
    float cruiseControlSpeedKmh = 0.0f;
    bool brakeOverheatActive = false;
    bool refuelingActive = false;
    bool criticalWarningActive = false;
    bool absActive = false;
    bool boggingActive = false;
    bool wheelspinActive = false;
    bool gearGrindingActive = false;
    bool trailerAttached = false;

    StarterStage starterStage = StarterStage::IdleOff;
    std::string activeSurfaceName = "asphalt";

    AudioSyncMetrics audio{};
    UsbAudioStatus usbAudioStatus = UsbAudioStatus::DisabledHidMode;

    TestEffectType activeTest = TestEffectType::None;
    float testRemainingSec = 0.0f;

    uint8_t outLeftRumble = 0;
    uint8_t outRightRumble = 0;
};
