#pragma once

#include <chrono>
#include <DS5State.h>
#include "core/HapticTypes.h"
#include "core/Settings.h"
#include "telemetry/VehicleState.h"
#include "haptics/effects/CabinAuxEffect.h"
#include "haptics/effects/ChassisDriveEffect.h"
#include "haptics/effects/CrashEffect.h"
#include "haptics/effects/LedEffect.h"
#include "haptics/effects/ShiftEffect.h"
#include "haptics/effects/StarterEngineEffect.h"
#include "haptics/effects/SurfaceEffect.h"
#include "haptics/effects/TrailerEffect.h"

class HapticCoordinator {
public:
    // 95ms tap-to-tap period (45ms key-down hold + 50ms clean key-up gap) for multi-step shifting
    static constexpr int kMultiShiftTapIntervalMs = 95;

    struct TickOutput {
        DS5W::DS5OutputState dsOut{};
        MotorPulse mixedPulse{};
        bool wantUsbAudioStream = false;
        RuntimeSnapshot snapshot{};
    };

    void Reset();

    void StartPreview(TestEffectType type, std::chrono::steady_clock::time_point now);
    void StartColorPreview(LedColorRole role, bool solidDragPreview, std::chrono::steady_clock::time_point now);

    TickOutput Step(const VehicleState& veh,
                    const DS5W::DS5InputState& dsIn,
                    bool controllerOk,
                    const AudioSyncMetrics& audio,
                    UsbAudioStatus usbStatus,
                    const AppSettings& cfg,
                    std::chrono::steady_clock::time_point now,
                    const ShiftEffect::KeyTapCallback& onKeyTap = nullptr);

private:
    ShiftEffect m_shift;
    StarterEngineEffect m_starterEngine;
    SurfaceEffect m_surface;
    TrailerEffect m_trailer;
    ChassisDriveEffect m_chassis;
    CabinAuxEffect m_cabinAux;
    CrashEffect m_crash;
    LedEffect m_leds;

    TestEffectType m_activeTest = TestEffectType::None;
    LedColorRole m_previewLedRole = LedColorRole::Tollgate;
    bool m_previewLedSolidOnly = false;
    std::chrono::steady_clock::time_point m_testStart{};
    std::chrono::steady_clock::time_point m_testEnd{};
    std::chrono::steady_clock::time_point m_prevPreviewTick{};

    bool m_leftNeedsRestReset = false;
    bool m_rightNeedsRestReset = false;
    int m_leftRestResetFrames = 0;
    int m_rightRestResetFrames = 0;
    bool m_prevLeftTrigPressed = false;
    bool m_prevRightTrigPressed = false;

    int m_queuedShiftDir = 0; // +1 = up, -1 = down
    int m_queuedShiftRemaining = 0;
    std::chrono::steady_clock::time_point m_nextQueuedShiftTap{};
    bool m_useDisplayedGearWhenZero = true;
    int m_virtualGear = 0;

    bool m_idleSleepInitialized = false;
    bool m_idlePrevParkBrake = false;
    bool m_idlePrevEngineEnabled = false;
    std::chrono::steady_clock::time_point m_idleLastActivity{};
    bool m_idleSleeping = false;
};
