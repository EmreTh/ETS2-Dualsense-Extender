#include "haptics/effects/ChassisDriveEffect.h"
#include "core/MathUtil.h"

#include <algorithm>
#include <cmath>

namespace {
// Maps normalized intensity * slider% cleanly to DualSense 0x21 Feedback levels (0=Off, 1..7 => hw3 <= 6/7 = 86% max torque)
uint8_t MapNormSliderToLevel08(float norm01, float sliderPct) {
    const float eff = std::clamp(norm01 * mathu::Slider01(sliderPct), 0.0f, 1.0f);
    if (eff <= 0.001f) return 0;
    return static_cast<uint8_t>(std::clamp(static_cast<int>(std::lround(eff * 8.0f)), 1, 7));
}

uint8_t SplitPctToZone(float splitPct) {
    const int z = static_cast<int>(std::lround(splitPct / 10.0f));
    return static_cast<uint8_t>(std::clamp(z, 2, 9));
}

// Encodes both Stage 1 (zones startZone..splitZone-1) and Stage 2 (zones splitZone..9) simultaneously
// into Sony's native 10-zone Feedback (0x21) firmware effect so the finger feels a seamless dual-spring ramp.
DS5W::TriggerEffect MakeTwoStageFeedback(uint8_t startZone, uint8_t splitZone, uint8_t stage1Level, uint8_t stage2Level) {
    DS5W::TriggerEffect fx{};
    uint16_t activeZones = 0;
    uint32_t packedStrengths = 0;
    for (uint8_t z = startZone; z < 10; ++z) {
        const uint8_t lvl = (z < splitZone) ? stage1Level : stage2Level;
        if (lvl > 0) {
            const uint8_t clampedLvl = std::min<uint8_t>(lvl, 8);
            const uint32_t hw3 = static_cast<uint32_t>(clampedLvl - 1) & 0x07u;
            activeZones |= static_cast<uint16_t>(1u << z);
            packedStrengths |= (hw3 << (3u * z));
        }
    }
    if (activeZones == 0) {
        fx.effectType = DS5W::TriggerEffectType::Off;
        return fx;
    }
    fx.effectType = DS5W::TriggerEffectType::Feedback;
    fx.Feedback.zonesLow = static_cast<unsigned char>(activeZones & 0xFFu);
    fx.Feedback.zonesHigh = static_cast<unsigned char>((activeZones >> 8) & 0x03u);
    fx.Feedback.strengths[0] = static_cast<unsigned char>(packedStrengths & 0xFFu);
    fx.Feedback.strengths[1] = static_cast<unsigned char>((packedStrengths >> 8) & 0xFFu);
    fx.Feedback.strengths[2] = static_cast<unsigned char>((packedStrengths >> 16) & 0xFFu);
    fx.Feedback.strengths[3] = static_cast<unsigned char>((packedStrengths >> 24) & 0x3Fu);
    return fx;
}

DS5W::TriggerEffect BuildPedalEffect(float stage1Norm,
                                     float stage1SliderPct,
                                     float envScale01,
                                     uint8_t continuousStartPos,
                                     uint8_t twoStageStartZone,
                                     const AppSettings& cfg) {
    DS5W::TriggerEffect fx{};
    fx.effectType = DS5W::TriggerEffectType::Off;
    if (stage1SliderPct <= 0.0f || envScale01 <= 0.0f) {
        return fx;
    }

    if (cfg.enableTwoStagePedals) {
        const uint8_t s1Lvl = MapNormSliderToLevel08(stage1Norm * 0.65f * envScale01, stage1SliderPct);
        const uint8_t s2Lvl = MapNormSliderToLevel08(std::max(0.85f, stage1Norm) * envScale01, cfg.twoStageStiffness);
        return MakeTwoStageFeedback(twoStageStartZone, SplitPctToZone(cfg.twoStageSplitPct), s1Lvl, s2Lvl);
    }

    const uint8_t force = ScaleSafeForce(std::clamp(stage1Norm * envScale01, 0.05f, 1.0f), stage1SliderPct);
    if (force > 0) {
        fx.effectType = DS5W::TriggerEffectType::ContinuousResitance;
        fx.Continuous.startPosition = continuousStartPos;
        fx.Continuous.force = force;
    }
    return fx;
}

DS5W::TriggerEffect BuildThrottleTrigger(const VehicleState& veh,
                                         const AppSettings& cfg,
                                         float throttleSignal,
                                         float scaleSlider) {
    if (!cfg.enableThrottle || cfg.throttleResistance <= 0.0f || scaleSlider <= 0.0f) {
        DS5W::TriggerEffect off{};
        off.effectType = DS5W::TriggerEffectType::Off;
        return off;
    }

    const float rpmNorm = std::clamp(veh.rpm / std::max(500.0f, veh.rpmMax), 0.0f, 1.0f);
    const float speedRatio = std::clamp((veh.speedKmh - 1.5f) / 88.5f, 0.0f, 1.0f);
    const float thrNorm = std::clamp(0.08f + 0.22f * speedRatio + 0.35f * throttleSignal +
                                         0.15f * rpmNorm * throttleSignal,
                                     0.06f, 1.0f);

    return BuildPedalEffect(thrNorm, cfg.throttleResistance, scaleSlider, 8, 1, cfg);
}
} // namespace

