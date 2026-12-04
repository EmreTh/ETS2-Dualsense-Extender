#pragma once

#include <mutex>
#include <DS5W.h>
#include <DS5State.h>

class DualSenseDevice {
public:
    DualSenseDevice() = default;
    ~DualSenseDevice();

    DualSenseDevice(const DualSenseDevice&) = delete;
    DualSenseDevice& operator=(const DualSenseDevice&) = delete;

    bool TryConnect();
    void Disconnect();
    bool IsConnected() const;

    bool ReadInput(DS5W::DS5InputState& outInput);
    bool WriteOutput(DS5W::DS5OutputState& state);

    // Sends 4x neutral output packets with 25ms spacing for reliable USB & DS5 Bridge wireless delivery.
    // Pass nonBlocking=true inside crash handlers to avoid deadlocking if another frozen thread owns m_mutex.
    void EmergencyReset(bool nonBlocking = false);

    static DS5W::DS5OutputState MakeNeutralOutput();

private:
    mutable std::recursive_mutex m_mutex;
    DS5W::DeviceContext m_ctx{};
    bool m_initialized = false;
};
