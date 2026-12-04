#include "haptics/effects/StarterEngineEffect.h"

#include <algorithm>
#include <cmath>

void StarterEngineEffect::Reset() {
    m_stage = StarterStage::IdleOff;
    m_hasPrev = false;
    m_prevElectric = false;
    m_prevEngineEnabled = false;
    m_prevStarterBtn = false;
    m_suppressBtnCrankUntilRelease = false;
    m_btnPressedWithElecOff = false;
    m_waitForZeroRpmAfterShutoff = false;
    m_starterBtnSince = std::chrono::steady_clock::time_point{};
    m_engineOnSince = std::chrono::steady_clock::time_point{};
    m_crankStart = std::chrono::steady_clock::time_point{};
    m_crankLastSignal = std::chrono::steady_clock::time_point{};
    m_kickEnd = std::chrono::steady_clock::time_point{};
    m_lurchEnd = std::chrono::steady_clock::time_point{};
    m_prevTick = std::chrono::steady_clock::time_point{};
    m_rpmPrimed = false;
    m_revActivity = 0.0f;
    m_firingPhase = 0.0f;
    m_chopPhase = 0.0f;
}

// Gentle, subtle starter-motor cranking pulses while waiting for the engine to catch ("ufak titreşim").
static MotorPulse SampleCrankKick(float progress01, float wear01, float sliderPercent, float audioBoost01) {
    MotorPulse out{};
    const float s = mathu::SliderWithFloor(sliderPercent, 0.22f);
    if (s <= 0.0f || progress01 < 0.0f || progress01 >= 1.0f) return out;

    const float env = std::pow(mathu::HalfSine(progress01), 0.75f);
    const float wearGain = 1.0f + 0.10f * mathu::Clamp01(wear01);
    const float audioGain = 1.0f + 0.12f * mathu::Clamp01(audioBoost01);
    out.left01 = mathu::Clamp01((0.10f + 0.18f * env) * s * wearGain * audioGain);
    out.right01 = mathu::Clamp01((0.12f + 0.16f * env) * s * wearGain * audioGain);
    out.freqHz = 58.0f;
    return out;
}

// Single, unmistakable, deep solid bass thump the exact moment ETS2 confirms the diesel engine caught ("tek tok titreşim").
static MotorPulse SampleCatchBassLurch(float elapsedSec, float durationSec, float sliderPercent) {
    MotorPulse out{};
    const float s = mathu::SliderWithFloor(sliderPercent, 0.28f);
    if (s <= 0.0f || elapsedSec < 0.0f || elapsedSec >= durationSec || durationSec <= 0.01f) return out;

    const float u = mathu::Clamp01(elapsedSec / durationSec);
    const float env = (u < 0.10f)
                          ? (u / 0.10f)
                          : std::pow(std::sin((1.0f - (u - 0.10f) / 0.90f) * (mathu::kPi * 0.5f)), 1.15f);
    out.left01 = mathu::Clamp01(0.95f * s * env);
    // Brief low-end body reinforcement on the initial punch (< 85ms) so the catch feels solid in both palms, then pure Left bass decay.
    const float rEnv = (u < 0.35f) ? mathu::HalfSine(u / 0.35f) : 0.0f;
    out.right01 = mathu::Clamp01(0.24f * s * rEnv);
    out.freqHz = 34.0f;
    return out;
}

