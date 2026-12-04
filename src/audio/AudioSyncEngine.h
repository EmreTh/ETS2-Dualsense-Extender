#pragma once

#include <atomic>
#include <cstdint>
#include <mutex>
#include <thread>
#include "core/HapticTypes.h"

class AudioSyncEngine {
public:
    AudioSyncEngine();
    ~AudioSyncEngine();

    AudioSyncEngine(const AudioSyncEngine&) = delete;
    AudioSyncEngine& operator=(const AudioSyncEngine&) = delete;

    void Start();
    void Stop();

    // Thread-safe snapshot of latest extracted audio-haptic features.
    AudioSyncMetrics GetMetrics() const;

    // Public DSP entry point (used both by WASAPI loopback thread and by deterministic unit tests).
    void ProcessSamples(const float* interleavedSamples, uint32_t frames, uint32_t channels, uint32_t sampleRate);
    void SetSessionGate(float ets2SessionGain01, float ets2SessionPeak01 = 1.0f);
    void ResetDsp();

private:
    void CaptureLoop();

    struct Biquad {
        float b0 = 0.0f, b1 = 0.0f, b2 = 0.0f;
        float a1 = 0.0f, a2 = 0.0f;
        float z1 = 0.0f, z2 = 0.0f;

        void ConfigureBandpass(float sampleRate, float centerHz, float q);
        float Step(float x);
        void Reset() { z1 = 0.0f; z2 = 0.0f; }
    };

    std::atomic<bool> m_running{false};
    std::thread m_thread;

    mutable std::mutex m_mutex;
    AudioSyncMetrics m_metrics{};
    uint32_t m_configuredRate = 0;
    Biquad m_lowBp{};
    Biquad m_midBp{};
    float m_lowFastEnv = 0.0f;
    float m_lowSlowEnv = 0.0f;
    float m_midEnv = 0.0f;
    float m_transientEnv = 0.0f;
    float m_prevLowSample = 0.0f;
    uint32_t m_zeroCrossCount = 0;
    uint32_t m_sampleCounter = 0;
    float m_estHz = 55.0f;
    float m_ets2SessionGain = 1.0f;
    float m_ets2SessionPeak = 1.0f;
};
