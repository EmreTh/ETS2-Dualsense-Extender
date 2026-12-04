#include "haptics/HapticCoordinator.h"
#include "core/AppLogger.h"
#include "hal/DualSenseDevice.h"
#include "core/MathUtil.h"

#include <algorithm>
#include <cmath>

void HapticCoordinator::Reset() {
    m_shift.Reset();
    m_starterEngine.Reset();
    m_surface.Reset();
    m_trailer.Reset();
    m_chassis.Reset();
    m_cabinAux.Reset();
    m_crash.Reset();
    m_leds.Reset();
    m_activeTest = TestEffectType::None;
    m_previewLedRole = LedColorRole::Tollgate;
    m_previewLedSolidOnly = false;
    m_leftNeedsRestReset = false;
    m_rightNeedsRestReset = false;
    m_leftRestResetFrames = 0;
    m_rightRestResetFrames = 0;
    m_prevLeftTrigPressed = false;
    m_prevRightTrigPressed = false;
    m_queuedShiftDir = 0;
    m_queuedShiftRemaining = 0;
    m_nextQueuedShiftTap = std::chrono::steady_clock::time_point{};
    m_useDisplayedGearWhenZero = true;
    m_virtualGear = 0;
    m_idleSleepInitialized = false;
    m_idlePrevParkBrake = false;
    m_idlePrevEngineEnabled = false;
    m_idleLastActivity = std::chrono::steady_clock::time_point{};
    m_idleSleeping = false;
}

void HapticCoordinator::StartPreview(TestEffectType type, std::chrono::steady_clock::time_point now) {
    m_activeTest = type;
    m_testStart = now;
    auto dur = std::chrono::milliseconds(3000);
    if (type == TestEffectType::GearShift || type == TestEffectType::TwoStagePedals) {
        dur = std::chrono::milliseconds(10000);
    } else if (type == TestEffectType::BrakeStiffness || type == TestEffectType::EngineOffBrake ||
               type == TestEffectType::ThrottleResistance) {
        dur = std::chrono::milliseconds(5000);
    } else if (type == TestEffectType::CrashImpact) {
        dur = std::chrono::milliseconds(140);
    } else if (type == TestEffectType::UsbAudioCh34Test) {
        dur = std::chrono::milliseconds(2000);
    } else if (type == TestEffectType::ParkBrake || type == TestEffectType::Blinker) {
        dur = std::chrono::milliseconds(2400);
    } else if (type == TestEffectType::Refuel) {
        dur = std::chrono::milliseconds(3200);
    } else if (type == TestEffectType::LightbarSweep) {
        dur = std::chrono::milliseconds(4300);
    } else if (type == TestEffectType::LedColorPreview) {
        dur = std::chrono::milliseconds(2600);
    }
    m_testEnd = now + dur;
}

void HapticCoordinator::StartColorPreview(LedColorRole role,
                                          bool solidDragPreview,
                                          std::chrono::steady_clock::time_point now) {
    m_previewLedRole = role;
    m_previewLedSolidOnly = solidDragPreview;
    m_activeTest = TestEffectType::LedColorPreview;
    m_testStart = now;
    m_testEnd = now + std::chrono::milliseconds(solidDragPreview ? 1500 : 2800);
}

