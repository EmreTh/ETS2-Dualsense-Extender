#pragma once

#include <chrono>
#include <cstdint>
#include <functional>
#include <DS5State.h>
#include "core/Settings.h"
#include "telemetry/VehicleState.h"

struct MacroAction {
    enum class Type {
        KeyTap,
        KeyDown,
        KeyUp
    };
    Type type = Type::KeyTap;
    uint16_t scanCode = 0;
    uint16_t vkFallback = 0;
    bool extendedKey = false;
};

// Evaluates L1 + Right Stick smooth animated mirror/look-back head turns & camera cycling while driving.
// ETS2's native ui_joy layer handles Pause/Menu X (Select) and O (Back) cleanly without duplicate clicks.
class ControllerMacroProcessor {
public:
    enum class HoldMode {
        None = 0,
        RightMirror = 1,
        LeftLookBack = 2
    };

    static constexpr int kHoldEnterThreshold = 72;   // ~56% horizontal RStick deflection
    static constexpr int kHoldReleaseThreshold = 35; // ~27% spring-back deadzone (tolerant of R3 zoom clicks)
    static constexpr int kCycleEnterThreshold = 76;  // ~60% vertical RStick flick
    static constexpr int kCycleReleaseThreshold = 42;

    // Tuned for controls.sii `constant c_krspeed 6.800000` rad/s (~390 deg/s):
    //   Right Mirror: 175ms (~68 deg right)  — crisp animated glance right onto side mirror
    //   Left/Back:    385ms (~150 deg left)  — crisp animated head turn & window lean-out looking back
    static constexpr int kRightMirrorTurnMs = 175;
    static constexpr int kLeftLookBackTurnMs = 385;
    static constexpr int kCenterSnapMarginMs = 24;

    using ActionCallback = std::function<void(const MacroAction&)>;

    void Evaluate(
        const VehicleState& veh,
        const DS5W::DS5InputState& dsIn,
        bool controllerOk,
        const AppSettings& cfg,
        std::chrono::steady_clock::time_point now,
        const ActionCallback& onAction
    );

    HoldMode ActiveHold() const { return m_holdMode; }
    bool IsReturningToCenter() const { return m_returningToCenter; }
    int CurrentCamera() const { return m_currentCam; }

private:
    enum class HeldLookKey {
        None = 0,
        LookRight = 1,
        LookLeft = 2
    };

    static MacroAction MakeCamTap(int camIndex);
    static MacroAction MakeLookKeyEvent(HeldLookKey key, bool down);
    void SetHeldLookKey(HeldLookKey targetKey, const ActionCallback& onAction);
    void AbortLookAnimation(bool tapCenterIfSafe, const ActionCallback& onAction);

    HoldMode m_holdMode = HoldMode::None;
    HeldLookKey m_heldLookKey = HeldLookKey::None;
    bool m_returningToCenter = false;
    int m_yawProgressMs = 0; // signed head-turn progress in ms: +right, -left, 0=center
    bool m_hasPrevTick = false;
    std::chrono::steady_clock::time_point m_prevTick{};

    int m_currentCam = 1;       // 1..8 camera slots (1 = Cockpit interior)
    int m_prevVertCycleDir = 0; // -1 = Down (prev), 0 = Center, +1 = Up (next)
};