MotorPulse StarterEngineEffect::ComputeRunningEngine(float rpm, float rpmMax, float throttle,
                                                     const AudioSyncMetrics& audio,
                                                     const AppSettings& cfg, float dt) {
    MotorPulse out{};
    if (!cfg.enableEngine || cfg.engineIntensity <= 0.0f || rpm < 100.0f) {
        m_rpmPrimed = false;
        m_revActivity = 0.0f;
        return out;
    }

    // Perceptual curve (exponent 1.35): low slider values (5-25%) stay genuinely whisper-soft; 0% is 0.
    const float sliderScale = mathu::SliderCurve(cfg.engineIntensity, 1.35f);
    if (sliderScale <= 0.0f) return out;

    const float rpmSpan = std::max(400.0f, rpmMax - 450.0f);
    const float rpmNorm = mathu::Clamp01((rpm - 450.0f) / rpmSpan);
    const float thr = mathu::Clamp01(throttle);

    if (!m_rpmPrimed) {
        m_prevRpm = rpm;
        m_rpmPrimed = true;
    }
    const float dRpmPerSec = (rpm - m_prevRpm) / std::max(0.004f, dt);
    m_prevRpm = rpm;

    // Positive or negative rapid RPM change (revving up or engine-braking downshift)
    const float revTarget = mathu::Clamp01(std::max(dRpmPerSec / 550.0f, -dRpmPerSec / 900.0f));
    m_revActivity += (revTarget - m_revActivity) * std::clamp(dt * 8.0f, 0.0f, 1.0f);

    // Torque load combines pedal demand, RPM band, and active revving
    const float torqueLoad = mathu::Clamp01(std::max(thr * (0.45f + 0.55f * rpmNorm), 0.85f * m_revActivity));

    // Audio-haptic sync contribution (when enabled and ETS2 audio is present)
    float audioMod = 0.0f;
    if (cfg.enableAudioSync && cfg.audioSyncStrength > 0.0f && audio.captureReady) {
        const float aGain = mathu::Slider01(cfg.audioSyncStrength);
        audioMod = aGain * (0.65f * audio.lowBand01 + 0.35f * audio.midBand01);
    }

    // Distinct engine regimes:
    //  1) Idle (< 780 RPM & low throttle): sparse 5.2 Hz cylinder firing pulses (42% duty, 58% silent gap), Left only.
    //  2) Light steady cruise: relaxed amplitude so highway driving never numbs the hands.
    //  3) Torque pull / revving / audio swell: strong dynamic response.
    const bool isIdle = (rpm < 780.0f && thr < 0.08f && m_revActivity < 0.12f);
    const float firingHz = isIdle ? 5.2f : (6.0f + 7.5f * rpmNorm);
    const float dutyCycle = isIdle ? 0.44f : (0.52f + 0.14f * torqueLoad);

    m_firingPhase += dt * firingHz;
    if (m_firingPhase >= 1.0f) {
        m_firingPhase -= std::floor(m_firingPhase);
        m_pulseAmp = 0.72f + 0.28f * m_rng.Next01();
        m_pulseSkip = isIdle && (m_rng.Next01() < 0.22f);
    }

    if (m_pulseSkip || m_firingPhase >= dutyCycle) {
        // Silent recovery gap between cylinder pulses -> prevents flat continuous buzz!
        if (audioMod > 0.18f && !isIdle) {
            out.left01 = mathu::Clamp01(sliderScale * 0.16f * audioMod);
            out.freqHz = audio.estFundamentalHz;
        }
        return out;
    }

    const float pulseEnv = std::pow(mathu::HalfSine(m_firingPhase / dutyCycle), 1.15f);
    const float baseRegimeLevel = isIdle
                                      ? 0.16f
                                      : (0.20f + 0.80f * std::pow(std::max(torqueLoad, audioMod * 0.85f), 0.85f));

    // Max ceiling at 100% slider under full torque + audio swell is 0.34 of safety cap (~71/255);
    // at 30% default slider idle is ~3/255 and full torque is ~15/255.
    constexpr float kMaxEngineCeiling01 = 0.34f;
    const float amp01 = mathu::Clamp01(sliderScale * kMaxEngineCeiling01 * baseRegimeLevel * m_pulseAmp * pulseEnv *
                                       (1.0f + 0.45f * audioMod));

    out.left01 = amp01;
    // Right motor stays 0 at idle and light cruise; only joins softly under heavy torque (> 0.35)
    out.right01 = (torqueLoad > 0.35f) ? (amp01 * 0.42f * (torqueLoad - 0.35f) / 0.65f) : 0.0f;
    out.freqHz = (audioMod > 0.10f) ? audio.estFundamentalHz : (34.0f + 46.0f * rpmNorm);
    return out;
}

