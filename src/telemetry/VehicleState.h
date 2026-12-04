#pragma once

#include <cstdint>
#include <string>

struct VehicleState {
    bool connected = false;
    bool sdkActive = false;
    bool paused = false;
    bool frameStale = true;
    bool ets2InForeground = false;

    uint64_t simulatedTime = 0;
    uint32_t ets2ProcessId = 0;

    float speedMs = 0.0f;
    float speedKmh = 0.0f;
    float speedLimitMs = 0.0f;
    float speedLimitKmh = 0.0f;
    bool cruiseControl = false;
    float cruiseControlSpeedKmh = 0.0f;
    float rpm = 0.0f;
    float rpmMax = 2400.0f;

    int gear = 0;
    int displayedGear = 0;
    int forwardGearCount = 12;
    int reverseGearCount = 2;

    float gameThrottle = 0.0f;
    float userThrottle = 0.0f;
    float gameBrake = 0.0f;
    float gameClutch = 0.0f;

    bool parkBrake = false;
    bool electricEnabled = false;
    bool engineEnabled = false;
    float batteryVoltage = 24.0f;

    float wearEngine = 0.0f;
    float wearTransmission = 0.0f;
    float totalDamageSum = 0.0f;

    float airPressurePsi = 120.0f;
    float airPressureWarnPsi = 65.0f;
    bool airPressureWarning = false;
    bool airPressureEmergency = false;
    float brakeTemperatureC = 20.0f;

    float fuelRatio = 1.0f;
    float fuelLiters = 500.0f;
    float fuelCapacityLiters = 1000.0f;
    bool fuelWarning = false;
    float waterTemperatureC = 80.0f;
    float oilPressurePsi = 50.0f;
    bool waterTempWarning = false;
    bool oilPressureWarning = false;

    bool blinkerLeftActive = false;
    bool blinkerRightActive = false;
    bool blinkerLeftOn = false;
    bool blinkerRightOn = false;
    bool lightsHazard = false;

    bool fined = false;
    std::string fineOffence;
    bool tollgate = false;
    bool ferry = false;
    bool train = false;
    bool jobDelivered = false;
    bool jobCancelled = false;
    bool refueling = false;
    bool refuelPayed = false;
    bool trailerAttached = false;

    uint32_t gameTimeMinutes = 0;
    int restStopMinutes = 0;

    float accelX = 0.0f;
    float accelY = 0.0f;
    float accelZ = 0.0f;
    float localForwardVelMs = 0.0f;
    float angAccelX = 0.0f;
    float angAccelZ = 0.0f;

    uint32_t wheelCount = 4;
    bool wheelOnGround[16]{};
    bool wheelPowered[16]{};
    float wheelRadius[16]{};
    float wheelVelocity[16]{};
    float wheelSuspDeflection[16]{};
    float wheelLift[16]{};
    std::string wheelSubstance[16]{};

    bool ActiveForHaptics() const {
        return connected && sdkActive && !paused && !frameStale && ets2InForeground;
    }

    float EffectiveThrottle() const {
        return (userThrottle > gameThrottle) ? userThrottle : gameThrottle;
    }
};
