#include "haptics/effects/CabinAuxEffect.h"
#include "core/MathUtil.h"

#include <algorithm>
#include <cmath>

namespace {
MotorPulse ComputeRefuelLiquidPulse(float elapsedSec, float tankFill01, float flowEnv, float intensity01) {
    MotorPulse p{};
    if (flowEnv <= 0.001f || intensity01 <= 0.0f) return p;

    const float fill = std::clamp(tankFill01, 0.0f, 1.0f);
    // Rising liquid resonance frequency as air headspace shrinks in fuel tank
    p.freqHz = 38.0f + 56.0f * fill;

    // Turbulent slosh waves on Left (bass resonator) & effervescent bubble stream on Right
    const float slosh = 0.62f + 0.24f * std::sin(elapsedSec * 7.4f) +
                        0.14f * std::sin(elapsedSec * 12.7f);
    const float bubble = 0.48f + 0.32f * std::abs(std::sin(elapsedSec * 19.5f)) +
                         0.20f * std::cos(elapsedSec * 31.0f);

    p.left01 = std::clamp(0.46f * slosh * flowEnv * intensity01, 0.0f, 1.0f);
    p.right01 = std::clamp((0.26f + 0.14f * fill) * bubble * flowEnv * intensity01, 0.0f, 1.0f);
    return p;
}

MotorPulse ComputeBlinkerPulse(float elapsedSec, float durSec, int side, bool tickOn, float intensity01) {
    MotorPulse p{};
    if (intensity01 <= 0.0f || elapsedSec < 0.0f || elapsedSec >= durSec) return p;

    const float u = elapsedSec / durSec;
    const float env = (1.0f - u) * (1.0f - u);
    const float gain = (tickOn ? 0.44f : 0.28f) * env * intensity01;
    const float bleed = (tickOn ? 0.10f : 0.06f) * env * intensity01;

    p.freqHz = tickOn ? 140.0f : 100.0f;
    if (side < 0) {
        p.left01 = gain;
        p.right01 = bleed;
    } else if (side > 0) {
        p.left01 = bleed;
        p.right01 = gain;
    } else {
        const float balanced = (tickOn ? 0.34f : 0.22f) * env * intensity01;
        p.left01 = balanced;
        p.right01 = balanced;
    }
    return p;
}

MotorPulse ComputeParkEventPulse(float elapsedSec, int dir, float intensity01) {
    MotorPulse p{};
    if (dir == 0 || intensity01 <= 0.0f || elapsedSec < 0.0f) return p;

    const float dur = (dir > 0) ? 0.18f : 0.19f;
    if (elapsedSec >= dur) return p;

    const float u = elapsedSec / dur;
    const float env = 1.0f - u;
    if (dir > 0) {
        // Engaging parking brake: crisp pawl click + heavy mechanical spring lock thud
        const float snap = (elapsedSec < 0.065f) ? 1.0f : 0.25f * env;
        p.left01 = 0.85f * env * intensity01;
        p.right01 = 0.72f * snap * intensity01;
        p.freqHz = 72.0f - 30.0f * u;
    } else {
        // Releasing parking brake: pneumatic air hiss + valve snap
        p.left01 = 0.42f * env * intensity01;
        p.right01 = 0.68f * env * intensity01;
        p.freqHz = 115.0f - 52.0f * u;
    }
    return p;
}
} // namespace

void CabinAuxEffect::Reset() {
    m_hasPrevParkBrake = false;
    m_prevParkBrake = false;
    m_parkEventDir = 0;
    m_parkEventStart = std::chrono::steady_clock::time_point{};
    m_parkEventEnd = std::chrono::steady_clock::time_point{};

    m_hasPrevBlinker = false;
    m_prevLeftOn = false;
    m_prevRightOn = false;
    m_blinkerSide = 0;
    m_blinkerTickOn = true;
    m_blinkerStart = std::chrono::steady_clock::time_point{};
    m_blinkerEnd = std::chrono::steady_clock::time_point{};

    m_hasPrevFuel = false;
    m_prevFuelLiters = 0.0f;
    m_prevFuelRatio = 1.0f;
    m_prevRefuelFlag = false;
    m_flowEnv = 0.0f;
    m_prevEvalTime = std::chrono::steady_clock::time_point{};
    m_refuelStart = std::chrono::steady_clock::time_point{};
    m_refuelActiveUntil = std::chrono::steady_clock::time_point{};
    m_nozzleClickEnd = std::chrono::steady_clock::time_point{};
}

