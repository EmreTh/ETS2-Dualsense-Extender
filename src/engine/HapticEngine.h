#pragma once

#include <atomic>
#include <mutex>
#include <thread>
#include "audio/AudioSyncEngine.h"
#include "core/HapticTypes.h"
#include "hal/DualSenseDevice.h"
#include "hal/UsbAudioHaptics.h"
#include "haptics/HapticCoordinator.h"
#include "input/ControllerMacroProcessor.h"
#include "telemetry/ScsTelemetryReader.h"

class HapticEngine {
public:
    static HapticEngine& Instance();

    void Start();
    void Stop();
    void EmergencyResetController(bool nonBlocking = false);

    void TriggerTestEffect(TestEffectType type);
    void TriggerColorPreview(LedColorRole role, bool solidDragPreview = false);

    RuntimeSnapshot GetSnapshot() const;

private:
    HapticEngine() = default;
    ~HapticEngine();

    HapticEngine(const HapticEngine&) = delete;
    HapticEngine& operator=(const HapticEngine&) = delete;

    void WorkerLoop();

    std::atomic<bool> m_running{false};
    std::thread m_worker;

    mutable std::mutex m_cmdMutex;
    TestEffectType m_pendingTest = TestEffectType::None;
    bool m_hasPendingTest = false;
    bool m_hasPendingColorPreview = false;
    LedColorRole m_pendingColorRole = LedColorRole::Tollgate;
    bool m_pendingColorSolid = false;

    mutable std::mutex m_snapMutex;
    RuntimeSnapshot m_snapshot{};

    ScsTelemetryReader m_telemetry;
    DualSenseDevice m_controller;
    AudioSyncEngine m_audioSync;
    UsbAudioHaptics m_usbAudio;
    HapticCoordinator m_coordinator;
    ControllerMacroProcessor m_macroProcessor;
};