void ChassisDriveEffect::Reset() {
    m_prevGear = 0;
    m_brakeOverheated = false;
    m_highTempSince = std::chrono::steady_clock::time_point{};
    m_postShiftSuppressEnd = std::chrono::steady_clock::time_point{};
    m_absHoldEnd = std::chrono::steady_clock::time_point{};
}

DS5W::TriggerEffect ChassisDriveEffect::PreviewBrakeStiffness(float sliderPercent,
                                                              float twoStageSliderPct,
                                                              float splitPct,
                                                              bool twoStage) {
    if (twoStage) {
        const uint8_t s1 = MapNormSliderToLevel08(0.65f, sliderPercent);
        const uint8_t s2 = MapNormSliderToLevel08(1.0f, twoStageSliderPct);
        return MakeTwoStageFeedback(1, SplitPctToZone(splitPct), s1, s2);
    }
    DS5W::TriggerEffect fx{};
    const uint8_t force = ScaleSafeForce(1.0f, sliderPercent);
    fx.effectType = (force > 0) ? DS5W::TriggerEffectType::ContinuousResitance : DS5W::TriggerEffectType::Off;
    fx.Continuous.startPosition = 6;
    fx.Continuous.force = force;
    return fx;
}

DS5W::TriggerEffect ChassisDriveEffect::PreviewEngineOffBrake(float sliderPercent) {
    DS5W::TriggerEffect fx{};
    const uint8_t force = ScaleSafeForce(0.76f, sliderPercent);
    if (force > 0) {
        fx.effectType = DS5W::TriggerEffectType::ContinuousResitance;
        fx.Continuous.startPosition = 6;
        fx.Continuous.force = force;
    } else {
        fx.effectType = DS5W::TriggerEffectType::Off;
    }
    return fx;
}

DS5W::TriggerEffect ChassisDriveEffect::PreviewAbs(float sliderPercent) {
    DS5W::TriggerEffect fx{};
    const uint8_t force = ScaleSafeForce(1.0f, sliderPercent);
    if (force > 0) {
        fx.effectType = DS5W::TriggerEffectType::EffectEx;
        fx.EffectEx.startPosition = 1;
        fx.EffectEx.keepEffect = true;
        fx.EffectEx.beginForce = force;
        fx.EffectEx.middleForce = force;
        fx.EffectEx.endForce = force;
        fx.EffectEx.frequency = 15;
    } else {
        fx.effectType = DS5W::TriggerEffectType::Off;
    }
    return fx;
}

