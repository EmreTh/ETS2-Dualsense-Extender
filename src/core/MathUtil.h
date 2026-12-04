#pragma once

#include <algorithm>
#include <cmath>
#include <cstdint>

namespace mathu {

constexpr float kPi = 3.14159265358979f;
constexpr float kTwoPi = 6.28318530717959f;

inline float Clamp01(float v) { return std::clamp(v, 0.0f, 1.0f); }

inline float Lerp(float a, float b, float t) { return a + (b - a) * t; }

// Half-sine envelope over u in [0,1); 0 outside.
inline float HalfSine(float u) {
    if (u < 0.0f || u >= 1.0f) return 0.0f;
    return std::sin(u * kPi);
}

// Fast attack, smooth exponential-like decay envelope for impacts (u in [0,1)).
inline float ImpactEnv(float u, float attackFrac = 0.12f) {
    if (u < 0.0f || u >= 1.0f) return 0.0f;
    if (u < attackFrac) return u / attackFrac;
    const float d = (u - attackFrac) / (1.0f - attackFrac);
    return (1.0f - d) * (1.0f - d);
}

// Slider (0..100 %) to linear 0..1.
inline float Slider01(float percent) { return Clamp01(percent / 100.0f); }

// Perceptual slider curve: 0 stays exactly 0, low values stay genuinely low.
inline float SliderCurve(float percent, float exponent) {
    const float s = Slider01(percent);
    if (s <= 0.0f) return 0.0f;
    return std::pow(s, exponent);
}

// Slider curve with a perceptual floor so that any non-zero setting is actually felt.
inline float SliderWithFloor(float percent, float floor01) {
    const float s = Slider01(percent);
    if (s <= 0.0f) return 0.0f;
    return floor01 + (1.0f - floor01) * s;
}

// Deterministic xorshift RNG (testable, no global state).
struct Rng {
    uint32_t state = 0x9E3779B9u;
    explicit Rng(uint32_t seed = 0x9E3779B9u) : state(seed ? seed : 0x9E3779B9u) {}
    float Next01() {
        state ^= state << 13;
        state ^= state >> 17;
        state ^= state << 5;
        return static_cast<float>(state & 0xFFFFFFu) / 16777216.0f;
    }
};

} // namespace mathu