StarterEngineEffect::Result StarterEngineEffect::Evaluate(const VehicleState& veh,
                                                          const AudioSyncMetrics& audio,
                                                          const AppSettings& cfg,
                                                          std::chrono::steady_clock::time_point now,
                                                          bool starterBtnHeld) {
    Result res{};
    res.rightTriggerHighRpm.effectType = DS5W::TriggerEffectType::Off;

    float dt = 0.016f;
    if (m_prevTick.time_since_epoch().count() > 0) {
        dt = std::clamp(std::chrono::duration<float>(now - m_prevTick).count(), 0.004f, 0.050f);
    }
    m_prevTick = now;

    if (!veh.ActiveForHaptics()) {
        if (veh.connected) {
            m_prevElectric = veh.electricEnabled;
            m_prevEngineEnabled = veh.engineEnabled;
            m_prevStarterBtn = starterBtnHeld;
            m_suppressBtnCrankUntilRelease = starterBtnHeld;
            m_btnPressedWithElecOff = false;
            m_waitForZeroRpmAfterShutoff = !veh.engineEnabled && (veh.rpm >= 15.0f);
            m_engineOnSince = (veh.electricEnabled && veh.engineEnabled)
                                  ? (now - std::chrono::milliseconds(200))
                                  : std::chrono::steady_clock::time_point{};
            m_hasPrev = true;
            m_stage = (veh.electricEnabled && veh.engineEnabled) ? StarterStage::Running : StarterStage::IdleOff;
        } else {
            Reset();
        }
        res.stage = m_stage;
        return res;
    }

    const float effThr = veh.EffectiveThrottle();

    if (!m_hasPrev) {
        m_prevElectric = veh.electricEnabled;
        m_prevEngineEnabled = veh.engineEnabled;
        m_prevStarterBtn = starterBtnHeld;
        m_suppressBtnCrankUntilRelease = starterBtnHeld;
        m_btnPressedWithElecOff = false;
        m_waitForZeroRpmAfterShutoff = !veh.engineEnabled && (veh.rpm >= 15.0f);
        m_engineOnSince = (veh.electricEnabled && veh.engineEnabled)
                              ? (now - std::chrono::milliseconds(200))
                              : std::chrono::steady_clock::time_point{};
        m_hasPrev = true;
        m_stage = (veh.electricEnabled && veh.engineEnabled) ? StarterStage::Running : StarterStage::IdleOff;
    }

    // Track continuous engineEnabled duration: ETS2 emits 15-34ms eng=1 blips on failed/malfunction crank attempts
    // before immediately dropping back to eng=0. Requiring >= 65ms continuous eng=1 filters every false blip
    // while trusting ETS2's true engine-running signal instead of unreliable cranking RPM (which can hit ~500 RPM).
    constexpr auto kEngineCatchConfirm = std::chrono::milliseconds(65);
    constexpr auto kCatchThumpDuration = std::chrono::milliseconds(240);

    if (veh.electricEnabled && veh.engineEnabled) {
        if (m_engineOnSince.time_since_epoch().count() == 0) {
            m_engineOnSince = now;
        }
    } else {
        m_engineOnSince = std::chrono::steady_clock::time_point{};
    }

    // Latch spin-down guard whenever engineEnabled drops true -> false (shutoff, stall, or failed crank blip)
    // so coasting RPM (534 -> 0) never falsely re-triggers starter cranking.
    if (m_prevEngineEnabled && !veh.engineEnabled) {
        m_waitForZeroRpmAfterShutoff = true;
    }
    if (veh.rpm < 15.0f) {
        m_waitForZeroRpmAfterShutoff = false;
    }

    const bool engineConfirmedRunning =
        veh.electricEnabled && veh.engineEnabled &&
        (m_engineOnSince.time_since_epoch().count() > 0) &&
        ((now - m_engineOnSince) >= kEngineCatchConfirm);

    // Track manual L1 + O starter command edges:
    //  - Pressing while engine is already running is a shutoff command (never falsely crank).
    //  - Pressing from full power-off (electric=false) ignores brief (<220ms) ACC-only taps.
    //  - Holding while electricity is ON engages subtle starter cranking immediately until the engine catches or release.
    if (starterBtnHeld && !m_prevStarterBtn) {
        m_starterBtnSince = now;
        m_suppressBtnCrankUntilRelease = m_prevEngineEnabled || veh.engineEnabled ||
                                         (m_stage == StarterStage::Running) ||
                                         (m_stage == StarterStage::CatchLurch);
        m_btnPressedWithElecOff = !m_prevElectric;
    } else if (!starterBtnHeld) {
        m_suppressBtnCrankUntilRelease = false;
        m_btnPressedWithElecOff = false;
        m_starterBtnSince = std::chrono::steady_clock::time_point{};
    }

    const bool heldPastAccTap = !m_btnPressedWithElecOff ||
                                (m_starterBtnSince.time_since_epoch().count() > 0 &&
                                 (now - m_starterBtnSince) >= std::chrono::milliseconds(220));
    const bool manualBtnCrank = starterBtnHeld && !m_suppressBtnCrankUntilRelease &&
                                veh.electricEnabled && !engineConfirmedRunning && heldPastAccTap;

    // Fallback for keyboard 'E' users (stationary truck, engine not running, not coasting down after shutoff, RPM rising > 20)
    const bool keyboardFlywheelCrank = !starterBtnHeld && !m_waitForZeroRpmAfterShutoff &&
                                       veh.electricEnabled && !veh.engineEnabled &&
                                       (veh.speedKmh < 3.0f) && (veh.rpm > 20.0f);

    auto startCrankingNow = [&]() {
        m_stage = StarterStage::Cranking;
        m_crankStart = now;
        m_crankLastSignal = now;
        m_crankWear01 = std::clamp(veh.wearEngine / 0.45f, 0.0f, 1.0f);
        m_kickPeriodSec = 0.21f + 0.09f * m_crankWear01;
        m_nextKickAtSec = 0.0f;
        m_kickEnd = std::chrono::steady_clock::time_point{};
    };

    auto startCatchThumpNow = [&]() {
        m_stage = StarterStage::CatchLurch;
        m_lurchStart = now;
        m_lurchEnd = now + kCatchThumpDuration;
    };

    switch (m_stage) {
        case StarterStage::IdleOff: {
            if (engineConfirmedRunning) {
                startCatchThumpNow();
            } else if (veh.electricEnabled && (manualBtnCrank || keyboardFlywheelCrank)) {
                startCrankingNow();
            }
            break;
        }
        case StarterStage::Cranking: {
            if (!veh.electricEnabled) {
                m_stage = StarterStage::IdleOff;
                break;
            }
            if (engineConfirmedRunning) {
                startCatchThumpNow();
                break;
            }
            if (manualBtnCrank || keyboardFlywheelCrank) {
                m_crankLastSignal = now;
            }
            const float crankElapsed = std::chrono::duration<float>(now - m_crankStart).count();
            const float sinceSignal = std::chrono::duration<float>(now - m_crankLastSignal).count();

            // Hard anti-stuck exit: release stops within 80ms; 4.0s safety timeout latches suppression until button re-press
            if (crankElapsed > 4.0f) {
                m_stage = StarterStage::IdleOff;
                if (starterBtnHeld) m_suppressBtnCrankUntilRelease = true;
                m_waitForZeroRpmAfterShutoff = true;
            } else if (sinceSignal > 0.08f) {
                m_stage = StarterStage::IdleOff;
            }
            break;
        }
        case StarterStage::CatchLurch: {
            if (!veh.electricEnabled || !veh.engineEnabled) {
                m_stage = StarterStage::IdleOff;
            } else if (now >= m_lurchEnd) {
                m_stage = StarterStage::Running;
            }
            break;
        }
        case StarterStage::Running: {
            if (!veh.electricEnabled || !veh.engineEnabled) {
                m_stage = StarterStage::IdleOff;
            }
            break;
        }
    }

    m_prevElectric = veh.electricEnabled;
    m_prevEngineEnabled = veh.engineEnabled;
    m_prevStarterBtn = starterBtnHeld;
    res.stage = m_stage;

    // Output haptics according to current stage
    if (m_stage == StarterStage::Cranking) {
        if (cfg.enableStarter && cfg.starterIntensity > 0.0f) {
            const float crankElapsed = std::chrono::duration<float>(now - m_crankStart).count();
            if (crankElapsed >= m_nextKickAtSec) {
                m_kickStart = now;
                m_kickEnd = now + std::chrono::milliseconds(95);
                m_nextKickAtSec = crankElapsed + m_kickPeriodSec;
                const float accelStep = 0.025f - 0.010f * m_crankWear01;
                const float minPeriod = 0.140f + 0.030f * m_crankWear01;
                m_kickPeriodSec = std::max(minPeriod, m_kickPeriodSec - accelStep);
            }
            const float s = mathu::SliderWithFloor(cfg.starterIntensity, 0.22f);
            // Subtle starter-motor bed between gentle compression ticks
            res.bodyPulse.left01 = 0.07f * s;
            res.bodyPulse.right01 = 0.10f * s;
            res.bodyPulse.freqHz = 56.0f;
            if (now < m_kickEnd) {
                const float prog = std::chrono::duration<float>(now - m_kickStart).count() / 0.095f;
                const float audioBoost = (cfg.enableAudioSync && audio.captureReady) ? audio.transient01 : 0.0f;
                const MotorPulse kick = SampleCrankKick(prog, m_crankWear01, cfg.starterIntensity, audioBoost);
                res.bodyPulse.left01 = std::max(res.bodyPulse.left01, kick.left01);
                res.bodyPulse.right01 = std::max(res.bodyPulse.right01, kick.right01);
                res.bodyPulse.freqHz = kick.freqHz;
            }
        }
        return res;
    }

    if (m_stage == StarterStage::CatchLurch) {
        if (cfg.enableStarter && cfg.starterIntensity > 0.0f) {
            const float elapsedSec = std::chrono::duration<float>(now - m_lurchStart).count();
            res.bodyPulse = SampleCatchBassLurch(elapsedSec, 0.24f, cfg.starterIntensity);
        }
        return res;
    }

    if (m_stage == StarterStage::Running && veh.engineEnabled) {
        res.bodyPulse = ComputeRunningEngine(veh.rpm, veh.rpmMax, effThr, audio, cfg, dt);

        // High-RPM Rev-Limiter Chop (strictly >= 2600 RPM AND active throttle > 0.05)
        if (cfg.enableHighRpm && cfg.highRpmIntensity > 0.0f && veh.rpm >= 2600.0f && effThr > 0.05f) {
            const float sHigh = mathu::Slider01(cfg.highRpmIntensity);
            m_chopPhase = std::fmod(m_chopPhase + dt * 12.0f, 1.0f);
            if (m_chopPhase < 0.50f) {
                const float chop01 = 0.26f * sHigh;
                res.bodyPulse.left01 = std::max(res.bodyPulse.left01, chop01);
                res.bodyPulse.right01 = std::max(res.bodyPulse.right01, 0.85f * chop01);
                res.bodyPulse.freqHz = 92.0f;
            }

            const uint8_t r2Force = ScaleSafeForce(0.85f, cfg.highRpmIntensity);
            if (r2Force > 0) {
                res.highRpmTriggerActive = true;
                res.rightTriggerHighRpm.effectType = DS5W::TriggerEffectType::EffectEx;
                res.rightTriggerHighRpm.EffectEx.startPosition = 1;
                res.rightTriggerHighRpm.EffectEx.keepEffect = true;
                res.rightTriggerHighRpm.EffectEx.beginForce = r2Force;
                res.rightTriggerHighRpm.EffectEx.middleForce = r2Force;
                res.rightTriggerHighRpm.EffectEx.endForce = r2Force;
                res.rightTriggerHighRpm.EffectEx.frequency = 16;
            }
        } else {
            m_chopPhase = 0.0f;
        }
    }

    return res;
}

