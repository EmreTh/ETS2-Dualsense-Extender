#include "haptics/effects/CrashEffect.h"
#include "core/MathUtil.h"

#include <algorithm>
#include <cmath>

void CrashEffect::Reset() {
    m_prevDamageSum = -1.0f;
    m_prevSpeedMs = 0.0f;
    m_prevHorizAccel = 0.0f;
    m_prevForwardVelMs = 0.0f;
    m_impactScale = 1.0f;
    m_hasPrevSpeed = false;
    m_latched = false;
    m_upright = true;
    m_tipOverMuted = false;
    m_crashDetectedThisTick = false;
    m_ungroundedSince = std::chrono::steady_clock::time_point{};
    m_uprightSince = std::chrono::steady_clock::time_point{};
    m_thudStartTime = std::chrono::steady_clock::time_point{};
    m_thudEndTime = std::chrono::steady_clock::time_point{};
    m_cooldownEndTime = std::chrono::steady_clock::time_point{};
    m_detectCooldownEndTime = std::chrono::steady_clock::time_point{};
}

MotorPulse CrashEffect::EvaluatePreview(float sliderPercent) {
    MotorPulse out{};
    const float s = mathu::Slider01(sliderPercent);
    out.left01 = s;
    out.right01 = 0.80f * s;
    out.freqHz = 38.0f;
    return out;
}

