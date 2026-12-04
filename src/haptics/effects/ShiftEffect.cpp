#include "haptics/effects/ShiftEffect.h"
#include "core/MathUtil.h"

#include <algorithm>
#include <cmath>

void ShiftEffect::Reset() {
    m_prevR1Held = false;
    m_r2WaitRelease = false;
    m_l2WaitRelease = false;
    m_r2Armed = false;
    m_l2Armed = false;
    m_pendingTrigger = 0;
    m_pendingStartGear = 0;
    m_pendingStartDisplayedGear = 0;
    m_pendingStartWear = 0.0f;
    m_faultActive = false;
    m_faultEndTime = std::chrono::steady_clock::time_point{};
    m_joltEndTime = std::chrono::steady_clock::time_point{};
    m_upshiftBlockedUntil = std::chrono::steady_clock::time_point{};
}

MotorPulse ShiftEffect::SampleKaThunkJolt(float elapsedMs, float sliderPercent) {
    MotorPulse out{};
    const float s = mathu::Slider01(sliderPercent);
    if (s <= 0.0f || elapsedMs < 0.0f || elapsedMs >= 135.0f) {
        return out;
    }
    const float gain = 0.35f + 0.65f * s;
    if (elapsedMs < 40.0f) {
        // Stage 1 (0..40ms): sharp synchro click on Right motor ("ka-")
        out.left01 = 0.0f;
        out.right01 = mathu::Clamp01(0.78f * gain);
        out.freqHz = 115.0f;
    } else if (elapsedMs < 60.0f) {
        // 20ms silent mechanical separation
        out.left01 = 0.0f;
        out.right01 = 0.0f;
    } else {
        // Stage 2 (60..135ms): deep dog-clutch bass thud on Left motor ("-thunk!")
        const float u = (elapsedMs - 60.0f) / 75.0f;
        const float env = (u < 0.70f) ? 1.0f : (1.0f - (u - 0.70f) / 0.30f);
        out.left01 = mathu::Clamp01(0.95f * gain * env);
        out.right01 = mathu::Clamp01(0.18f * gain * env);
        out.freqHz = 42.0f;
    }
    return out;
}

