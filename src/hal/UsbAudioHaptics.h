#pragma once

#include <atomic>
#include <mutex>
#include <thread>
#include "core/HapticTypes.h"

class UsbAudioHaptics {
public:
    UsbAudioHaptics();
    ~UsbAudioHaptics();

    UsbAudioHaptics(const UsbAudioHaptics&) = delete;
    UsbAudioHaptics& operator=(const UsbAudioHaptics&) = delete;

    void Start();
    void Stop();

    void SetActiveCommand(bool enableStream, float left01, float right01, float freqLeftHz, float freqRightHz);
    UsbAudioStatus GetStatus() const;

    // True only when a real 4-channel DualSense audio endpoint is actively streaming VCM waveforms.
    bool IsStreaming4Ch() const { return GetStatus() == UsbAudioStatus::Active4Ch; }

private:
    void RenderLoop();

    std::atomic<bool> m_running{false};
    std::thread m_thread;

    std::atomic<bool> m_wantStream{false};
    std::atomic<float> m_leftAmp{0.0f};
    std::atomic<float> m_rightAmp{0.0f};
    std::atomic<float> m_leftHz{55.0f};
    std::atomic<float> m_rightHz{85.0f};
    std::atomic<int> m_status{static_cast<int>(UsbAudioStatus::DisabledHidMode)};
};
