#include "haptics/effects/SurfaceEffect.h"

#include <algorithm>
#include <cctype>
#include <cmath>

void SurfaceEffect::Reset() {
    m_active = false;
    m_phase = 0.0f;
    m_prevTime = std::chrono::steady_clock::time_point{};
    m_hasPrevSusp = false;
    m_jointEnd = std::chrono::steady_clock::time_point{};
    m_jointCooldownEnd = std::chrono::steady_clock::time_point{};
    m_notUprightSince = std::chrono::steady_clock::time_point{};
    m_lastSurfaceName = "asphalt";
}

static std::string ToLowerAscii(const std::string& s) {
    std::string out = s;
    for (char& c : out) {
        c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    }
    return out;
}

static bool HasSubstr(const std::string& hay, const char* needle) {
    return hay.find(needle) != std::string::npos;
}

SurfaceEffect::SurfaceKind SurfaceEffect::ClassifySubstance(const std::string& substanceName) {
    if (substanceName.empty()) {
        return SurfaceKind::PavedAsphalt;
    }
    const std::string s = ToLowerAscii(substanceName);

    // 1. Lane rumble strips / curbs
    if (HasSubstr(s, "rumble") || HasSubstr(s, "strip") || HasSubstr(s, "kerb") || HasSubstr(s, "curb")) {
        return SurfaceKind::RumbleStrip;
    }

    // 2. Grass / turf / field / mud / forest / soil / offroad
    if (HasSubstr(s, "grass") || HasSubstr(s, "turf") || HasSubstr(s, "field") ||
        HasSubstr(s, "forest") || HasSubstr(s, "mud") || HasSubstr(s, "soil") ||
        HasSubstr(s, "earth") || HasSubstr(s, "lawn") || HasSubstr(s, "moss") ||
        HasSubstr(s, "bush") || HasSubstr(s, "veg") || HasSubstr(s, "offroad") ||
        HasSubstr(s, "off_road") || HasSubstr(s, "shoulder") || HasSubstr(s, "border")) {
        return SurfaceKind::Grass;
    }

    // 3. Gravel / dirt / sand / stone / cobble / wood / snow
    if (HasSubstr(s, "gravel") || HasSubstr(s, "dirt") || HasSubstr(s, "sand") ||
        HasSubstr(s, "rock") || HasSubstr(s, "stone") || HasSubstr(s, "pebble") ||
        HasSubstr(s, "cobble") || HasSubstr(s, "wood") || HasSubstr(s, "timber") ||
        HasSubstr(s, "plank") || HasSubstr(s, "snow") || HasSubstr(s, "ice") ||
        HasSubstr(s, "rough") || HasSubstr(s, "quarry")) {
        return SurfaceKind::GravelDirt;
    }

    // 4. Smooth paved road types
    if (HasSubstr(s, "asphalt") || HasSubstr(s, "road") || HasSubstr(s, "concrete") ||
        HasSubstr(s, "tarmac") || HasSubstr(s, "cement") || HasSubstr(s, "pavement") ||
        HasSubstr(s, "bridge") || HasSubstr(s, "metal") || HasSubstr(s, "default") ||
        HasSubstr(s, "generic") || HasSubstr(s, "none")) {
        return SurfaceKind::PavedAsphalt;
    }

    // Unknown ETS2/mod map material -> treat conservatively as smooth paved road so normal driving never false-rumbles
    return SurfaceKind::PavedAsphalt;
}