ShiftEffect::Result ShiftEffect::Evaluate(const VehicleState& veh,
                                          const DS5W::DS5InputState& dsIn,
                                          bool controllerOk,
                                          const AppSettings& cfg,
                                          bool interactiveTestMode,
                                          std::chrono::steady_clock::time_point now,
                                          const KeyTapCallback& onKeyTap) {
    Result res{};
    res.leftTrigger.effectType = DS5W::TriggerEffectType::Off;
    res.rightTrigger.effectType = DS5W::TriggerEffectType::Off;

    const bool shiftEnabled = interactiveTestMode || (cfg.masterEnable && cfg.enableShift && veh.ActiveForHaptics());
    const bool r1Held = controllerOk && ((dsIn.buttonsA & DS5W_ISTATE_BTN_A_RIGHT_BUMPER) != 0);
    const bool l1Held = controllerOk && ((dsIn.buttonsA & DS5W_ISTATE_BTN_A_LEFT_BUMPER) != 0);

    if (!shiftEnabled) {
        Reset();
        return res;
    }

    const float s = mathu::Slider01(cfg.shiftIntensity);
    const float transDamage = veh.connected ? std::clamp(veh.wearTransmission / 0.55f, 0.0f, 1.0f) : 0.0f;
    const uint8_t wallStartZone = 2;
    const uint8_t wallEndZone = (transDamage >= 0.35f) ? 5 : 4;
    uint8_t breakThreshold = 102;
    if (transDamage >= 0.65f) breakThreshold = 166;
    else if (transDamage >= 0.35f) breakThreshold = 148;
    else if (transDamage >= 0.10f) breakThreshold = 128;

    auto startCleanJolt = [&]() {
        m_faultActive = false;
        m_joltStartTime = now;
        m_joltEndTime = now + std::chrono::milliseconds(135);
    };

    if (r1Held) {
        res.r1ClutchOverride = true;

        if (!m_prevR1Held) {
            m_r2WaitRelease = (dsIn.rightTrigger >= 40);
            m_l2WaitRelease = (dsIn.leftTrigger >= 40);
            m_r2Armed = !m_r2WaitRelease;
            m_l2Armed = !m_l2WaitRelease;
        }

        // Re-arm triggers when released below 45/255
        if (dsIn.rightTrigger < 45) {
            m_r2WaitRelease = false;
            m_r2Armed = true;
            if (m_pendingTrigger == 2) {
                m_pendingTrigger = 0;
                m_faultActive = false;
            }
        }
        if (dsIn.leftTrigger < 45) {
            m_l2WaitRelease = false;
            m_l2Armed = true;
            if (m_pendingTrigger == 1) {
                m_pendingTrigger = 0;
                m_faultActive = false;
            }
        }

        const bool allowLiveShift = !interactiveTestMode && veh.ActiveForHaptics();

        // Check R2 (Gear Up) break past shotgun wall (subject to post-downshift reflex lockout)
        if (!m_r2WaitRelease && m_r2Armed && dsIn.rightTrigger >= breakThreshold) {
            if (allowLiveShift && now < m_upshiftBlockedUntil) {
                // Ignore accidental reflexive R2 squeeze right after downshifting until released < 40
                m_r2Armed = false;
                m_r2WaitRelease = true;
            } else {
                m_r2Armed = false;
                startCleanJolt();
                if (allowLiveShift) {
                    res.didUpshift = true;
                    res.l1SingleOverride = cfg.enableL1SingleStep && l1Held;
                    m_pendingTrigger = 2;
                    m_pendingStartGear = veh.gear;
                    m_pendingStartDisplayedGear = veh.displayedGear;
                    m_pendingStartWear = veh.wearTransmission;
                    m_pendingStartTime = now;
                    if (onKeyTap) {
                        onKeyTap(2, cfg.shiftUpKey);
                    }
                }
            }
        }

        // Check L2 (Gear Down) break past shotgun wall (0 cooldown; arms asymmetric upshift lockout)
        if (!m_l2WaitRelease && m_l2Armed && dsIn.leftTrigger >= breakThreshold) {
            m_l2Armed = false;
            startCleanJolt();
            if (allowLiveShift) {
                res.didDownshift = true;
                res.l1SingleOverride = cfg.enableL1SingleStep && l1Held;
                m_upshiftBlockedUntil = now + std::chrono::milliseconds(650);
                m_pendingTrigger = 1;
                m_pendingStartGear = veh.gear;
                m_pendingStartDisplayedGear = veh.displayedGear;
                m_pendingStartWear = veh.wearTransmission;
                m_pendingStartTime = now;
                if (onKeyTap) {
                    onKeyTap(1, cfg.shiftDownKey);
                }
            }
        }

        // Evaluate whether a live shift encountered a GENUINE mechanical transmission fault.
        // Normal shifts NEVER enter fault mode even if ETS2 takes >280ms or is already at top/bottom gear!
        if (m_pendingTrigger != 0 && allowLiveShift) {
            const float pendingMs = std::chrono::duration<float, std::milli>(now - m_pendingStartTime).count();
            const bool syncedDashboard = (m_pendingStartDisplayedGear == m_pendingStartGear);
            const bool intentionalNeutral =
                (veh.gear == 0) &&
                ((m_pendingTrigger == 2 && m_pendingStartGear < 0) ||
                 (m_pendingTrigger == 1 && m_pendingStartGear >= 0));
            const bool autoClutchTransition =
                (veh.gear == 0) && (veh.displayedGear != 0) &&
                ((veh.displayedGear != m_pendingStartDisplayedGear) ||
                 (syncedDashboard && pendingMs < 240.0f));
            const bool missedIntoNeutral =
                (veh.gear == 0) && (m_pendingStartGear != 0) &&
                !intentionalNeutral && !autoClutchTransition;
            const bool gearChangedCleanly =
                ((veh.gear != m_pendingStartGear) && !missedIntoNeutral) || autoClutchTransition;

            const bool wearSpiked = (veh.wearTransmission - m_pendingStartWear) >= 0.0004f;
            const bool atBoundaryGear =
                (m_pendingTrigger == 2 && m_pendingStartGear >= veh.forwardGearCount) ||
                (m_pendingTrigger == 1 && m_pendingStartGear <= -veh.reverseGearCount);
            const bool severelyDamagedJam =
                (veh.wearTransmission >= 0.45f) && !atBoundaryGear &&
                (veh.gear == m_pendingStartGear) && (pendingMs >= 240.0f && pendingMs <= 540.0f);

            if (gearChangedCleanly) {
                m_pendingTrigger = 0;
                m_faultActive = false;
            } else if (!m_faultActive && (missedIntoNeutral || wearSpiked || severelyDamagedJam)) {
                m_faultActive = true;
                m_faultEndTime = now + std::chrono::milliseconds(300);
            }

            if (m_faultActive && now >= m_faultEndTime) {
                m_faultActive = false;
                m_pendingTrigger = 0;
            } else if (!m_faultActive && pendingMs > 550.0f) {
                m_pendingTrigger = 0;
            }
        }

        // Apply Weapon (SectionResitance) strictly to armed triggers
        if (s > 0.0f) {
            const float baseMin = 128.0f + 54.0f * transDamage;
            const uint8_t snapForce = ClampSafeByte(static_cast<int>(
                std::lround(baseMin + s * (static_cast<float>(kHardwareSafetyCap) - baseMin))));
            if (snapForce > 0) {
                DS5W::TriggerEffect weapon{};
                weapon.effectType = DS5W::TriggerEffectType::SectionResitance;
                weapon.Section.startPosition = wallStartZone;
                weapon.Section.endPosition = wallEndZone;
                weapon.Section.force = snapForce;

                if (!m_r2WaitRelease && m_r2Armed) {
                    res.rightTrigger = weapon;
                }
                if (!m_l2WaitRelease && m_l2Armed) {
                    res.leftTrigger = weapon;
                }
            }
        }

        // Apply short EffectEx grind ONLY during an active mechanical fault (max 300ms)
        if (m_faultActive && now < m_faultEndTime && m_pendingTrigger != 0 && s > 0.0f) {
            res.grindingFault = true;
            const uint8_t vibForce = ClampSafeByte(static_cast<int>(
                std::lround((145.0f + 60.0f * transDamage) * (0.45f + 0.55f * s))));
            DS5W::TriggerEffect vib{};
            vib.effectType = DS5W::TriggerEffectType::EffectEx;
            vib.EffectEx.startPosition = 1;
            vib.EffectEx.keepEffect = true;
            vib.EffectEx.beginForce = vibForce;
            vib.EffectEx.middleForce = vibForce;
            vib.EffectEx.endForce = vibForce;
            vib.EffectEx.frequency = 24;

            if (m_pendingTrigger == 2) res.rightTrigger = vib;
            else res.leftTrigger = vib;

            const float elapsedSec = std::chrono::duration<float>(now - m_pendingStartTime).count();
            const float teeth = (std::fmod(elapsedSec * 26.0f, 1.0f) < 0.55f) ? 1.0f : 0.25f;
            res.bodyPulse.left01 = 0.52f * s * teeth;
            res.bodyPulse.right01 = 0.62f * s * teeth;
            res.bodyPulse.freqHz = 95.0f;
        }
    } else {
        // R1 released -> immediately clear any pending trigger state or fault vibration
        m_r2WaitRelease = false;
        m_l2WaitRelease = false;
        m_r2Armed = false;
        m_l2Armed = false;
        m_pendingTrigger = 0;
        m_faultActive = false;
    }

    m_prevR1Held = r1Held;

    // Allow the 135ms two-stage "ka-thunk" body jolt to complete cleanly even if R1 is released right after shifting
    if (!res.grindingFault && now < m_joltEndTime) {
        const float elapsedMs = std::chrono::duration<float, std::milli>(now - m_joltStartTime).count();
        res.bodyPulse = SampleKaThunkJolt(elapsedMs, cfg.shiftIntensity);
    }

    return res;
}