CabinAuxEffect::Result CabinAuxEffect::Evaluate(const VehicleState& veh,
                                                const AppSettings& cfg,
                                                std::chrono::steady_clock::time_point now) {
    Result res{};
    res.leftTrigger.effectType = DS5W::TriggerEffectType::Off;
    res.rightTrigger.effectType = DS5W::TriggerEffectType::Off;

    float dt = 0.016f;
    if (m_prevEvalTime.time_since_epoch().count() > 0) {
        dt = std::clamp(std::chrono::duration<float>(now - m_prevEvalTime).count(), 0.002f, 0.100f);
    }
    m_prevEvalTime = now;

    if (!veh.ActiveForHaptics()) {
        if (veh.connected) {
            m_prevParkBrake = veh.parkBrake;
            m_hasPrevParkBrake = true;
            m_prevLeftOn = veh.blinkerLeftOn;
            m_prevRightOn = veh.blinkerRightOn;
            m_hasPrevBlinker = true;
            m_prevFuelLiters = veh.fuelLiters;
            m_prevFuelRatio = veh.fuelRatio;
            m_prevRefuelFlag = veh.refueling;
            m_hasPrevFuel = true;
        } else {
            Reset();
        }
        m_flowEnv = 0.0f;
        return res;
    }

    MotorPulse acc{};
    float bestFreqHz = 55.0f;
    float bestAmp = 0.0f;
    auto mergePulse = [&](const MotorPulse& p) {
        acc.left01 = std::max(acc.left01, p.left01);
        acc.right01 = std::max(acc.right01, p.right01);
        const float peak = std::max(p.left01, p.right01);
        if (peak > bestAmp && peak > 0.01f) {
            bestAmp = peak;
            bestFreqHz = p.freqHz;
        }
    };

    // 1. Parking Brake Feel (Engage lock thud + Release air hiss + Held trigger lock)
    if (!m_hasPrevParkBrake) {
        m_prevParkBrake = veh.parkBrake;
        m_hasPrevParkBrake = true;
    } else if (veh.parkBrake != m_prevParkBrake) {
        if (cfg.enableParkBrake && cfg.parkBrakeIntensity > 0.0f) {
            m_parkEventDir = veh.parkBrake ? +1 : -1;
            m_parkEventStart = now;
            m_parkEventEnd = now + std::chrono::milliseconds(veh.parkBrake ? 180 : 190);
        }
        m_prevParkBrake = veh.parkBrake;
    }

    if (cfg.enableParkBrake && cfg.parkBrakeIntensity > 0.0f) {
        const float parkInt = mathu::Slider01(cfg.parkBrakeIntensity);
        if (now < m_parkEventEnd && m_parkEventDir != 0) {
            const float elapsed = std::chrono::duration<float>(now - m_parkEventStart).count();
            mergePulse(ComputeParkEventPulse(elapsed, m_parkEventDir, parkInt));
        }

        if (veh.parkBrake) {
            res.parkHoldActive = true;
            const uint8_t brakeHoldForce = ScaleSafeForce(0.32f, cfg.parkBrakeIntensity);
            if (brakeHoldForce > 0) {
                res.leftTrigger.effectType = DS5W::TriggerEffectType::ContinuousResitance;
                res.leftTrigger.Continuous.startPosition = 12;
                res.leftTrigger.Continuous.force = brakeHoldForce;
            }

            if (veh.gameThrottle > 0.08f) {
                // Pressing gas against engaged handbrake kicks back on R2 + low driveline shudder
                const uint8_t stallForce = ScaleSafeForce(0.62f, cfg.parkBrakeIntensity);
                if (stallForce > 0) {
                    res.rightTrigger.effectType = DS5W::TriggerEffectType::EffectEx;
                    res.rightTrigger.EffectEx.startPosition = 2;
                    res.rightTrigger.EffectEx.keepEffect = true;
                    res.rightTrigger.EffectEx.beginForce = stallForce;
                    res.rightTrigger.EffectEx.middleForce = stallForce;
                    res.rightTrigger.EffectEx.endForce = stallForce;
                    res.rightTrigger.EffectEx.frequency = 22;
                }
                MotorPulse stallPulse{};
                stallPulse.left01 = 0.25f * parkInt * std::clamp(veh.gameThrottle, 0.2f, 1.0f);
                stallPulse.freqHz = 36.0f;
                mergePulse(stallPulse);
            } else {
                const uint8_t parkWall = ScaleSafeForce(0.24f, cfg.parkBrakeIntensity);
                if (parkWall > 0) {
                    res.rightTrigger.effectType = DS5W::TriggerEffectType::ContinuousResitance;
                    res.rightTrigger.Continuous.startPosition = 12;
                    res.rightTrigger.Continuous.force = parkWall;
                }
            }
        }
    }

    // 2. Turn Signal & Hazard Directional Relay Click
    if (!m_hasPrevBlinker) {
        m_prevLeftOn = veh.blinkerLeftOn;
        m_prevRightOn = veh.blinkerRightOn;
        m_hasPrevBlinker = true;
    } else {
        const bool leftChanged = (veh.blinkerLeftOn != m_prevLeftOn);
        const bool rightChanged = (veh.blinkerRightOn != m_prevRightOn);
        m_prevLeftOn = veh.blinkerLeftOn;
        m_prevRightOn = veh.blinkerRightOn;

        if ((leftChanged || rightChanged) && cfg.enableBlinker && cfg.blinkerIntensity > 0.0f) {
            if (veh.lightsHazard ||
                (veh.blinkerLeftOn && veh.blinkerRightOn) ||
                (!veh.blinkerLeftOn && !veh.blinkerRightOn && leftChanged && rightChanged)) {
                m_blinkerSide = 0;
                m_blinkerTickOn = veh.blinkerLeftOn || veh.blinkerRightOn;
            } else if (veh.blinkerRightOn && rightChanged) {
                m_blinkerSide = +1;
                m_blinkerTickOn = true;
            } else if (veh.blinkerLeftOn && leftChanged) {
                m_blinkerSide = -1;
                m_blinkerTickOn = true;
            } else if (leftChanged) {
                m_blinkerSide = -1;
                m_blinkerTickOn = veh.blinkerLeftOn;
            } else {
                m_blinkerSide = +1;
                m_blinkerTickOn = veh.blinkerRightOn;
            }
            m_blinkerStart = now;
            m_blinkerEnd = now + std::chrono::milliseconds(m_blinkerTickOn ? 48 : 40);
        }
    }

    if (cfg.enableBlinker && cfg.blinkerIntensity > 0.0f && now < m_blinkerEnd) {
        const float elapsed = std::chrono::duration<float>(now - m_blinkerStart).count();
        const float dur = m_blinkerTickOn ? 0.048f : 0.040f;
        mergePulse(ComputeBlinkerPulse(elapsed, dur, m_blinkerSide, m_blinkerTickOn,
                                       mathu::Slider01(cfg.blinkerIntensity)));
    }

    // 3. Refueling Liquid-Filling Haptics
    const float dFuel = m_hasPrevFuel ? (veh.fuelLiters - m_prevFuelLiters) : 0.0f;
    const bool refuelRisingEdge = (veh.refueling && !m_prevRefuelFlag);
    const bool stationary = (veh.speedKmh < 2.0f);
    const bool tankFullReached = m_hasPrevFuel && (m_flowEnv > 0.25f) &&
                                 (m_prevFuelRatio < 0.996f) && (veh.fuelRatio >= 0.996f);

    m_prevFuelLiters = veh.fuelLiters;
    m_prevFuelRatio = veh.fuelRatio;
    m_prevRefuelFlag = veh.refueling;
    m_hasPrevFuel = true;

    if (cfg.enableRefuel && cfg.refuelIntensity > 0.0f) {
        const float refInt = mathu::Slider01(cfg.refuelIntensity);
        if (stationary && ((dFuel > 0.001f && dFuel < 40.0f) || (refuelRisingEdge && !veh.engineEnabled))) {
            if (m_flowEnv <= 0.02f) {
                m_refuelStart = now;
            }
            m_refuelActiveUntil = now + std::chrono::milliseconds(280);
        }

        if (tankFullReached) {
            m_nozzleClickEnd = now + std::chrono::milliseconds(110);
            m_refuelActiveUntil = now;
        }

        const bool flowing = (now < m_refuelActiveUntil) && stationary && !veh.engineEnabled;
        if (flowing) {
            res.refuelingActive = true;
            m_flowEnv = std::min(1.0f, m_flowEnv + dt / 0.10f);
        } else {
            m_flowEnv = std::max(0.0f, m_flowEnv - dt / 0.18f);
        }

        if (m_flowEnv > 0.005f) {
            const float elapsed = std::chrono::duration<float>(now - m_refuelStart).count();
            mergePulse(ComputeRefuelLiquidPulse(elapsed, veh.fuelRatio, m_flowEnv, refInt));
        }

        if (now < m_nozzleClickEnd) {
            const float rem = std::chrono::duration<float>(m_nozzleClickEnd - now).count();
            const float k = std::clamp(rem / 0.11f, 0.0f, 1.0f);
            MotorPulse shutoff{};
            shutoff.left01 = 0.45f * k * refInt;
            shutoff.right01 = 0.65f * k * refInt;
            shutoff.freqHz = 110.0f;
            mergePulse(shutoff);
        }
    } else {
        m_flowEnv = 0.0f;
    }

    acc.freqHz = bestFreqHz;
    res.bodyPulse = acc;
    return res;
}

