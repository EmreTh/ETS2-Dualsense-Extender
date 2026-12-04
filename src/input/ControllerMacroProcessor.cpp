#include "input/ControllerMacroProcessor.h"

#include <windows.h>
#include <algorithm>
#include <cstdlib>

namespace {
// DirectInput scan codes:
//   Top-row 1..8:     0x02..0x09 (extended = false)
//   Numpad 5 (center): 0x4C      (extended = false, ETS2 lookpos1)
//   Numpad * (right):  0x37      (extended = false, ETS2 lookright)
//   Numpad / (left):   0x35      (extended = true,  ETS2 lookleft -> DIK_DIVIDE = E0 35)
constexpr uint16_t kScanCamBase = 0x01; // + camIndex (1..8) -> 0x02..0x09
constexpr uint16_t kScanNum5 = 0x4C;
constexpr uint16_t kScanNumMultiply = 0x37;
constexpr uint16_t kScanNumSlash = 0x35;
} // namespace

MacroAction ControllerMacroProcessor::MakeCamTap(int camIndex) {
    const int clamped = (camIndex < 1) ? 1 : (camIndex > 8 ? 8 : camIndex);
    return MacroAction{
        MacroAction::Type::KeyTap,
        static_cast<uint16_t>(kScanCamBase + clamped),
        static_cast<uint16_t>('0' + clamped),
        false
    };
}

MacroAction ControllerMacroProcessor::MakeLookKeyEvent(HeldLookKey key, bool down) {
    const MacroAction::Type evType = down ? MacroAction::Type::KeyDown : MacroAction::Type::KeyUp;
    if (key == HeldLookKey::LookRight) {
        return MacroAction{evType, kScanNumMultiply, VK_MULTIPLY, false};
    }
    return MacroAction{evType, kScanNumSlash, VK_DIVIDE, true};
}

void ControllerMacroProcessor::SetHeldLookKey(HeldLookKey targetKey, const ActionCallback& onAction) {
    if (m_heldLookKey == targetKey) return;
    if (m_heldLookKey != HeldLookKey::None && onAction) {
        onAction(MakeLookKeyEvent(m_heldLookKey, false));
    }
    m_heldLookKey = targetKey;
    if (m_heldLookKey != HeldLookKey::None && onAction) {
        onAction(MakeLookKeyEvent(m_heldLookKey, true));
    }
}

void ControllerMacroProcessor::AbortLookAnimation(bool tapCenterIfSafe, const ActionCallback& onAction) {
    const bool wasOffCenter = (m_holdMode != HoldMode::None || m_returningToCenter || m_yawProgressMs != 0);
    SetHeldLookKey(HeldLookKey::None, onAction);
    m_holdMode = HoldMode::None;
    m_returningToCenter = false;
    m_yawProgressMs = 0;
    if (tapCenterIfSafe && wasOffCenter && onAction) {
        onAction(MacroAction{MacroAction::Type::KeyTap, kScanNum5, VK_NUMPAD5, false});
    }
}