DS5W::TriggerEffect ChassisDriveEffect::PreviewThrottle(float sliderPercent,
                                                          float twoStageSliderPct,
                                                          float splitPct,
                                                          bool twoStage) {
    if (twoStage) {
        const uint8_t s1 = MapNormSliderToLevel08(0.65f, sliderPercent);
        const uint8_t s2 = MapNormSliderToLevel08(1.0f, twoStageSliderPct);
        return MakeTwoStageFeedback(1, SplitPctToZone(splitPct), s1, s2);
    }
    DS5W::TriggerEffect fx{};
    const uint8_t force = ScaleSafeForce(1.0f, sliderPercent);
    fx.effectType = (force > 0) ? DS5W::TriggerEffectType::ContinuousResitance : DS5W::TriggerEffectType::Off;
    fx.Continuous.startPosition = 6;
    fx.Continuous.force = force;
    return fx;
}

DS5W::TriggerEffect ChassisDriveEffect::PreviewHillStrain(float sliderPercent) {
    DS5W::TriggerEffect fx{};
    const uint8_t force = ScaleSafeForce(1.0f, sliderPercent);
    if (force > 0) {
        fx.effectType = DS5W::TriggerEffectType::EffectEx;
        fx.EffectEx.startPosition = 1;
        fx.EffectEx.keepEffect = true;
        fx.EffectEx.beginForce = force;
        fx.EffectEx.middleForce = force;
        fx.EffectEx.endForce = force;
        fx.EffectEx.frequency = 15;
    } else {
        fx.effectType = DS5W::TriggerEffectType::Off;
    }
    return fx;
}

DS5W::TriggerEffect ChassisDriveEffect::PreviewWheelspin(float sliderPercent) {
    DS5W::TriggerEffect fx{};
    const uint8_t force = ScaleSafeForce(0.55f, sliderPercent);
    if (force > 0) {
        fx.effectType = DS5W::TriggerEffectType::EffectEx;
        fx.EffectEx.startPosition = 1;
        fx.EffectEx.keepEffect = true;
        fx.EffectEx.beginForce = force;
        fx.EffectEx.middleForce = force;
        fx.EffectEx.endForce = force;
        fx.EffectEx.frequency = 55;
    } else {
        fx.effectType = DS5W::TriggerEffectType::Off;
    }
    return fx;
}

ChassisDriveEffect::Result ChassisDriveEffect::EvaluateTwoStagePreview(const AppSettings& cfg) {
    Result res{};
    const float brakePct = (cfg.enableBrake && cfg.brakeStiffness > 0.0f) ? cfg.brakeStiffness : 35.0f;
    const float thrPct = (cfg.enableThrottle && cfg.throttleResistance > 0.0f) ? cfg.throttleResistance : 35.0f;
    res.leftTrigger = PreviewBrakeStiffness(brakePct, cfg.twoStageStiffness, cfg.twoStageSplitPct, true);
    res.rightTrigger = PreviewThrottle(thrPct, cfg.twoStageStiffness, cfg.twoStageSplitPct, true);
    return res;
}

