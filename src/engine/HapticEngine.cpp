#include "engine/HapticEngine.h"
#include "core/AppLogger.h"
#include "input/KeyInjector.h"

#include <chrono>

namespace {
const char* TrigTypeStr(DS5W::TriggerEffectType t) {
    switch (t) {
        case DS5W::TriggerEffectType::Off: return "Off";
        case DS5W::TriggerEffectType::ContinuousResitance: return "Continuous";
        case DS5W::TriggerEffectType::SectionResitance: return "Section";
        case DS5W::TriggerEffectType::EffectEx: return "EffectEx";
        case DS5W::TriggerEffectType::Feedback: return "Feedback";
        default: return "Other";
    }
}

unsigned TrigForceByte(const DS5W::TriggerEffect& fx) {
    switch (fx.effectType) {
        case DS5W::TriggerEffectType::ContinuousResitance: return fx.Continuous.force;
        case DS5W::TriggerEffectType::SectionResitance: return fx.Section.force;
        case DS5W::TriggerEffectType::EffectEx: return fx.EffectEx.beginForce;
        case DS5W::TriggerEffectType::Feedback: return fx.Feedback.strengths[0];
        default: return 0;
    }
}
} // namespace

HapticEngine& HapticEngine::Instance() {
    static HapticEngine instance;
    return instance;
}

HapticEngine::~HapticEngine() {
    Stop();
}

void HapticEngine::Start() {
    bool expected = false;
    if (!m_running.compare_exchange_strong(expected, true)) return;
    m_audioSync.Start();
    m_usbAudio.Start();
    m_worker = std::thread(&HapticEngine::WorkerLoop, this);
}

void HapticEngine::Stop() {
    bool expected = true;
    if (m_running.compare_exchange_strong(expected, false)) {
        if (m_worker.joinable()) {
            m_worker.join();
        }
    }
    m_usbAudio.Stop();
    m_audioSync.Stop();
    KeyInjector::ReleaseAllHeldKeys();
    KeyInjector::WaitIdle(200);
    KeyInjector::Shutdown();
    m_controller.EmergencyReset();
    m_controller.Disconnect();
    m_telemetry.Close();
}

void HapticEngine::EmergencyResetController(bool nonBlocking) {
    KeyInjector::ReleaseAllHeldKeys();
    m_usbAudio.SetActiveCommand(false, 0.0f, 0.0f, 55.0f, 85.0f);
    m_controller.EmergencyReset(nonBlocking);
}

void HapticEngine::TriggerTestEffect(TestEffectType type) {
    std::lock_guard<std::mutex> lock(m_cmdMutex);
    m_pendingTest = type;
    m_hasPendingTest = true;
}

void HapticEngine::TriggerColorPreview(LedColorRole role, bool solidDragPreview) {
    std::lock_guard<std::mutex> lock(m_cmdMutex);
    m_pendingColorRole = role;
    m_pendingColorSolid = solidDragPreview;
    m_hasPendingColorPreview = true;
}

RuntimeSnapshot HapticEngine::GetSnapshot() const {
    std::lock_guard<std::mutex> lock(m_snapMutex);
    return m_snapshot;
}

