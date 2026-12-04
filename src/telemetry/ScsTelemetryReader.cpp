#include "telemetry/ScsTelemetryReader.h"
#include "scs-telemetry-common.hpp"

#include <algorithm>
#include <cmath>
#include <cstring>
#include <cwchar>

ScsTelemetryReader::~ScsTelemetryReader() {
    Close();
}

bool ScsTelemetryReader::TryConnect() {
    if (m_pMapView != nullptr) {
        return true;
    }
    m_hMapFile = OpenFileMappingW(FILE_MAP_READ, FALSE, L"Local\\SCSTelemetry");
    if (!m_hMapFile) {
        return false;
    }
    m_pMapView = MapViewOfFile(m_hMapFile, FILE_MAP_READ, 0, 0, SCS_PLUGIN_MMF_SIZE);
    if (!m_pMapView) {
        CloseHandle(m_hMapFile);
        m_hMapFile = nullptr;
        return false;
    }
    return true;
}

void ScsTelemetryReader::Close() {
    if (m_pMapView) {
        UnmapViewOfFile(m_pMapView);
        m_pMapView = nullptr;
    }
    if (m_hMapFile) {
        CloseHandle(m_hMapFile);
        m_hMapFile = nullptr;
    }
    m_hasPrevSimTime = false;
}

bool ScsTelemetryReader::QueryEts2Foreground(uint32_t& outPid) {
    outPid = 0;
    HWND hwnd = GetForegroundWindow();
    if (!hwnd) return false;
    DWORD pid = 0;
    GetWindowThreadProcessId(hwnd, &pid);
    if (pid == 0) return false;

    HANDLE hProc = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, pid);
    if (!hProc) return false;

    wchar_t pathBuf[MAX_PATH]{};
    DWORD sz = MAX_PATH;
    bool isEts2 = false;
    if (QueryFullProcessImageNameW(hProc, 0, pathBuf, &sz)) {
        const wchar_t* fileName = std::wcsrchr(pathBuf, L'\\');
        fileName = fileName ? (fileName + 1) : pathBuf;
        if (_wcsicmp(fileName, L"eurotrucks2.exe") == 0 ||
            _wcsicmp(fileName, L"amtrucks.exe") == 0) {
            isEts2 = true;
            outPid = static_cast<uint32_t>(pid);
        }
    }
    CloseHandle(hProc);
    return isEts2;
}