MotorPulse StarterEngineEffect::EvaluateEnginePreview(float elapsedSec, const AppSettings& cfg, float dt) {
    if (elapsedSec < 0.03f) {
        m_rpmPrimed = false;
        m_firingPhase = 0.0f;
    }
    float simRpm = 600.0f;
    float simThr = 0.0f;
    if (elapsedSec < 0.85f) {
        simRpm = 600.0f;
        simThr = 0.0f;
    } else if (elapsedSec < 2.15f) {
        const float u = mathu::Clamp01((elapsedSec - 0.85f) / 1.30f);
        simRpm = 600.0f + u * 1250.0f;
        simThr = 1.0f;
    } else {
        simRpm = 1300.0f;
        simThr = 0.25f;
    }
    AudioSyncMetrics noAudio{};
    return ComputeRunningEngine(simRpm, 2400.0f, simThr, noAudio, cfg, dt);
}

MotorPulse StarterEngineEffect::EvaluateAudioSyncPreview(float elapsedSec, const AppSettings& cfg, float dt) {
    if (!cfg.enableAudioSync || cfg.audioSyncStrength <= 0.0f) return MotorPulse{};
    if (elapsedSec < 0.03f) {
        m_rpmPrimed = false;
        m_firingPhase = 0.0f;
    }
    const float u = mathu::Clamp01(elapsedSec / 3.0f);
    const float swell = mathu::HalfSine(u);
    const float simRpm = 900.0f + 950.0f * swell;
    const float simThr = 0.35f + 0.65f * swell;

    AudioSyncMetrics simAudio{};
    simAudio.captureReady = true;
    simAudio.ets2ProcessAudioDetected = true;
    simAudio.lowBand01 = 0.35f + 0.65f * swell;
    simAudio.midBand01 = 0.25f + 0.60f * swell;
    simAudio.transient01 = (elapsedSec < 0.25f) ? 0.80f : (0.30f * swell);
    simAudio.estFundamentalHz = 44.0f + 38.0f * swell;

    AppSettings previewCfg = cfg;
    previewCfg.enableEngine = true;
    previewCfg.engineIntensity = std::max(45.0f, cfg.engineIntensity);
    return ComputeRunningEngine(simRpm, 2400.0f, simThr, simAudio, previewCfg, dt);
}