ChassisDriveEffect::Result ChassisDriveEffect::Evaluate(const VehicleState& veh,
                                                        const AppSettings& cfg,
                                                        std::chrono::steady_clock::time_point now) {
    Result res{};
    res.leftTrigger.effectType = DS5W::TriggerEffectType::Off;
    res.rightTrigger.effectType = DS5W::TriggerEffectType::Off;

    if (!veh.ActiveForHaptics()) {
        Reset();
        return res;
    }

    if (veh.gear != m_prevGear) {
        m_prevGear = veh.gear;
        m_postShiftSuppressEnd = now + std::chrono::milliseconds(1500);
    }

    // 1. L2 Brake Overheat Fade:
    //    Requires sustained >= 196 C for >= 2.5s (ignoring brief vanilla ETS2 highway braking spikes)
    //    and progressively softens L2 resistance to >= 40% minimum stiffness without snapping to Off or killing ABS.
    if (cfg.enableBrakeTemp) {
        if (veh.brakeTemperatureC >= 196.0f) {
            if (m_highTempSince.time_since_epoch().count() == 0) {
                m_highTempSince = now;
            }
            if ((now - m_highTempSince) >= std::chrono::milliseconds(2500)) {
                m_brakeOverheated = true;
            }
        } else if (veh.brakeTemperatureC < 170.0f) {
            m_highTempSince = std::chrono::steady_clock::time_point{};
            m_brakeOverheated = false;
        } else if (!m_brakeOverheated) {
            m_highTempSince = std::chrono::steady_clock::time_point{};
        }
    } else {
        m_highTempSince = std::chrono::steady_clock::time_point{};
        m_brakeOverheated = false;
    }

    float tempFadeFactor = 1.0f;
    if (m_brakeOverheated) {
        res.brakeOverheatActive = true;
        const float overRatio = std::clamp((veh.brakeTemperatureC - 196.0f) / 60.0f, 0.0f, 1.0f);
        tempFadeFactor = 0.55f - 0.15f * overRatio; // 40%..55% minimum stiffness
    }

    if (veh.parkBrake) {
        m_absHoldEnd = std::chrono::steady_clock::time_point{};
        return res;
    }

    // Engine-off / malfunction-stopped dead-pedal L2 stiffness (no power booster, no ABS)
    const bool engineStoppedApplyDeadPedal =
        !veh.engineEnabled &&
        ((veh.speedKmh < 1.5f) || veh.electricEnabled);
    if (engineStoppedApplyDeadPedal) {
        m_absHoldEnd = std::chrono::steady_clock::time_point{};
        if (cfg.enableEngineOffBrake && cfg.engineOffBrakeStiffness > 0.0f) {
            float effEngOffPct = cfg.engineOffBrakeStiffness;
            if (cfg.enableBrake && cfg.brakeStiffness > 0.0f) {
                effEngOffPct = std::min(effEngOffPct, std::max(35.0f, cfg.brakeStiffness * 1.45f));
            }
            res.leftTrigger = PreviewEngineOffBrake(effEngOffPct * tempFadeFactor);
        }
        if (veh.speedKmh < 1.5f) {
            return res;
        }
    }

    // Stationary (with running engine) or parked -> triggers stay relaxed
    if (veh.speedKmh < 1.5f) {
        m_absHoldEnd = std::chrono::steady_clock::time_point{};
        return res;
    }

    if (engineStoppedApplyDeadPedal) {
        // Already applied dead-pedal stiffness to L2 while rolling with stopped engine
    } else if (cfg.enableBrake || cfg.enableAbs) {
        float airFactor = 1.0f;
        if (cfg.enableAirPressure) {
            if (veh.airPressureEmergency) {
                airFactor = 0.05f;
            } else {
                const float normPsi = veh.airPressureWarnPsi * 1.8f;
                if (veh.airPressurePsi > 1.0f) {
                    airFactor = std::clamp(veh.airPressurePsi / normPsi, 0.08f, 1.0f);
                }
            }
        }

        bool wheelLockup = false;
        if (cfg.enableAbs && veh.gameBrake >= 0.80f && veh.speedKmh > 20.0f) {
            const uint32_t wCount = std::min<uint32_t>(16u, veh.wheelCount > 0 ? veh.wheelCount : 4u);
            for (uint32_t w = 0; w < wCount; ++w) {
                // Ignore lifted tag/pusher axles or airborne wheels so they never cause false ABS pulsation.
                if (!veh.wheelOnGround[w] || veh.wheelLift[w] > 0.05f) {
                    continue;
                }
                const float radius = (veh.wheelRadius[w] > 0.1f) ? veh.wheelRadius[w] : 0.52f;
                // SCS SDK truck.wheel.angular_velocity is in rotations per second (RPS) -> v = |rps| * 2*pi*r.
                const float wheelLinearMs = std::abs(veh.wheelVelocity[w]) * mathu::kTwoPi * radius;
                if (wheelLinearMs < veh.speedMs * 0.78f) {
                    wheelLockup = true;
                    break;
                }
            }
            // High-grip dry-asphalt panic-stop fallback (only full emergency braking >= 96% at > 30 km/h and > 8.2 m/s^2)
            if (veh.gameBrake >= 0.96f && veh.speedKmh > 30.0f && std::abs(veh.accelZ) > 8.2f) {
                wheelLockup = true;
            }
            if (wheelLockup) {
                m_absHoldEnd = now + std::chrono::milliseconds(160);
            }
        } else {
            m_absHoldEnd = std::chrono::steady_clock::time_point{};
        }

        const bool absLatched = cfg.enableAbs && (veh.gameBrake >= 0.80f && veh.speedKmh > 20.0f) && (now < m_absHoldEnd);
        if (absLatched) {
            res.absActive = true;
            res.leftTrigger = PreviewAbs(cfg.absIntensity);
        } else if (cfg.enableBrake && cfg.brakeStiffness > 0.0f) {
            const float speedRatio = std::clamp((veh.speedKmh - 1.5f) / 88.5f, 0.0f, 1.0f);
            const float curve = speedRatio * speedRatio * (3.0f - 2.0f * speedRatio);
            const float rawBrakeNorm = std::clamp(0.45f + 0.25f * curve + 0.30f * veh.gameBrake, 0.45f, 1.0f);
            res.leftTrigger = BuildPedalEffect(rawBrakeNorm, cfg.brakeStiffness, airFactor * tempFadeFactor, 6, 1, cfg);
        }
    }

    // 2. R2 Throttle Resistance, 550 RPM Hill Strain & Wheelspin
    bool wheelspin = false;
    if (cfg.enableWheelspin && veh.gameThrottle > 0.50f && veh.gear != 0) {
        const uint32_t wCount = std::min<uint32_t>(16u, veh.wheelCount > 0 ? veh.wheelCount : 6u);
        for (uint32_t w = 0; w < wCount; ++w) {
            if (!veh.wheelOnGround[w] || veh.wheelLift[w] > 0.05f) continue;
            if (!veh.wheelPowered[w] && w < 2) continue;
            const float radius = (veh.wheelRadius[w] > 0.1f) ? veh.wheelRadius[w] : 0.52f;
            const float wLin = std::abs(veh.wheelVelocity[w]) * mathu::kTwoPi * radius;
            if (wLin > (veh.speedMs + 2.5f) && wLin > veh.speedMs * 1.25f) {
                wheelspin = true;
                break;
            }
        }
    }

    const bool postShiftSuppressed = (now < m_postShiftSuppressEnd);
    const bool bogging = cfg.enableHillStrain &&
                         !postShiftSuppressed &&
                         (veh.gear > 0) &&
                         (veh.rpm > 50.0f && veh.rpm <= 550.0f) &&
                         (veh.gameThrottle > 0.30f);

    if (wheelspin) {
        res.wheelspinActive = true;
        const uint8_t spinForce = ScaleSafeForce(0.45f, cfg.wheelspinIntensity);
        if (spinForce > 0) {
            res.rightTrigger.effectType = DS5W::TriggerEffectType::EffectEx;
            res.rightTrigger.EffectEx.startPosition = 1;
            res.rightTrigger.EffectEx.keepEffect = true;
            res.rightTrigger.EffectEx.beginForce = spinForce;
            res.rightTrigger.EffectEx.middleForce = spinForce;
            res.rightTrigger.EffectEx.endForce = spinForce;
            res.rightTrigger.EffectEx.frequency = 55;
        }
    } else if (bogging) {
        res.boggingActive = true;
        const float lugFactor = std::clamp((550.0f - veh.rpm) / 300.0f, 0.50f, 1.0f);
        res.rightTrigger = PreviewHillStrain(cfg.hillStrainIntensity * (0.85f + 0.15f * lugFactor));
    } else if (cfg.enableCruiseControl && veh.cruiseControl) {
        res.cruiseControlActive = true;
        // Relax R2 pedal while cruise control holds throttle; restore progressively if driver overrides R2 to overtake
        if (veh.userThrottle >= 0.15f) {
            const float overrideScale = std::clamp((veh.userThrottle - 0.15f) / 0.25f, 0.0f, 1.0f);
            res.rightTrigger = BuildThrottleTrigger(veh, cfg, veh.userThrottle, overrideScale);
        }
    } else {
        res.rightTrigger = BuildThrottleTrigger(veh, cfg, veh.gameThrottle, 1.0f);
    }

    return res;
}
