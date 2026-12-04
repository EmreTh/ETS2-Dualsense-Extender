#include "hal/DualSenseDevice.h"

#include <chrono>
#include <cstring>
#include <thread>

DualSenseDevice::~DualSenseDevice() {
    EmergencyReset();
    Disconnect();
}

DS5W::DS5OutputState DualSenseDevice::MakeNeutralOutput() {
    DS5W::DS5OutputState neutral{};
    std::memset(&neutral, 0, sizeof(neutral));
    neutral.leftTriggerEffect.effectType = DS5W::TriggerEffectType::Off;
    neutral.rightTriggerEffect.effectType = DS5W::TriggerEffectType::Off;
    neutral.leftRumble = 0;
    neutral.rightRumble = 0;
    neutral.microphoneLed = DS5W::MicLed::OFF;
    neutral.disableLeds = false;
    neutral.playerLeds.bitmask = 0;
    neutral.playerLeds.playerLedFade = false;
    neutral.playerLeds.brightness = DS5W::LedBrightness::HIGH;
    neutral.lightbar.r = 0;
    neutral.lightbar.g = 0;
    neutral.lightbar.b = 0;
    return neutral;
}

bool DualSenseDevice::IsConnected() const {
    std::lock_guard<std::recursive_mutex> lock(m_mutex);
    return m_initialized && m_ctx._internal.connected;
}

bool DualSenseDevice::TryConnect() {
    std::lock_guard<std::recursive_mutex> lock(m_mutex);
    if (m_initialized && m_ctx._internal.connected) {
        return true;
    }

    if (m_initialized) {
        if (DS5W_SUCCESS(DS5W::reconnectDevice(&m_ctx))) {
            DS5W::DS5OutputState neutral = MakeNeutralOutput();
            DS5W::setDeviceOutputState(&m_ctx, &neutral);
            return true;
        }
        DS5W::freeDeviceContext(&m_ctx);
        m_initialized = false;
    }

    DS5W::DeviceEnumInfo infos[16]{};
    unsigned int count = 0;
    DS5W_ReturnValue rv = DS5W::enumDevices(infos, 16, &count);
    if ((rv == DS5W_OK || rv == DS5W_E_INSUFFICIENT_BUFFER) && count > 0) {
        if (DS5W_SUCCESS(DS5W::initDeviceContext(&infos[0], &m_ctx))) {
            m_initialized = true;
            DS5W::DS5OutputState neutral = MakeNeutralOutput();
            DS5W::setDeviceOutputState(&m_ctx, &neutral);
            return true;
        }
    }
    return false;
}

void DualSenseDevice::Disconnect() {
    std::lock_guard<std::recursive_mutex> lock(m_mutex);
    if (m_initialized) {
        DS5W::freeDeviceContext(&m_ctx);
        m_initialized = false;
    }
}

bool DualSenseDevice::ReadInput(DS5W::DS5InputState& outInput) {
    std::lock_guard<std::recursive_mutex> lock(m_mutex);
    if (!m_initialized || !m_ctx._internal.connected) {
        return false;
    }
    return DS5W_SUCCESS(DS5W::getDeviceInputState(&m_ctx, &outInput));
}

bool DualSenseDevice::WriteOutput(DS5W::DS5OutputState& state) {
    std::lock_guard<std::recursive_mutex> lock(m_mutex);
    if (!m_initialized || !m_ctx._internal.connected) {
        return false;
    }
    return DS5W_SUCCESS(DS5W::setDeviceOutputState(&m_ctx, &state));
}

void DualSenseDevice::EmergencyReset(bool nonBlocking) {
    std::unique_lock<std::recursive_mutex> lock(m_mutex, std::defer_lock);
    if (nonBlocking) {
        if (!lock.try_lock()) {
            return;
        }
    } else {
        lock.lock();
    }
    if (m_initialized && m_ctx._internal.connected && m_ctx._internal.deviceHandle) {
        DS5W::DS5OutputState neutral = MakeNeutralOutput();
        for (int i = 0; i < 4; ++i) {
            DS5W::setDeviceOutputState(&m_ctx, &neutral);
            std::this_thread::sleep_for(std::chrono::milliseconds(25));
        }
    }
}