void SurfaceEffect::StepSurfacePulses(SurfaceKind kind, float speedMs, float roughness01, float sliderPercent,
                                      std::chrono::steady_clock::time_point now, MotorPulse& ioPulse) {
    const float sliderScale = mathu::SliderWithFloor(sliderPercent, 0.25f);
    const float speedKmh = speedMs * 3.6f;
    if (kind == SurfaceKind::PavedAsphalt || sliderScale <= 0.0f || speedKmh < 2.0f) {
        m_active = false;
        m_phase = 0.0f;
        m_prevTime = now;
        return;
    }

    float dt = 0.016f;
    if (m_active && m_prevTime.time_since_epoch().count() > 0) {
        dt = std::clamp(std::chrono::duration<float>(now - m_prevTime).count(), 0.004f, 0.050f);
    }
    m_active = true;
    m_prevTime = now;

    // Continuous speed-coupled envelope (eliminates constant-rate artificial "tick-tick-tick" gaps at any speed)
    const float speed01 = std::clamp((speedKmh - 2.0f) / 55.0f, 0.0f, 1.0f);
    const float speedGain = 0.04f + 0.96f * std::pow(speed01, 1.25f);

    float phaseRateRad = 5.0f + speedMs * 1.4f;
    float baseLevel = 0.95f;
    float leftShare = 0.65f;
    float freqHz = 42.0f + 22.0f * speed01;
    if (kind == SurfaceKind::RumbleStrip) {
        phaseRateRad = 12.0f + speedMs * 3.6f;
        baseLevel = 0.96f;
        leftShare = 0.48f;
        freqHz = 72.0f + 36.0f * speed01;
    } else if (kind == SurfaceKind::GravelDirt) {
        phaseRateRad = 7.0f + speedMs * 2.1f;
        baseLevel = 0.98f;
        leftShare = 0.56f;
        freqHz = 56.0f + 26.0f * speed01;
    }

    m_phase += dt * phaseRateRad;
    if (m_phase > mathu::kTwoPi * 64.0f) {
        m_phase = std::fmod(m_phase, mathu::kTwoPi * 64.0f);
    }

    const float wave = (kind == SurfaceKind::RumbleStrip)
                           ? (0.82f + 0.18f * std::sin(m_phase))
                           : (0.80f + 0.13f * std::sin(m_phase) + 0.07f * std::cos(m_phase * 1.73f));
    const float terrainMod = (kind == SurfaceKind::RumbleStrip) ? 1.0f : (0.90f + 0.25f * mathu::Clamp01(roughness01));
    const float peak01 = mathu::Clamp01(baseLevel * sliderScale * speedGain * wave * terrainMod);

    ioPulse.left01 = std::max(ioPulse.left01, peak01 * leftShare);
    ioPulse.right01 = std::max(ioPulse.right01, peak01);
    ioPulse.freqHz = freqHz;
}