HapticCoordinator::TickOutput HapticCoordinator::Step(const VehicleState& veh,
                                                      const DS5W::DS5InputState& dsIn,
                                                      bool controllerOk,
                                                      const AudioSyncMetrics& audio,
                                                      UsbAudioStatus usbStatus,
                                                      const AppSettings& cfg,
                                                      std::chrono::steady_clock::time_point now,
                                                      const ShiftEffect::KeyTapCallback& onKeyTap) {
    TickOutput out{};
    out.dsOut = DualSenseDevice::MakeNeutralOutput();

    // 1. Check active preview timer (cancel immediately if Master switch is turned OFF)
    TestEffectType curTest = TestEffectType::None;
    float testElapsedSec = 0.0f;
    float testRemainSec = 0.0f;
    if (!cfg.masterEnable) {
        m_activeTest = TestEffectType::None;
        m_previewLedRole = LedColorRole::Tollgate;
        m_previewLedSolidOnly = false;
    } else if (m_activeTest != TestEffectType::None) {
        if (now < m_testEnd) {
            curTest = m_activeTest;
            testElapsedSec = std::chrono::duration<float>(now - m_testStart).count();
            testRemainSec = std::chrono::duration<float>(m_testEnd - now).count();
        } else {
            m_activeTest = TestEffectType::None;
    m_previewLedRole = LedColorRole::Tollgate;
    m_previewLedSolidOnly = false;
        }
    }

    float dtPreview = 0.016f;
    if (m_prevPreviewTick.time_since_epoch().count() > 0) {
        dtPreview = std::clamp(std::chrono::duration<float>(now - m_prevPreviewTick).count(), 0.004f, 0.050f);
    }
    m_prevPreviewTick = now;

    // Populate base snapshot
    RuntimeSnapshot& snap = out.snapshot;
    snap.telemetryConnected = veh.connected;
    snap.controllerConnected = controllerOk;
    snap.sdkActive = veh.connected && veh.sdkActive;
    snap.pausedOrBackground = !veh.ActiveForHaptics();
    snap.speedMs = veh.speedMs;
    snap.speedKmh = veh.speedKmh;
    snap.engineRpm = veh.rpm;
    snap.engineRpmMax = veh.rpmMax;
    snap.engineGear = veh.gear;
    snap.displayedGear = veh.displayedGear;
    snap.clutchPercent = veh.gameClutch * 100.0f;
    snap.transmissionWearPercent = veh.wearTransmission * 100.0f;
    snap.airPressurePsi = veh.airPressurePsi;
    snap.fuelPercent = veh.fuelRatio * 100.0f;
    snap.brakeTempC = veh.brakeTemperatureC;
    snap.speedLimitKmh = veh.speedLimitKmh;
    snap.r1ClutchHeld = controllerOk && ((dsIn.buttonsA & DS5W_ISTATE_BTN_A_RIGHT_BUMPER) != 0);
    snap.parkBrakeActive = veh.parkBrake;
    snap.cruiseControlActive = veh.cruiseControl;
    snap.cruiseControlSpeedKmh = veh.cruiseControlSpeedKmh;
    snap.criticalWarningActive = LedEffect::IsCriticalWarning(veh);
    snap.trailerAttached = veh.trailerAttached;
    snap.audio = audio;
    snap.usbAudioStatus = usbStatus;
    snap.activeTest = curTest;
    snap.testRemainingSec = testRemainSec;

    //=========================================================================
    // BRANCH A: UI "Try" Preview Mode
    //=========================================================================
    if (curTest != TestEffectType::None) {
        const float bright = mathu::Slider01(cfg.lightbarBrightness);
        out.dsOut.lightbar.r = 0;
        out.dsOut.lightbar.g = static_cast<uint8_t>(90.0f * bright);
        out.dsOut.lightbar.b = static_cast<uint8_t>(200.0f * bright);

        switch (curTest) {
            case TestEffectType::BrakeStiffness: {
                out.dsOut.leftTriggerEffect = ChassisDriveEffect::PreviewBrakeStiffness(
                    cfg.brakeStiffness, cfg.twoStageStiffness, cfg.twoStageSplitPct, cfg.enableTwoStagePedals);
                break;
            }
            case TestEffectType::EngineOffBrake:
                out.dsOut.leftTriggerEffect = ChassisDriveEffect::PreviewEngineOffBrake(cfg.engineOffBrakeStiffness);
                break;
            case TestEffectType::AbsIntensity:
                out.dsOut.leftTriggerEffect = ChassisDriveEffect::PreviewAbs(cfg.absIntensity);
                break;
            case TestEffectType::ParkBrake: {
                const auto pb = CabinAuxEffect::EvaluateParkBrakePreview(testElapsedSec, cfg.parkBrakeIntensity);
                out.dsOut.leftTriggerEffect = pb.leftTrigger;
                out.dsOut.rightTriggerEffect = pb.rightTrigger;
                out.mixedPulse = pb.bodyPulse;
                break;
            }
            case TestEffectType::Blinker: {
                const auto bl = CabinAuxEffect::EvaluateBlinkerPreview(testElapsedSec, cfg.blinkerIntensity);
                out.mixedPulse = bl.bodyPulse;
                if (bl.highlightAmberLed && cfg.enableLeds) {
                    out.dsOut.lightbar.r = static_cast<uint8_t>(cfg.ledColors.blinker.r * bright);
                    out.dsOut.lightbar.g = static_cast<uint8_t>(cfg.ledColors.blinker.g * bright);
                    out.dsOut.lightbar.b = static_cast<uint8_t>(cfg.ledColors.blinker.b * bright);
                }
                break;
            }
            case TestEffectType::Refuel: {
                const auto rf = CabinAuxEffect::EvaluateRefuelPreview(testElapsedSec, cfg.refuelIntensity);
                out.mixedPulse = rf.bodyPulse;
                if (cfg.enableLeds) {
                    const float pulse = 0.55f + 0.45f * std::sin(testElapsedSec * 5.2f);
                    out.dsOut.lightbar.r = static_cast<uint8_t>(cfg.ledColors.refuel.r * pulse * bright);
                    out.dsOut.lightbar.g = static_cast<uint8_t>(cfg.ledColors.refuel.g * pulse * bright);
                    out.dsOut.lightbar.b = static_cast<uint8_t>(cfg.ledColors.refuel.b * pulse * bright);
                }
                if (rf.simulatedFuelRatio >= 0.0f) {
                    uint8_t mask = DS5W_OSTATE_PLAYER_LED_LEFT;
                    if (rf.simulatedFuelRatio >= 0.30f) mask |= DS5W_OSTATE_PLAYER_LED_MIDDLE_LEFT;
                    if (rf.simulatedFuelRatio >= 0.50f) mask |= DS5W_OSTATE_PLAYER_LED_MIDDLE;
                    if (rf.simulatedFuelRatio >= 0.70f) mask |= DS5W_OSTATE_PLAYER_LED_MIDDLE_RIGHT;
                    if (rf.simulatedFuelRatio >= 0.85f) mask |= DS5W_OSTATE_PLAYER_LED_RIGHT;
                    out.dsOut.playerLeds.bitmask = mask;
                }
                break;
            }
            case TestEffectType::ThrottleResistance: {
                out.dsOut.rightTriggerEffect = ChassisDriveEffect::PreviewThrottle(
                    cfg.throttleResistance, cfg.twoStageStiffness, cfg.twoStageSplitPct, cfg.enableTwoStagePedals);
                break;
            }
            case TestEffectType::TwoStagePedals: {
                const auto two = ChassisDriveEffect::EvaluateTwoStagePreview(cfg);
                out.dsOut.leftTriggerEffect = two.leftTrigger;
                out.dsOut.rightTriggerEffect = two.rightTrigger;
                break;
            }
            case TestEffectType::HillStrain:
                out.dsOut.rightTriggerEffect = ChassisDriveEffect::PreviewHillStrain(cfg.hillStrainIntensity);
                break;
            case TestEffectType::Wheelspin:
                out.dsOut.rightTriggerEffect = ChassisDriveEffect::PreviewWheelspin(cfg.wheelspinIntensity);
                break;
            case TestEffectType::GearShift: {
                const auto shiftRes = m_shift.Evaluate(veh, dsIn, controllerOk, cfg, true, now, nullptr);
                out.dsOut.leftTriggerEffect = shiftRes.leftTrigger;
                out.dsOut.rightTriggerEffect = shiftRes.rightTrigger;
                out.mixedPulse = shiftRes.bodyPulse;
                break;
            }
            case TestEffectType::SurfaceRumble:
                out.mixedPulse = m_surface.EvaluateSurfacePreview(testElapsedSec, cfg.surfaceIntensity, now);
                break;
            case TestEffectType::RoadBumps:
                out.mixedPulse = SurfaceEffect::EvaluateRoadBumpPreview(testElapsedSec, cfg.roadBumpIntensity);
                break;
            case TestEffectType::TrailerCoupling:
                out.mixedPulse = TrailerEffect::EvaluatePreview(testElapsedSec, cfg.trailerIntensity);
                break;
            case TestEffectType::EngineHum:
                out.mixedPulse = m_starterEngine.EvaluateEnginePreview(testElapsedSec, cfg, dtPreview);
                break;
            case TestEffectType::AudioSyncPreview:
                out.mixedPulse = m_starterEngine.EvaluateAudioSyncPreview(testElapsedSec, cfg, dtPreview);
                break;
            case TestEffectType::HighRpmChop: {
                const auto hi = StarterEngineEffect::EvaluateHighRpmPreview(testElapsedSec, cfg.highRpmIntensity);
                out.dsOut.rightTriggerEffect = hi.rightTriggerHighRpm;
                out.mixedPulse = hi.bodyPulse;
                break;
            }
            case TestEffectType::StarterCrank:
                out.mixedPulse = StarterEngineEffect::EvaluateStarterPreview(testElapsedSec, cfg.starterIntensity);
                break;
            case TestEffectType::CrashImpact:
                out.mixedPulse = CrashEffect::EvaluatePreview(cfg.crashIntensity);
                break;
            case TestEffectType::LightbarSweep:
                LedEffect::ApplyPreview(testElapsedSec, cfg, out.dsOut);
                break;
            case TestEffectType::LedColorPreview:
                LedEffect::ApplyRolePreview(m_previewLedRole, testElapsedSec, m_previewLedSolidOnly, cfg, out.dsOut);
                break;
            case TestEffectType::UsbAudioCh34Test: {
                out.wantUsbAudioStream = true;
                const float env = 0.70f + 0.30f * std::sin(testElapsedSec * 9.0f);
                out.mixedPulse.left01 = 0.75f * env;
                out.mixedPulse.right01 = 0.75f * env;
                out.mixedPulse.freqHz = 55.0f + 35.0f * (testElapsedSec / 2.0f);
                break;
            }
            default:
                break;
        }
    }
    //=========================================================================
    // BRANCH B: Live Gameplay
    //=========================================================================
    else {
        // Resolve effective sequential gear even when ETS2's auto-clutch temporarily sets raw.truck_i.gear == 0
        if (veh.gear != 0) {
            m_useDisplayedGearWhenZero = (veh.displayedGear == veh.gear);
        }
        const int effectiveGear = (veh.gear != 0)
                                      ? veh.gear
                                      : (m_useDisplayedGearWhenZero ? veh.displayedGear : 0);
        if (effectiveGear != 0) {
            m_virtualGear = effectiveGear;
        } else if (veh.parkBrake && veh.speedKmh < 1.0f && m_queuedShiftRemaining == 0) {
            m_virtualGear = 0;
        }

        // 2. Evaluate R1 + R2/L2 Shift Effect
        const int preShiftGear = (effectiveGear != 0) ? effectiveGear : m_virtualGear;
        const auto shiftRes = m_shift.Evaluate(veh, dsIn, controllerOk, cfg, false, now, onKeyTap);
        snap.gearGrindingActive = shiftRes.grindingFault;

        // 2b. Symmetrical micro-spaced multi-gear shift sequencer (1 / 2 / 3 gears up or down, L1 => +/-1 override)
        if (shiftRes.didUpshift) {
            const int configuredSteps = shiftRes.l1SingleOverride ? 1 : std::clamp(cfg.shiftUpSteps, 1, 3);
            int totalTaps = 1;
            const int maxFwd = std::max(1, veh.forwardGearCount);
            if (preShiftGear >= 0) {
                const int headroom = std::max(1, maxFwd - preShiftGear);
                totalTaps = std::clamp(configuredSteps, 1, headroom);
                m_virtualGear = std::min(maxFwd, preShiftGear + totalTaps);
            } else {
                m_virtualGear = 0;
            }
            m_queuedShiftDir = (totalTaps > 1) ? +1 : 0;
            m_queuedShiftRemaining = totalTaps - 1;
            m_nextQueuedShiftTap = now + std::chrono::milliseconds(kMultiShiftTapIntervalMs);
            AppLogger::Write("SHIFT", "Upshift start: gear=%d eff=%d stepsCfg=%d l1Single=%d totalTaps=%d",
                             veh.gear, preShiftGear, cfg.shiftUpSteps, shiftRes.l1SingleOverride ? 1 : 0, totalTaps);
        } else if (shiftRes.didDownshift) {
            const int configuredSteps = shiftRes.l1SingleOverride ? 1 : std::clamp(cfg.shiftUpSteps, 1, 3);
            int totalTaps = 1;
            if (preShiftGear > 0) {
                // Clamp forward downshift to N (0) max so multi-step downshifts never overshoot into Reverse
                totalTaps = std::clamp(configuredSteps, 1, preShiftGear);
                m_virtualGear = std::max(0, preShiftGear - totalTaps);
            } else {
                m_virtualGear = -1;
            }
            m_queuedShiftDir = (totalTaps > 1) ? -1 : 0;
            m_queuedShiftRemaining = totalTaps - 1;
            m_nextQueuedShiftTap = now + std::chrono::milliseconds(kMultiShiftTapIntervalMs);
            AppLogger::Write("SHIFT", "Downshift start: gear=%d eff=%d stepsCfg=%d l1Single=%d totalTaps=%d",
                             veh.gear, preShiftGear, cfg.shiftUpSteps, shiftRes.l1SingleOverride ? 1 : 0, totalTaps);
        }

        if (cfg.masterEnable && veh.ActiveForHaptics() && m_queuedShiftRemaining > 0 && now >= m_nextQueuedShiftTap) {
            const bool upBoundaryReached = (m_queuedShiftDir > 0) && (effectiveGear >= veh.forwardGearCount);
            // Note: ETS2 temporarily sets raw.truck_i.gear == 0 during auto-clutch synchro transitions;
            // totalTaps was already clamped to preShiftGear at shift start, so only abort if actually in Reverse (< 0).
            const bool downBoundaryReached = (m_queuedShiftDir < 0) && (effectiveGear < 0);
            if (upBoundaryReached || downBoundaryReached || m_queuedShiftDir == 0) {
                m_queuedShiftRemaining = 0;
                m_queuedShiftDir = 0;
            } else {
                if (onKeyTap) {
                    onKeyTap((m_queuedShiftDir > 0) ? 2 : 1,
                             (m_queuedShiftDir > 0) ? cfg.shiftUpKey : cfg.shiftDownKey);
                }
                --m_queuedShiftRemaining;
                if (m_queuedShiftRemaining <= 0) {
                    m_queuedShiftDir = 0;
                } else {
                    m_nextQueuedShiftTap = now + std::chrono::milliseconds(kMultiShiftTapIntervalMs);
                }
            }
        } else if (!cfg.masterEnable || !veh.ActiveForHaptics()) {
            m_queuedShiftRemaining = 0;
            m_queuedShiftDir = 0;
        }

        // 3. Evaluate Starter & Running Engine + High RPM Chop (with L1 + O direct manual starter detection)
        const bool manualStarterHeld = controllerOk &&
                                       ((dsIn.buttonsA & DS5W_ISTATE_BTN_A_LEFT_BUMPER) != 0) &&
                                       ((dsIn.buttonsA & DS5W_ISTATE_BTN_A_RIGHT_BUMPER) == 0) &&
                                       ((dsIn.buttonsAndDpad & DS5W_ISTATE_BTX_CIRCLE) != 0);
        const auto engRes = m_starterEngine.Evaluate(veh, audio, cfg, now, manualStarterHeld);
        snap.starterStage = engRes.stage;

        // 4. Evaluate Surface (Grass/Gravel/Rumble Strip) + Road Bumps
        const MotorPulse surfPulse = m_surface.Evaluate(veh, cfg, now);
        snap.activeSurfaceName = m_surface.LastDetectedSurface();

        // 5. Evaluate Fifth-Wheel Trailer Attach & Detach
        const MotorPulse trailerPulse = m_trailer.Evaluate(veh, cfg, now);

        // 6. Evaluate Single-Shot Crash Impact & Tip-Over Mute State
        const MotorPulse crashPulse = m_crash.Evaluate(veh, cfg, now);

        // 7. Evaluate L2 Brake/ABS/Temp & R2 Throttle/Hill-Strain/Wheelspin + Cabin Aux (ParkBrake/Blinker/Refuel)
        const auto chassisRes = m_chassis.Evaluate(veh, cfg, now);
        const auto cabinRes = m_cabinAux.Evaluate(veh, cfg, now);
        snap.brakeOverheatActive = chassisRes.brakeOverheatActive;
        snap.refuelingActive = cabinRes.refuelingActive || veh.refueling;
        snap.absActive = !shiftRes.r1ClutchOverride && !cabinRes.parkHoldActive && chassisRes.absActive;
        snap.boggingActive = !shiftRes.r1ClutchOverride && !cabinRes.parkHoldActive && chassisRes.boggingActive;
        snap.wheelspinActive = !shiftRes.r1ClutchOverride && !cabinRes.parkHoldActive && chassisRes.wheelspinActive;

        // 1. LEDs (evaluated after CabinAux so active refueling flow is reflected on the lightbar)
        VehicleState ledVeh = veh;
        if (cabinRes.refuelingActive) {
            ledVeh.refueling = true;
        }
        m_leds.Apply(ledVeh, cfg, now, out.dsOut);

        if (shiftRes.r1ClutchOverride) {
            out.dsOut.leftTriggerEffect = shiftRes.leftTrigger;
            out.dsOut.rightTriggerEffect = shiftRes.rightTrigger;
        } else if (cabinRes.parkHoldActive) {
            out.dsOut.leftTriggerEffect = cabinRes.leftTrigger;
            out.dsOut.rightTriggerEffect = cabinRes.rightTrigger;
        } else {
            out.dsOut.leftTriggerEffect = chassisRes.leftTrigger;
            out.dsOut.rightTriggerEffect = engRes.highRpmTriggerActive
                                               ? engRes.rightTriggerHighRpm
                                               : chassisRes.rightTrigger;
        }

        // 8. Haptic Mixer with Transient Ducking:
        //    When a discrete mechanical impact (shift jolt, trailer lock/unlock, surface bump, crash, cabin cue) fires,
        //    background running engine vibration ducks down so transients feel crisp instead of muddy.
        const float transientPeak = std::max({
            shiftRes.bodyPulse.left01, shiftRes.bodyPulse.right01,
            trailerPulse.left01, trailerPulse.right01,
            surfPulse.left01, surfPulse.right01,
            crashPulse.left01, crashPulse.right01,
            cabinRes.bodyPulse.left01, cabinRes.bodyPulse.right01
        });
        const float engineDuck = (engRes.stage == StarterStage::Running)
                                     ? std::clamp(1.0f - transientPeak * 1.15f, 0.0f, 1.0f)
                                     : 1.0f;

        out.mixedPulse.left01 = std::max({
            engRes.bodyPulse.left01 * engineDuck,
            surfPulse.left01,
            trailerPulse.left01,
            shiftRes.bodyPulse.left01,
            crashPulse.left01,
            cabinRes.bodyPulse.left01
        });
        out.mixedPulse.right01 = std::max({
            engRes.bodyPulse.right01 * engineDuck,
            surfPulse.right01,
            trailerPulse.right01,
            shiftRes.bodyPulse.right01,
            crashPulse.right01,
            cabinRes.bodyPulse.right01
        });

        // Select fundamental frequency from whichever source dominates the current frame
        float bestAmp = std::max(engRes.bodyPulse.left01, engRes.bodyPulse.right01) * engineDuck;
        float bestHz = engRes.bodyPulse.freqHz;
        auto considerPulseHz = [&](const MotorPulse& p) {
            const float peak = std::max(p.left01, p.right01);
            if (peak > bestAmp && peak > 0.01f) {
                bestAmp = peak;
                bestHz = p.freqHz;
            }
        };
        considerPulseHz(surfPulse);
        considerPulseHz(trailerPulse);
        considerPulseHz(shiftRes.bodyPulse);
        considerPulseHz(crashPulse);
        considerPulseHz(cabinRes.bodyPulse);
        out.mixedPulse.freqHz = bestHz;

        // Stationary Idle Trigger Auto-Sleep (25s untouched stop -> relax L2/R2 DC trigger motors to Off)
        if (!m_idleSleepInitialized) {
            m_idleSleepInitialized = true;
            m_idlePrevParkBrake = veh.parkBrake;
            m_idlePrevEngineEnabled = veh.engineEnabled;
            m_idleLastActivity = now;
            m_idleSleeping = false;
        }
        const bool anyInputActivity =
            (veh.speedKmh >= 1.0f) ||
            (veh.gameThrottle >= 0.03f) ||
            (veh.userThrottle >= 0.03f) ||
            (veh.gameBrake >= 0.03f) ||
            (veh.parkBrake != m_idlePrevParkBrake) ||
            (veh.engineEnabled != m_idlePrevEngineEnabled) ||
            cabinRes.refuelingActive ||
            (engRes.stage == StarterStage::Cranking) ||
            (controllerOk && (dsIn.leftTrigger > 12 || dsIn.rightTrigger > 12 ||
                              dsIn.buttonsA != 0 || dsIn.buttonsB != 0 || dsIn.buttonsAndDpad != 0));
        m_idlePrevParkBrake = veh.parkBrake;
        m_idlePrevEngineEnabled = veh.engineEnabled;

        if (!cfg.enableIdleTriggerSleep || !cfg.masterEnable || !veh.ActiveForHaptics() || anyInputActivity) {
            if (m_idleSleeping && anyInputActivity) {
                AppLogger::Write("PWR", "Idle trigger sleep WOKEN (spd=%.1f l2=%u r2=%u btnA=%u)",
                                 veh.speedKmh, static_cast<unsigned>(dsIn.leftTrigger),
                                 static_cast<unsigned>(dsIn.rightTrigger), static_cast<unsigned>(dsIn.buttonsA));
            }
            m_idleLastActivity = now;
            m_idleSleeping = false;
        } else if ((now - m_idleLastActivity) >= std::chrono::seconds(25)) {
            if (!m_idleSleeping) {
                AppLogger::Write("PWR", "Idle trigger sleep ACTIVE after 25s stationary (park=%d eng=%d)",
                                 veh.parkBrake ? 1 : 0, veh.engineEnabled ? 1 : 0);
            }
            m_idleSleeping = true;
            out.dsOut.leftTriggerEffect = DS5W::TriggerEffect{};
            out.dsOut.leftTriggerEffect.effectType = DS5W::TriggerEffectType::Off;
            out.dsOut.rightTriggerEffect = DS5W::TriggerEffect{};
            out.dsOut.rightTriggerEffect.effectType = DS5W::TriggerEffectType::Off;
        }

        // Master OFF or paused/background safety override
        if (!cfg.masterEnable || !veh.ActiveForHaptics()) {
            out.dsOut.leftTriggerEffect.effectType = DS5W::TriggerEffectType::Off;
            out.dsOut.rightTriggerEffect.effectType = DS5W::TriggerEffectType::Off;
            out.mixedPulse = MotorPulse{};
        }
    }

    // DualSense Trigger Rest-Only MCU Flush Guard:
    // NEVER drop active trigger resistance to Off mid-pull (e.g. during ABS transitions).
    // Instead, once a pressed trigger physically returns to rest (<= 8), flush 3 consecutive frames (~48ms)
    // of Off (0x00) so DualSense USB/wireless MCU cleanly re-arms before the next brake/throttle squeeze.
    auto applyTriggerRestReset = [](DS5W::TriggerEffect& fx,
                                    bool& needsRestReset,
                                    int& resetFramesLeft,
                                    bool& wasPressed,
                                    bool ctrlOk,
                                    uint8_t rawTrigger) {
        if (!ctrlOk || fx.effectType == DS5W::TriggerEffectType::SectionResitance) {
            needsRestReset = false;
            resetFramesLeft = 0;
            wasPressed = false;
            return;
        }
        const bool pressed = (rawTrigger > 18);
        const bool atRest = (rawTrigger <= 8);

        if (pressed && fx.effectType != DS5W::TriggerEffectType::Off) {
            needsRestReset = true;
            resetFramesLeft = 0;
            wasPressed = true;
        } else if (wasPressed && atRest && needsRestReset) {
            wasPressed = false;
            needsRestReset = false;
            resetFramesLeft = 3;
        }

        if (atRest && resetFramesLeft > 0) {
            fx = DS5W::TriggerEffect{};
            fx.effectType = DS5W::TriggerEffectType::Off;
            --resetFramesLeft;
        }
    };
    applyTriggerRestReset(out.dsOut.leftTriggerEffect, m_leftNeedsRestReset, m_leftRestResetFrames,
                          m_prevLeftTrigPressed, controllerOk, dsIn.leftTrigger);
    applyTriggerRestReset(out.dsOut.rightTriggerEffect, m_rightNeedsRestReset, m_rightRestResetFrames,
                          m_prevRightTrigPressed, controllerOk, dsIn.rightTrigger);

    // Final Hardware Protection Clamp on both triggers:
    // Guarantees no effect or preview ever exceeds kHardwareSafetyCap (210 / 82%) or safe EffectEx frequency (<= 65 Hz).
    auto sanitizeTriggerSafety = [](DS5W::TriggerEffect& fx) {
        switch (fx.effectType) {
            case DS5W::TriggerEffectType::ContinuousResitance:
                fx.Continuous.force = ClampSafeByte(static_cast<int>(fx.Continuous.force));
                if (fx.Continuous.force == 0) fx.effectType = DS5W::TriggerEffectType::Off;
                break;
            case DS5W::TriggerEffectType::SectionResitance:
                fx.Section.force = ClampSafeByte(static_cast<int>(fx.Section.force));
                if (fx.Section.startPosition > fx.Section.endPosition) {
                    std::swap(fx.Section.startPosition, fx.Section.endPosition);
                }
                if (fx.Section.force == 0) fx.effectType = DS5W::TriggerEffectType::Off;
                break;
            case DS5W::TriggerEffectType::EffectEx:
                fx.EffectEx.beginForce = ClampSafeByte(static_cast<int>(fx.EffectEx.beginForce));
                fx.EffectEx.middleForce = ClampSafeByte(static_cast<int>(fx.EffectEx.middleForce));
                fx.EffectEx.endForce = ClampSafeByte(static_cast<int>(fx.EffectEx.endForce));
                if (fx.EffectEx.frequency > 65) fx.EffectEx.frequency = 65;
                if (fx.EffectEx.beginForce == 0 && fx.EffectEx.middleForce == 0 && fx.EffectEx.endForce == 0) {
                    fx.effectType = DS5W::TriggerEffectType::Off;
                }
                break;
            case DS5W::TriggerEffectType::Feedback:
                fx.Feedback.zonesHigh &= 0x03u;
                fx.Feedback.strengths[3] &= 0x3Fu;
                break;
            default:
                break;
        }
    };
    if (!cfg.masterEnable) {
        out.dsOut.leftTriggerEffect = DS5W::TriggerEffect{};
        out.dsOut.leftTriggerEffect.effectType = DS5W::TriggerEffectType::Off;
        out.dsOut.rightTriggerEffect = DS5W::TriggerEffect{};
        out.dsOut.rightTriggerEffect.effectType = DS5W::TriggerEffectType::Off;
        out.mixedPulse = MotorPulse{};
        out.wantUsbAudioStream = false;
    } else {
        sanitizeTriggerSafety(out.dsOut.leftTriggerEffect);
        sanitizeTriggerSafety(out.dsOut.rightTriggerEffect);
    }

    // Route body haptics to USB Audio 4Ch (if active) OR to HID Rumble (always active in Hid mode or fallback)
    if (curTest != TestEffectType::UsbAudioCh34Test) {
        out.wantUsbAudioStream = (cfg.outputMode == HapticOutputMode::UsbAudio) && cfg.masterEnable;
    }

    const bool usbStreamingNow = (usbStatus == UsbAudioStatus::Active4Ch) && out.wantUsbAudioStream;
    out.dsOut.useAudioHaptics = usbStreamingNow;

    if (usbStreamingNow || curTest == TestEffectType::UsbAudioCh34Test) {
        // When true 4Ch USB VCM streaming is active (or during dedicated Ch 3-4 test),
        // keep HID rumble at 0 so ERM emulation never fights VCM audio or masks missing 4Ch hardware on DS5 Bridge.
        out.dsOut.leftRumble = 0;
        out.dsOut.rightRumble = 0;
    } else {
        out.dsOut.leftRumble = ClampSafeByte(static_cast<int>(
            std::lround(mathu::Clamp01(out.mixedPulse.left01) * static_cast<float>(kHardwareSafetyCap))));
        out.dsOut.rightRumble = ClampSafeByte(static_cast<int>(
            std::lround(mathu::Clamp01(out.mixedPulse.right01) * static_cast<float>(kHardwareSafetyCap))));
    }

    snap.outLeftRumble = out.dsOut.leftRumble;
    snap.outRightRumble = out.dsOut.rightRumble;
    return out;
}