CabinAuxEffect::PreviewResult CabinAuxEffect::EvaluateParkBrakePreview(float elapsedSec, float sliderPercent) {
    PreviewResult pr{};
    pr.leftTrigger.effectType = DS5W::TriggerEffectType::Off;
    pr.rightTrigger.effectType = DS5W::TriggerEffectType::Off;
    const float int01 = mathu::Slider01(sliderPercent);
    if (int01 <= 0.0f) return pr;

    if (elapsedSec < 1.15f) {
        // Engage phase: lock pulse + held trigger detents
        pr.bodyPulse = ComputeParkEventPulse(elapsedSec, +1, int01);
        const uint8_t lForce = ScaleSafeForce(0.32f, sliderPercent);
        if (lForce > 0) {
            pr.leftTrigger.effectType = DS5W::TriggerEffectType::ContinuousResitance;
            pr.leftTrigger.Continuous.startPosition = 12;
            pr.leftTrigger.Continuous.force = lForce;
        }
        const uint8_t rForce = ScaleSafeForce(0.45f, sliderPercent);
        if (rForce > 0) {
            pr.rightTrigger.effectType = DS5W::TriggerEffectType::ContinuousResitance;
            pr.rightTrigger.Continuous.startPosition = 9;
            pr.rightTrigger.Continuous.force = rForce;
        }
    } else {
        // Release phase: pneumatic air release at 1.15s + triggers relax
        pr.bodyPulse = ComputeParkEventPulse(elapsedSec - 1.15f, -1, int01);
    }
    return pr;
}