VehicleState ScsTelemetryReader::Read(std::chrono::steady_clock::time_point now) {
    VehicleState st{};
    uint32_t fgPid = 0;
    st.ets2InForeground = QueryEts2Foreground(fgPid);
    st.ets2ProcessId = fgPid;

    if (!m_pMapView) {
        return st;
    }

    scsTelemetryMap_s raw{};
    std::memcpy(&raw, m_pMapView, sizeof(scsTelemetryMap_s));

    st.connected = true;
    st.sdkActive = raw.sdkActive;
    st.paused = raw.paused;
    st.simulatedTime = raw.simulatedTime;

    if (raw.sdkActive) {
        if (!m_hasPrevSimTime || raw.simulatedTime != m_prevSimTime) {
            m_prevSimTime = raw.simulatedTime;
            m_lastSimTimeChange = now;
            m_hasPrevSimTime = true;
        }
        if (!raw.paused && (now - m_lastSimTimeChange) <= std::chrono::milliseconds(150)) {
            st.frameStale = false;
        }
    }

    st.speedMs = std::abs(raw.truck_f.speed);
    st.speedKmh = st.speedMs * 3.6f;
    st.speedLimitMs = std::max(0.0f, raw.truck_f.speedLimit);
    st.speedLimitKmh = st.speedLimitMs * 3.6f;
    const float rawCcKmh = std::max(0.0f, raw.truck_f.cruiseControlSpeed) * 3.6f;
    st.cruiseControl = raw.truck_b.cruiseControl || (raw.truck_f.cruiseControlSpeed > 0.1f);
    st.cruiseControlSpeedKmh = st.cruiseControl ? rawCcKmh : 0.0f;
    st.rpm = std::max(0.0f, raw.truck_f.engineRpm);
    st.rpmMax = (raw.config_f.engineRpmMax > 500.0f) ? raw.config_f.engineRpmMax : 2400.0f;

    st.gear = raw.truck_i.gear;
    st.displayedGear = raw.truck_i.gearDashboard;
    st.forwardGearCount = (raw.config_ui.gears > 0) ? static_cast<int>(raw.config_ui.gears) : 12;
    st.reverseGearCount = (raw.config_ui.gears_reverse > 0) ? static_cast<int>(raw.config_ui.gears_reverse) : 2;

    st.gameThrottle = std::clamp(raw.truck_f.gameThrottle, 0.0f, 1.0f);
    st.userThrottle = std::clamp(raw.truck_f.userThrottle, 0.0f, 1.0f);
    st.gameBrake = std::clamp(raw.truck_f.gameBrake, 0.0f, 1.0f);
    st.gameClutch = std::clamp(raw.truck_f.gameClutch, 0.0f, 1.0f);

    st.parkBrake = raw.truck_b.parkBrake;
    st.electricEnabled = raw.truck_b.electricEnabled;
    st.engineEnabled = raw.truck_b.engineEnabled;
    st.batteryVoltage = raw.truck_f.batteryVoltage;

    st.wearEngine = std::clamp(raw.truck_f.wearEngine, 0.0f, 1.0f);
    st.wearTransmission = std::clamp(raw.truck_f.wearTransmission, 0.0f, 1.0f);

    float dmg = raw.truck_f.wearEngine +
                raw.truck_f.wearTransmission +
                raw.truck_f.wearCabin +
                raw.truck_f.wearChassis +
                raw.truck_f.wearWheels;
    bool anyTrailerAttached = false;
    for (int ti = 0; ti < 10; ++ti) {
        if (raw.trailer.trailer[ti].com_b.attached) {
            anyTrailerAttached = true;
            dmg += raw.trailer.trailer[ti].com_f.wearChassis +
                   raw.trailer.trailer[ti].com_f.wearWheels +
                   raw.trailer.trailer[ti].com_f.wearBody +
                   raw.trailer.trailer[ti].com_f.cargoDamage;
        }
    }
    st.totalDamageSum = dmg;
    st.trailerAttached = raw.trailer.trailer[0].com_b.attached || anyTrailerAttached;

    st.airPressurePsi = raw.truck_f.airPressure;
    st.airPressureWarnPsi = (raw.config_f.airPressureWarning > 10.0f) ? raw.config_f.airPressureWarning : 65.0f;
    st.airPressureWarning = raw.truck_b.airPressureWarning;
    st.airPressureEmergency = raw.truck_b.airPressureEmergency;
    st.brakeTemperatureC = raw.truck_f.brakeTemperature;

    st.fuelLiters = std::max(0.0f, raw.truck_f.fuel);
    st.fuelCapacityLiters = (raw.config_f.fuelCapacity > 1.0f) ? raw.config_f.fuelCapacity : 1000.0f;
    st.fuelRatio = (raw.config_f.fuelCapacity > 1.0f)
                       ? std::clamp(raw.truck_f.fuel / raw.config_f.fuelCapacity, 0.0f, 1.0f)
                       : 1.0f;
    st.fuelWarning = raw.truck_b.fuelWarning;
    st.waterTemperatureC = raw.truck_f.waterTemperature;
    st.oilPressurePsi = raw.truck_f.oilPressure;
    st.waterTempWarning = raw.truck_b.waterTemperatureWarning;
    st.oilPressureWarning = raw.truck_b.oilPressureWarning;

    st.blinkerLeftActive = raw.truck_b.blinkerLeftActive;
    st.blinkerRightActive = raw.truck_b.blinkerRightActive;
    st.blinkerLeftOn = raw.truck_b.blinkerLeftOn;
    st.blinkerRightOn = raw.truck_b.blinkerRightOn;
    st.lightsHazard = raw.truck_b.lightsHazard;

    st.fined = raw.special_b.fined;
    {
        char fineBuf[33]{};
        std::memcpy(fineBuf, raw.gameplay_s.fineOffence, 32);
        fineBuf[32] = '\0';
        st.fineOffence = fineBuf;
    }
    st.tollgate = raw.special_b.tollgate;
    st.ferry = raw.special_b.ferry;
    st.train = raw.special_b.train;
    st.jobDelivered = raw.special_b.jobDelivered;
    st.jobCancelled = raw.special_b.jobCancelled;
    st.refueling = raw.special_b.refuel;
    st.refuelPayed = raw.special_b.refuelPayed;

    st.gameTimeMinutes = raw.common_ui.time_abs;
    st.restStopMinutes = raw.common_i.restStop;

    // accelerationX/Y/Z holds TRUCK_CHANNEL_local_linear_acceleration (m/s^2),
    // while lv_accelerationX/Y/Z holds TRUCK_CHANNEL_local_linear_velocity (m/s).
    // Per SCS SDK (scssdk_value.h): local +X = right, +Y = up, +Z = backwards -> negate Z for forward velocity (+ = forward, - = backward).
    st.accelX = raw.truck_fv.accelerationX;
    st.accelY = raw.truck_fv.accelerationY;
    st.accelZ = raw.truck_fv.accelerationZ;
    st.localForwardVelMs = -raw.truck_fv.lv_accelerationZ;
    st.angAccelX = (std::abs(raw.truck_fv.aa_accelerationX) > std::abs(raw.truck_fv.av_accelerationX))
                       ? raw.truck_fv.aa_accelerationX
                       : raw.truck_fv.av_accelerationX;
    st.angAccelZ = (std::abs(raw.truck_fv.aa_accelerationZ) > std::abs(raw.truck_fv.av_accelerationZ))
                       ? raw.truck_fv.aa_accelerationZ
                       : raw.truck_fv.av_accelerationZ;

    st.wheelCount = std::min<uint32_t>(16u, (raw.config_ui.truckWheelCount > 0) ? raw.config_ui.truckWheelCount : 6u);
    for (uint32_t w = 0; w < st.wheelCount; ++w) {
        st.wheelOnGround[w] = raw.truck_b.truck_wheelOnGround[w];
        st.wheelPowered[w] = raw.config_b.truckWheelPowered[w];
        st.wheelRadius[w] = (raw.config_f.truckWheelRadius[w] > 0.1f) ? raw.config_f.truckWheelRadius[w] : 0.52f;
        st.wheelVelocity[w] = raw.truck_f.truck_wheelVelocity[w];
        st.wheelSuspDeflection[w] = raw.truck_f.truck_wheelSuspDeflection[w];
        st.wheelLift[w] = raw.truck_f.truck_wheelLift[w];

        const uint32_t subIdx = raw.truck_ui.truck_wheelSubstance[w];
        if (subIdx < SUBSTANCE_SIZE && raw.substances.substance[subIdx][0] != '\0') {
            char buf[stringsize + 1]{};
            std::strncpy(buf, raw.substances.substance[subIdx], stringsize);
            st.wheelSubstance[w] = buf;
        }
    }

    return st;
}
