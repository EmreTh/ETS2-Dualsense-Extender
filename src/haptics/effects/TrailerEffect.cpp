#include "haptics/effects/TrailerEffect.h"
#include "core/MathUtil.h"

void TrailerEffect::Reset() {
    m_hasPrev = false;
    m_prevAttached = false;
    m_mode = Mode::None;
    m_startTime = std::chrono::steady_clock::time_point{};
}

MotorPulse TrailerEffect::SampleWaveform(Mode mode, float elapsedMs, float sliderPercent) {
    MotorPulse out{};
    const float scale = mathu::SliderWithFloor(sliderPercent, 0.22f);
    if (scale <= 0.0f || elapsedMs < 0.0f || mode == Mode::None) {
        return out;
    }

    if (mode == Mode::Attaching) {
        // Controlled two-stage fifth-wheel lock (210ms total):
        //  0..65ms   : Crisp metallic kingpin latch click (Right-dominant, immediate onset on frame 0)
        //  65..105ms : Mechanical travel gap (0)
        //  105..210ms: Firm, non-violent chassis settle thud (Left-dominant, max ~0.65 * cap)
        if (elapsedMs < 65.0f) {
            const float env = 0.45f + 0.55f * mathu::HalfSine(elapsedMs / 65.0f);
            out.left01 = 0.28f * scale * env;
            out.right01 = 0.54f * scale * env;
            out.freqHz = 95.0f;
        } else if (elapsedMs >= 105.0f && elapsedMs < 210.0f) {
            const float u = (elapsedMs - 105.0f) / 105.0f;
            const float env = 0.52f + 0.48f * mathu::HalfSine(u);
            out.left01 = 0.65f * scale * env;
            out.right01 = 0.36f * scale * env;
            out.freqHz = 44.0f;
        }
    } else if (mode == Mode::Detaching) {
        // Distinct fifth-wheel uncoupling & air release (175ms total):
        //  0..55ms  : Release handle unlatch click (Right motor, immediate onset on frame 0)
        //  55..85ms : Brief gap
        //  85..175ms: Lighter suspension unweight settle (Left + Right)
        if (elapsedMs < 55.0f) {
            const float env = 0.45f + 0.55f * mathu::HalfSine(elapsedMs / 55.0f);
            out.left01 = 0.16f * scale * env;
            out.right01 = 0.50f * scale * env;
            out.freqHz = 110.0f;
        } else if (elapsedMs >= 85.0f && elapsedMs < 175.0f) {
            const float u = (elapsedMs - 85.0f) / 90.0f;
            const float env = 0.52f + 0.48f * mathu::HalfSine(u);
            out.left01 = 0.44f * scale * env;
            out.right01 = 0.30f * scale * env;
            out.freqHz = 52.0f;
        }
    }

    return out;
}

MotorPulse TrailerEffect::Evaluate(const VehicleState& veh, const AppSettings& cfg, std::chrono::steady_clock::time_point now) {
    if (!veh.ActiveForHaptics()) {
        if (veh.connected) {
            m_prevAttached = veh.trailerAttached;
            m_hasPrev = true;
        } else {
            m_hasPrev = false;
        }
        m_mode = Mode::None;
        return MotorPulse{};
    }

    if (!m_hasPrev) {
        m_prevAttached = veh.trailerAttached;
        m_hasPrev = true;
    } else if (veh.trailerAttached != m_prevAttached) {
        m_mode = veh.trailerAttached ? Mode::Attaching : Mode::Detaching;
        m_startTime = now;
        m_prevAttached = veh.trailerAttached;
    }

    if (!cfg.enableTrailer || cfg.trailerIntensity <= 0.0f || m_mode == Mode::None) {
        if (!cfg.enableTrailer || cfg.trailerIntensity <= 0.0f) {
            m_mode = Mode::None;
        }
        return MotorPulse{};
    }

    const float elapsedMs = std::chrono::duration<float, std::milli>(now - m_startTime).count();
    const float maxDurMs = (m_mode == Mode::Attaching) ? 210.0f : 175.0f;
    if (elapsedMs >= maxDurMs) {
        m_mode = Mode::None;
        return MotorPulse{};
    }

    return SampleWaveform(m_mode, elapsedMs, cfg.trailerIntensity);
}

MotorPulse TrailerEffect::EvaluatePreview(float elapsedSec, float sliderPercent) {
    const float elapsedMs = elapsedSec * 1000.0f;
    if (elapsedMs >= 50.0f && elapsedMs < 260.0f) {
        return SampleWaveform(Mode::Attaching, elapsedMs - 50.0f, sliderPercent);
    }
    if (elapsedMs >= 1100.0f && elapsedMs < 1275.0f) {
        return SampleWaveform(Mode::Detaching, elapsedMs - 1100.0f, sliderPercent);
    }
    return MotorPulse{};
}