MotorPulse CrashEffect::Evaluate(const VehicleState& veh,
                                 const AppSettings& cfg,
                                 std::chrono::steady_clock::time_point now) {
    m_crashDetectedThisTick = false;
    if (!veh.ActiveForHaptics()) {
        if (!veh.connected) {
            Reset();
        } else {
            // Preserve latched/upright state across Esc / F7 pause menus so tip-over recovery still knows
            m_prevDamageSum = veh.totalDamageSum;
            m_hasPrevSpeed = false;
        }
        return MotorPulse{};
    }

    const uint32_t wCount = std::min<uint32_t>(16u, veh.wheelCount > 0 ? veh.wheelCount : 4u);
    uint32_t grounded = 0;
    for (uint32_t w = 0; w < wCount; ++w) {
        if (veh.wheelOnGround[w]) ++grounded;
    }
    const bool frontGrounded = veh.wheelOnGround[0] && veh.wheelOnGround[1];
    const bool uprightOnGround = frontGrounded && (grounded >= std::min<uint32_t>(3u, wCount));
    m_upright = uprightOnGround;

    if (!uprightOnGround) {
        m_uprightSince = std::chrono::steady_clock::time_point{};
        if (m_ungroundedSince.time_since_epoch().count() == 0) {
            m_ungroundedSince = now;
        }
        const auto ungroundedFor = now - m_ungroundedSince;
        const bool recentThud = (m_thudStartTime.time_since_epoch().count() > 0) &&
                                ((now - m_thudStartTime) <= std::chrono::milliseconds(900));
        // Once tipped over on side/roof, mute repeated ground-scraping impacts until righted upright again.
        if (!m_tipOverMuted &&
            ((ungroundedFor >= std::chrono::milliseconds(200) && recentThud) ||
             ungroundedFor >= std::chrono::milliseconds(1000))) {
            m_tipOverMuted = true;
        }
    } else {
        m_ungroundedSince = std::chrono::steady_clock::time_point{};
        if (m_tipOverMuted) {
            if (m_uprightSince.time_since_epoch().count() == 0) {
                m_uprightSince = now;
            } else if ((now - m_uprightSince) >= std::chrono::milliseconds(600)) {
                m_tipOverMuted = false;
                m_uprightSince = std::chrono::steady_clock::time_point{};
            }
        }
    }
    const bool sustainedTipOver = !uprightOnGround &&
                                  (m_ungroundedSince.time_since_epoch().count() > 0) &&
                                  ((now - m_ungroundedSince) >= std::chrono::milliseconds(150));

    float deltaDmg = 0.0f;
    if (m_prevDamageSum >= 0.0f) {
        deltaDmg = std::max(0.0f, veh.totalDamageSum - m_prevDamageSum);
    }
    m_prevDamageSum = veh.totalDamageSum;

    const float horizAccel = std::hypot(veh.accelX, veh.accelZ);
    const float rotShock = std::hypot(veh.angAccelX, veh.angAccelZ);
    float decelMs2 = 0.0f;
    float accelJerk = 0.0f;
    bool unbrakedImpact = false;
    bool brakedImpact = false;
    bool angularImpact = false;
    bool wallRebound = false;

    if (m_hasPrevSpeed) {
        const float dt = std::chrono::duration<float>(now - m_prevSampleTime).count();
        const float prevKmh = m_prevSpeedMs * 3.6f;
        accelJerk = std::max(0.0f, horizAccel - m_prevHorizAccel);

        if (dt >= 0.004f && dt <= 0.25f) {
            decelMs2 = std::max(0.0f, (m_prevSpeedMs - veh.speedMs) / dt);

            if (veh.gameBrake < 0.35f && (prevKmh > 3.5f || veh.speedKmh > 3.5f)) {
                if (decelMs2 > 7.5f || horizAccel > 8.0f || accelJerk > 7.0f) {
                    unbrakedImpact = true;
                }
            }
            if (prevKmh > 5.0f || veh.speedKmh > 5.0f) {
                // Normal hard braking in ETS2 can briefly spike 8-10 m/s^2 on application;
                // require a true collision-magnitude shock (>12.0 m/s^2 horizAccel or >13.5 m/s^2 decel).
                if (decelMs2 > 13.5f || horizAccel > 12.0f) {
                    brakedImpact = true;
                }
            }
            if (prevKmh > 5.0f && rotShock > 1.8f &&
                (horizAccel > 6.0f || decelMs2 > 5.5f || accelJerk > 5.5f)) {
                angularImpact = true;
            }
            if (m_prevForwardVelMs > 1.1f && veh.localForwardVelMs < -0.15f) {
                wallRebound = true;
            }
        }
    }
    m_prevSpeedMs = veh.speedMs;
    m_prevHorizAccel = horizAccel;
    m_prevForwardVelMs = veh.localForwardVelMs;
    m_prevSampleTime = now;
    m_hasPrevSpeed = true;

    // Ignore tiny resting ground/guardrail micro-scrape ticks when nearly stationary with low shock
    const bool damageSpike = (deltaDmg >= 0.0005f) &&
                             (veh.speedKmh >= 1.5f || horizAccel >= 3.0f || deltaDmg >= 0.004f);
    const bool kinematicImpact = unbrakedImpact || brakedImpact || angularImpact || wallRebound;
    const bool anyCrashEvent = damageSpike || kinematicImpact;

    const bool calmNow = !anyCrashEvent && (horizAccel < 6.0f) && (rotShock < 0.8f);
    if (!calmNow) {
        m_stableSince = now;
    }
    if (m_latched && calmNow && (now - m_stableSince) >= std::chrono::milliseconds(180)) {
        m_latched = false;
    }

    if (!m_tipOverMuted && (anyCrashEvent || sustainedTipOver) && now >= m_detectCooldownEndTime) {
        m_crashDetectedThisTick = true;
        m_detectCooldownEndTime = now + std::chrono::milliseconds(450);
    }

    if (!m_latched && !m_tipOverMuted && anyCrashEvent && now >= m_cooldownEndTime &&
        cfg.enableCrash && cfg.crashIntensity > 0.0f) {
        const float dmgNorm = std::clamp(deltaDmg / 0.012f, 0.0f, 1.0f);
        const float gNorm = std::clamp(std::max({horizAccel, decelMs2, accelJerk}) / 16.0f, 0.0f, 1.0f);
        m_impactScale = std::clamp(0.75f + 0.25f * std::max(dmgNorm, gNorm), 0.75f, 1.0f);
        m_thudStartTime = now;
        m_thudEndTime = now + std::chrono::milliseconds(210);
        m_cooldownEndTime = now + std::chrono::milliseconds(550);
        m_latched = true;
        m_stableSince = now;
        if (!uprightOnGround) {
            m_tipOverMuted = true;
        }
    }

    if (now < m_thudEndTime && cfg.enableCrash && cfg.crashIntensity > 0.0f) {
        const float elapsedMs = std::chrono::duration<float, std::milli>(now - m_thudStartTime).count();
        const float s = mathu::Slider01(cfg.crashIntensity) * m_impactScale;
        MotorPulse out{};
        if (elapsedMs < 90.0f) {
            // Stage 1 (0..90ms): sharp dual-motor collision crunch
            out.left01 = std::clamp(s, 0.0f, 1.0f);
            out.right01 = std::clamp(0.88f * s, 0.0f, 1.0f);
            out.freqHz = 68.0f;
        } else {
            // Stage 2 (90..210ms): deep chassis structural reverberation
            const float decay = std::clamp(1.0f - (elapsedMs - 90.0f) / 120.0f, 0.25f, 1.0f);
            out.left01 = std::clamp(0.92f * s * decay, 0.0f, 1.0f);
            out.right01 = std::clamp(0.55f * s * decay, 0.0f, 1.0f);
            out.freqHz = 38.0f;
        }
        return out;
    }
    return MotorPulse{};
}