void HapticEngine::WorkerLoop() {
    auto lastReconnect = std::chrono::steady_clock::now() - std::chrono::seconds(2);
    bool prevCtrlOk = false;
    bool prevTelConn = false;
    bool prevActiveHaptics = false;
    bool prevWriteOk = true;
    auto prevLeftType = DS5W::TriggerEffectType::Off;
    auto prevStarterStage = StarterStage::IdleOff;
    bool prevAbs = false;
    bool prevOvh = false;
    auto lastBrakeLog = std::chrono::steady_clock::time_point{};

    while (m_running.load(std::memory_order_relaxed)) {
        const auto tickStart = std::chrono::steady_clock::now();
        const AppSettings cfg = SettingsStore::Get();

        if (tickStart - lastReconnect > std::chrono::milliseconds(750)) {
            lastReconnect = tickStart;
            if (!m_telemetry.IsConnected()) {
                m_telemetry.TryConnect();
            }
            if (!m_controller.IsConnected()) {
                m_controller.TryConnect();
            }
        }

        {
            std::lock_guard<std::mutex> lock(m_cmdMutex);
            if (m_hasPendingColorPreview) {
                if (!m_pendingColorSolid) {
                    AppLogger::Write("UI", "LED color preview started: role=%d", static_cast<int>(m_pendingColorRole));
                }
                m_coordinator.StartColorPreview(m_pendingColorRole, m_pendingColorSolid, tickStart);
                m_hasPendingColorPreview = false;
            } else if (m_hasPendingTest) {
                AppLogger::Write("UI", "Preview started: type=%d", static_cast<int>(m_pendingTest));
                m_coordinator.StartPreview(m_pendingTest, tickStart);
                m_hasPendingTest = false;
            }
        }

        DS5W::DS5InputState dsIn{};
        const bool controllerOk = m_controller.ReadInput(dsIn);
        const VehicleState veh = m_telemetry.Read(tickStart);
        const AudioSyncMetrics audio = m_audioSync.GetMetrics();
        const UsbAudioStatus usbSt = m_usbAudio.GetStatus();

        HapticCoordinator::TickOutput stepOut = m_coordinator.Step(
            veh, dsIn, controllerOk, audio, usbSt, cfg, tickStart,
            [](int triggerDir, int vkCode) {
                WORD scan = (vkCode != 0)
                                ? static_cast<WORD>(MapVirtualKeyW(static_cast<UINT>(vkCode), MAPVK_VK_TO_VSC))
                                : 0;
                if (scan == 0) {
                    scan = (triggerDir == 2) ? 0x2A : 0x1D;
                }
                KeyInjector::SendShiftTap(scan, static_cast<WORD>(vkCode));
            });

        m_macroProcessor.Evaluate(
            veh, dsIn, controllerOk, cfg, tickStart,
            [](const MacroAction& act) {
                if (act.type == MacroAction::Type::KeyDown) {
                    KeyInjector::SetKeyHeld(act.scanCode, act.vkFallback, act.extendedKey, true);
                } else if (act.type == MacroAction::Type::KeyUp) {
                    KeyInjector::SetKeyHeld(act.scanCode, act.vkFallback, act.extendedKey, false);
                } else {
                    KeyInjector::SendKeyTap(act.scanCode, act.vkFallback, act.extendedKey);
                }
            });

        m_usbAudio.SetActiveCommand(
            stepOut.wantUsbAudioStream,
            stepOut.mixedPulse.left01,
            stepOut.mixedPulse.right01,
            stepOut.mixedPulse.freqHz,
            stepOut.mixedPulse.freqHz * 1.45f);

        bool writeOk = true;
        if (controllerOk) {
            writeOk = m_controller.WriteOutput(stepOut.dsOut);
        }

        if (controllerOk != prevCtrlOk) {
            AppLogger::Write("HW", "DualSense controller %s", controllerOk ? "CONNECTED" : "DISCONNECTED");
            prevCtrlOk = controllerOk;
        }
        if (veh.connected != prevTelConn) {
            AppLogger::Write("TEL", "SCS Telemetry %s", veh.connected ? "CONNECTED" : "DISCONNECTED");
            prevTelConn = veh.connected;
        }
        const bool activeNow = veh.ActiveForHaptics();
        if (activeNow != prevActiveHaptics) {
            AppLogger::Write("TEL", "ActiveForHaptics=%d (sdk=%d paused=%d stale=%d fg=%d)",
                             activeNow ? 1 : 0, veh.sdkActive ? 1 : 0, veh.paused ? 1 : 0,
                             veh.frameStale ? 1 : 0, veh.ets2InForeground ? 1 : 0);
            prevActiveHaptics = activeNow;
        }
        if (writeOk != prevWriteOk) {
            AppLogger::Write("HW", "WriteOutput %s", writeOk ? "RECOVERED" : "FAILED");
            prevWriteOk = writeOk;
        }

        if (activeNow && stepOut.snapshot.starterStage != prevStarterStage) {
            AppLogger::Write("STARTER", "stage %d -> %d (elec=%d eng=%d rpm=%.0f)",
                             static_cast<int>(prevStarterStage),
                             static_cast<int>(stepOut.snapshot.starterStage),
                             veh.electricEnabled ? 1 : 0,
                             veh.engineEnabled ? 1 : 0,
                             veh.rpm);
            prevStarterStage = stepOut.snapshot.starterStage;
        }

        if (activeNow || stepOut.snapshot.activeTest != TestEffectType::None) {
            const auto curLeftType = stepOut.dsOut.leftTriggerEffect.effectType;
            const bool modeChanged = (curLeftType != prevLeftType) ||
                                     (stepOut.snapshot.absActive != prevAbs) ||
                                     (stepOut.snapshot.brakeOverheatActive != prevOvh);
            const bool brakingActive = (dsIn.leftTrigger > 15 || veh.gameBrake > 0.05f);
            if (modeChanged || (brakingActive && (tickStart - lastBrakeLog) >= std::chrono::milliseconds(140))) {
                AppLogger::Write("BRAKE",
                                 "spd=%.1f gear=%d rpm=%.0f eng=%d park=%d l2In=%u l2Fb=%u gBrk=%.2f bTmp=%.1f air=%.1f -> outL=%s(f=%u) abs=%d ovh=%d ctrl=%d wr=%d",
                                 veh.speedKmh, veh.gear, veh.rpm,
                                 veh.engineEnabled ? 1 : 0, veh.parkBrake ? 1 : 0,
                                 static_cast<unsigned>(dsIn.leftTrigger),
                                 static_cast<unsigned>(dsIn.leftTriggerFeedback),
                                 veh.gameBrake, veh.brakeTemperatureC, veh.airPressurePsi,
                                 TrigTypeStr(curLeftType), TrigForceByte(stepOut.dsOut.leftTriggerEffect),
                                 stepOut.snapshot.absActive ? 1 : 0,
                                 stepOut.snapshot.brakeOverheatActive ? 1 : 0,
                                 controllerOk ? 1 : 0, writeOk ? 1 : 0);
                prevLeftType = curLeftType;
                prevAbs = stepOut.snapshot.absActive;
                prevOvh = stepOut.snapshot.brakeOverheatActive;
                lastBrakeLog = tickStart;
            }
        }

        {
            std::lock_guard<std::mutex> lock(m_snapMutex);
            m_snapshot = stepOut.snapshot;
        }

        const auto elapsed = std::chrono::steady_clock::now() - tickStart;
        if (elapsed < std::chrono::milliseconds(16)) {
            std::this_thread::sleep_for(std::chrono::milliseconds(16) - elapsed);
        }
    }
}