void ControllerMacroProcessor::Evaluate(
    const VehicleState& veh,
    const DS5W::DS5InputState& dsIn,
    bool controllerOk,
    const AppSettings& cfg,
    std::chrono::steady_clock::time_point now,
    const ActionCallback& onAction
) {
    int dtMs = 0;
    if (m_hasPrevTick) {
        const auto rawDt = std::chrono::duration_cast<std::chrono::milliseconds>(now - m_prevTick).count();
        dtMs = static_cast<int>(std::clamp<long long>(rawDt, 0, 100));
    }
    m_prevTick = now;
    m_hasPrevTick = true;

    const bool commonOk = cfg.masterEnable && cfg.enableControllerMacros &&
                          controllerOk && veh.connected && veh.ets2InForeground;
    if (!commonOk) {
        // Always release any held look key immediately; only re-center if ETS2 is still active & unpaused
        const bool canCenterSafely = veh.connected && veh.ets2InForeground && !veh.paused;
        AbortLookAnimation(canCenterSafely, onAction);
        m_prevVertCycleDir = 0;
        return;
    }

    const bool l1Held = (dsIn.buttonsA & DS5W_ISTATE_BTN_A_LEFT_BUMPER) != 0;
    const bool r1Held = (dsIn.buttonsA & DS5W_ISTATE_BTN_A_RIGHT_BUMPER) != 0;

    // 1. In ETS2 Pause / Menu screen: release any active camera look key and do NOT inject synthetic clicks/Esc
    //    (ETS2's native ui_joy.selectfcs / ui_joy.back already handles X & O — injecting MouseLeftClick caused double-clicks).
    if (veh.paused) {
        AbortLookAnimation(false, onAction);
        m_prevVertCycleDir = 0;
        return;
    }

    // 2. Driving Mode: L1 + Right Stick smooth head-turn holds & camera cycling (suppressed during R1 clutch shifts)

    // Advance estimated head-yaw progress based on whichever look key was held over the elapsed tick
    if (m_heldLookKey == HeldLookKey::LookRight) {
        m_yawProgressMs = std::min(kRightMirrorTurnMs, m_yawProgressMs + dtMs);
    } else if (m_heldLookKey == HeldLookKey::LookLeft) {
        m_yawProgressMs = std::max(-kLeftLookBackTurnMs, m_yawProgressMs - dtMs);
    }

    if (r1Held) {
        // R1 clutch shift has priority: release any held look key and center view cleanly
        AbortLookAnimation(true, onAction);
        m_prevVertCycleDir = 0;
        return;
    }

    const bool macroLayerActive = l1Held;
    const int rx = static_cast<int>(dsIn.rightStick.x);
    const int ry = static_cast<int>(dsIn.rightStick.y); // + = UP, - = DOWN

    // Determine desired horizontal mirror / look-back hold state with hysteresis
    HoldMode desiredHold = m_holdMode;
    if (!macroLayerActive) {
        desiredHold = HoldMode::None;
    } else if (m_holdMode == HoldMode::RightMirror) {
        if (rx <= -kHoldEnterThreshold && std::abs(rx) >= std::abs(ry)) {
            desiredHold = HoldMode::LeftLookBack;
        } else if (rx < kHoldReleaseThreshold) {
            desiredHold = HoldMode::None;
        }
    } else if (m_holdMode == HoldMode::LeftLookBack) {
        if (rx >= kHoldEnterThreshold && std::abs(rx) >= std::abs(ry)) {
            desiredHold = HoldMode::RightMirror;
        } else if (rx > -kHoldReleaseThreshold) {
            desiredHold = HoldMode::None;
        }
    } else {
        if (std::abs(rx) >= std::abs(ry)) {
            if (rx >= kHoldEnterThreshold) {
                desiredHold = HoldMode::RightMirror;
            } else if (rx <= -kHoldEnterThreshold) {
                desiredHold = HoldMode::LeftLookBack;
            }
        }
    }

    if (desiredHold != m_holdMode) {
        const bool wasHolding = (m_holdMode != HoldMode::None);
        m_holdMode = desiredHold;
        if (m_holdMode != HoldMode::None) {
            m_returningToCenter = false;
            m_prevVertCycleDir = 0;
        } else if (wasHolding) {
            m_returningToCenter = true;
        }
    }

    // Drive smooth animated head rotation toward target (Right Mirror, Left/Back, or Center)
    if (m_holdMode == HoldMode::RightMirror) {
        if (m_yawProgressMs < kRightMirrorTurnMs) {
            SetHeldLookKey(HeldLookKey::LookRight, onAction);
        } else {
            SetHeldLookKey(HeldLookKey::None, onAction);
        }
        return;
    }
    if (m_holdMode == HoldMode::LeftLookBack) {
        if (m_yawProgressMs > -kLeftLookBackTurnMs) {
            SetHeldLookKey(HeldLookKey::LookLeft, onAction);
        } else {
            SetHeldLookKey(HeldLookKey::None, onAction);
        }
        return;
    }

    if (m_returningToCenter) {
        if (m_yawProgressMs > kCenterSnapMarginMs) {
            SetHeldLookKey(HeldLookKey::LookLeft, onAction);
        } else if (m_yawProgressMs < -kCenterSnapMarginMs) {
            SetHeldLookKey(HeldLookKey::LookRight, onAction);
        } else {
            // Smooth glide reached near-center: release held look key and lock exact 0 deg via lookpos1 (Num5)
            SetHeldLookKey(HeldLookKey::None, onAction);
            m_returningToCenter = false;
            m_yawProgressMs = 0;
            if (onAction) {
                onAction(MacroAction{MacroAction::Type::KeyTap, kScanNum5, VK_NUMPAD5, false});
            }
        }
    } else {
        SetHeldLookKey(HeldLookKey::None, onAction);
    }

    if (!macroLayerActive) {
        m_prevVertCycleDir = 0;
        return;
    }

    // B) Vertical flick: Up = Next Camera (1..8), Down = Prev Camera (1..8)
    int vertDir = m_prevVertCycleDir;
    if (std::abs(ry) > std::abs(rx) + 10) {
        if (ry >= kCycleEnterThreshold) {
            vertDir = 1;
        } else if (ry <= -kCycleEnterThreshold) {
            vertDir = -1;
        } else if (std::abs(ry) < kCycleReleaseThreshold) {
            vertDir = 0;
        }
    } else if (std::abs(ry) < kCycleReleaseThreshold) {
        vertDir = 0;
    }

    if (vertDir != 0 && vertDir != m_prevVertCycleDir) {
        if (m_returningToCenter) {
            AbortLookAnimation(false, onAction);
        }
        if (vertDir > 0) {
            m_currentCam = (m_currentCam % 8) + 1;
        } else {
            m_currentCam = (m_currentCam <= 1) ? 8 : (m_currentCam - 1);
        }
        if (onAction) {
            onAction(MakeCamTap(m_currentCam));
        }
    }
    m_prevVertCycleDir = vertDir;
}