CabinAuxEffect::PreviewResult CabinAuxEffect::EvaluateBlinkerPreview(float elapsedSec, float sliderPercent) {
    PreviewResult pr{};
    pr.leftTrigger.effectType = DS5W::TriggerEffectType::Off;
    pr.rightTrigger.effectType = DS5W::TriggerEffectType::Off;
    const float int01 = mathu::Slider01(sliderPercent);
    if (int01 <= 0.0f) return pr;

    struct Cue { float t; float dur; int side; bool on; };
    const Cue cues[5] = {
        {0.08f, 0.048f, -1, true},   // Left tick
        {0.52f, 0.040f, -1, false},  // Left tock
        {1.04f, 0.048f, +1, true},   // Right tick
        {1.48f, 0.040f, +1, false},  // Right tock
        {1.98f, 0.048f,  0, true}    // Hazard tick
    };
    for (const auto& c : cues) {
        if (elapsedSec >= c.t && elapsedSec < c.t + c.dur) {
            pr.bodyPulse = ComputeBlinkerPulse(elapsedSec - c.t, c.dur, c.side, c.on, int01);
        }
        if (c.on && elapsedSec >= c.t && elapsedSec < c.t + 0.36f) {
            pr.highlightAmberLed = true;
        }
    }
    return pr;
}

CabinAuxEffect::PreviewResult CabinAuxEffect::EvaluateRefuelPreview(float elapsedSec, float sliderPercent) {
    PreviewResult pr{};
    pr.leftTrigger.effectType = DS5W::TriggerEffectType::Off;
    pr.rightTrigger.effectType = DS5W::TriggerEffectType::Off;
    const float int01 = mathu::Slider01(sliderPercent);
    if (int01 <= 0.0f) return pr;

    const float fillDur = 2.85f;
    const float fill = std::clamp(0.10f + 0.90f * (elapsedSec / fillDur), 0.0f, 1.0f);
    pr.simulatedFuelRatio = fill;

    if (elapsedSec < fillDur) {
        const float env = std::clamp(elapsedSec / 0.12f, 0.0f, 1.0f);
        pr.bodyPulse = ComputeRefuelLiquidPulse(elapsedSec, fill, env, int01);
    } else if (elapsedSec < fillDur + 0.14f) {
        const float k = 1.0f - (elapsedSec - fillDur) / 0.14f;
        pr.bodyPulse.left01 = 0.45f * k * int01;
        pr.bodyPulse.right01 = 0.65f * k * int01;
        pr.bodyPulse.freqHz = 110.0f;
    }
    return pr;
}