MotorPulse StarterEngineEffect::EvaluateStarterPreview(float elapsedSec, float sliderPercent) {
    if (sliderPercent <= 0.0f) return MotorPulse{};
    const float s = mathu::SliderWithFloor(sliderPercent, 0.22f);
    static constexpr float kKickStarts[] = {0.020f, 0.230f, 0.425f, 0.605f, 0.770f};
    static constexpr float kKickDur = 0.095f;
    if (elapsedSec >= 0.01f && elapsedSec < 0.92f) {
        MotorPulse out{0.07f * s, 0.10f * s, 56.0f};
        for (float ks : kKickStarts) {
            if (elapsedSec >= ks && elapsedSec < ks + kKickDur) {
                const MotorPulse kick = SampleCrankKick((elapsedSec - ks) / kKickDur, 0.15f, sliderPercent, 0.0f);
                out.left01 = std::max(out.left01, kick.left01);
                out.right01 = std::max(out.right01, kick.right01);
                out.freqHz = kick.freqHz;
                break;
            }
        }
        return out;
    }
    if (elapsedSec >= 0.92f && elapsedSec < 1.16f) {
        return SampleCatchBassLurch(elapsedSec - 0.92f, 0.24f, sliderPercent);
    }
    return MotorPulse{};
}

StarterEngineEffect::Result StarterEngineEffect::EvaluateHighRpmPreview(float elapsedSec, float sliderPercent) {
    Result res{};
    res.rightTriggerHighRpm.effectType = DS5W::TriggerEffectType::Off;
    const float s = mathu::Slider01(sliderPercent);
    if (s <= 0.0f) return res;

    const uint8_t r2Force = ScaleSafeForce(0.85f, sliderPercent);
    if (r2Force > 0) {
        res.highRpmTriggerActive = true;
        res.rightTriggerHighRpm.effectType = DS5W::TriggerEffectType::EffectEx;
        res.rightTriggerHighRpm.EffectEx.startPosition = 1;
        res.rightTriggerHighRpm.EffectEx.keepEffect = true;
        res.rightTriggerHighRpm.EffectEx.beginForce = r2Force;
        res.rightTriggerHighRpm.EffectEx.middleForce = r2Force;
        res.rightTriggerHighRpm.EffectEx.endForce = r2Force;
        res.rightTriggerHighRpm.EffectEx.frequency = 16;
    }
    if (std::fmod(elapsedSec * 12.0f, 1.0f) < 0.50f) {
        res.bodyPulse.left01 = 0.26f * s;
        res.bodyPulse.right01 = 0.22f * s;
        res.bodyPulse.freqHz = 92.0f;
    }
    return res;
}