MotorPulse SurfaceEffect::Evaluate(const VehicleState& veh, const AppSettings& cfg, std::chrono::steady_clock::time_point now) {
    MotorPulse out{};
    if (!veh.ActiveForHaptics()) {
        Reset();
        return out;
    }

    // 1. Compute live suspension deltas across all grounded truck wheels
    float maxSuspDelta = 0.0f;
    float maxLiftDelta = 0.0f;
    const uint32_t wCount = std::min<uint32_t>(16u, veh.wheelCount > 0 ? veh.wheelCount : 4u);

    for (uint32_t w = 0; w < wCount; ++w) {
        const float curSusp = veh.wheelSuspDeflection[w];
        const float curLift = veh.wheelLift[w];
        if (m_hasPrevSusp && veh.wheelOnGround[w]) {
            const float dS = std::abs(curSusp - m_prevSusp[w]);
            const float dL = std::abs(curLift - m_prevLift[w]);
            maxSuspDelta = std::max(maxSuspDelta, dS);
            maxLiftDelta = std::max(maxLiftDelta, dL);
        }
        m_prevSusp[w] = curSusp;
        m_prevLift[w] = curLift;
    }
    const float vertJolt = m_hasPrevSusp ? std::abs(veh.accelY - m_prevVertAccelY) : 0.0f;
    m_prevVertAccelY = veh.accelY;
    m_hasPrevSusp = true;

    // 2. Scan all grounded wheels for highest-priority surface substance & upright check
    SurfaceKind bestKind = SurfaceKind::PavedAsphalt;
    std::string bestName = "asphalt";
    uint32_t groundedCount = 0;
    for (uint32_t w = 0; w < wCount; ++w) {
        if (!veh.wheelOnGround[w]) continue;
        ++groundedCount;
        if (veh.wheelSubstance[w].empty()) continue;
        const SurfaceKind k = ClassifySubstance(veh.wheelSubstance[w]);
        if (static_cast<int>(k) > static_cast<int>(bestKind)) {
            bestKind = k;
            bestName = veh.wheelSubstance[w];
        } else if (bestKind == SurfaceKind::PavedAsphalt && bestName == "asphalt") {
            bestName = veh.wheelSubstance[w];
        }
    }
    m_lastSurfaceName = bestName;

    // Silence road bumps & surface ticks immediately when flipped/airborne (<2 wheels grounded)
    // or once non-upright persists >= 250ms (lying on side/roof)
    const bool frontGrounded = veh.wheelOnGround[0] && veh.wheelOnGround[1];
    const bool uprightOnGround = frontGrounded && (groundedCount >= std::min<uint32_t>(3u, wCount));
    if (groundedCount < 2u) {
        m_active = false;
        m_jointEnd = std::chrono::steady_clock::time_point{};
        if (m_notUprightSince.time_since_epoch().count() == 0) {
            m_notUprightSince = now;
        }
        return out;
    }
    if (!uprightOnGround) {
        if (m_notUprightSince.time_since_epoch().count() == 0) {
            m_notUprightSince = now;
        } else if ((now - m_notUprightSince) >= std::chrono::milliseconds(250)) {
            m_active = false;
            m_jointEnd = std::chrono::steady_clock::time_point{};
            return out;
        }
    } else {
        m_notUprightSince = std::chrono::steady_clock::time_point{};
    }

    // Stationary/parked check
    if (veh.speedKmh < 1.5f || veh.parkBrake) {
        m_active = false;
        return out;
    }

    const float roughness01 = mathu::Clamp01(maxSuspDelta / 0.014f);

    // 3. Off-road / Grass / Gravel / Rumble strip haptics
    if (cfg.enableSurface && cfg.surfaceIntensity > 0.0f) {
        StepSurfacePulses(bestKind, veh.speedMs, roughness01, cfg.surfaceIntensity, now, out);
    } else {
        m_active = false;
    }

    // 4. Crisp Road Expansion Joints & Pothole Bumps (filtered against minor invisible flat-road mesh jitter)
    if (cfg.enableRoadBumps && cfg.roadBumpIntensity > 0.0f && veh.speedMs > 1.2f) {
        const bool jointHit = (maxSuspDelta > 0.022f) ||
                              (maxLiftDelta > 0.018f) ||
                              (maxSuspDelta > 0.014f && vertJolt > 4.50f);
        if (jointHit && now >= m_jointCooldownEnd) {
            m_jointEnd = now + std::chrono::milliseconds(48);
            m_jointCooldownEnd = now + std::chrono::milliseconds(95);
            m_jointSeverity = std::max({
                std::clamp(maxSuspDelta / 0.030f, 0.55f, 1.0f),
                std::clamp(maxLiftDelta / 0.024f, 0.55f, 1.0f),
                std::clamp(vertJolt / 8.0f, 0.55f, 1.0f)
            });
            m_jointHeavy = (maxSuspDelta > 0.035f || vertJolt > 7.5f);
        }

        if (now < m_jointEnd) {
            const float scale = mathu::SliderWithFloor(cfg.roadBumpIntensity, 0.25f);
            const float bumpRight = 0.48f * scale * m_jointSeverity;
            out.right01 = std::max(out.right01, bumpRight);
            if (m_jointHeavy) {
                out.left01 = std::max(out.left01, 0.55f * bumpRight);
            }
            out.freqHz = 78.0f;
        }
    }

    return out;
}

MotorPulse SurfaceEffect::EvaluateSurfacePreview(float elapsedSec, float sliderPercent, std::chrono::steady_clock::time_point now) {
    MotorPulse out{};
    if (elapsedSec < 0.03f) {
        m_active = false;
    }
    SurfaceKind kind = SurfaceKind::Grass;
    if (elapsedSec < 1.35f) {
        kind = SurfaceKind::Grass;
    } else if (elapsedSec < 1.75f) {
        kind = SurfaceKind::PavedAsphalt;
    } else if (elapsedSec < 2.35f) {
        kind = SurfaceKind::RumbleStrip;
    } else {
        kind = SurfaceKind::GravelDirt;
    }
    StepSurfacePulses(kind, 15.0f, 0.65f, sliderPercent, now, out);
    return out;
}

MotorPulse SurfaceEffect::EvaluateRoadBumpPreview(float elapsedSec, float sliderPercent) {
    MotorPulse out{};
    const float scale = mathu::SliderWithFloor(sliderPercent, 0.25f);
    if (scale <= 0.0f) return out;

    static constexpr float kJointTimes[] = {0.15f, 0.32f, 0.95f, 1.12f, 1.85f, 2.35f};
    for (int i = 0; i < 6; ++i) {
        const float dt = elapsedSec - kJointTimes[i];
        if (dt >= 0.0f && dt < 0.050f) {
            const float env = mathu::HalfSine(dt / 0.050f);
            const bool heavy = (i == 2 || i == 5);
            out.right01 = (heavy ? 0.62f : 0.42f) * scale * env;
            out.left01 = heavy ? (0.48f * scale * env) : (0.15f * scale * env);
            out.freqHz = heavy ? 52.0f : 82.0f;
            return out;
        }
    }
    return out;
}
