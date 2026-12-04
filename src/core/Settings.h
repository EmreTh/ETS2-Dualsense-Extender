#pragma once

#include <cstdint>
#include <mutex>
#include <string>

enum class Language : int {
    Turkish = 0,
    English = 1,
    German = 2,
    French = 3,
    Spanish = 4,
    Russian = 5,
    Chinese = 6,
    Count
};

const char* LanguageToCode(Language lang);
Language LanguageFromCode(const std::string& code);

// Where body haptics are rendered.
//  Hid      : DualSense HID rumble bytes (USB cable and Pico 2 "DS5 Bridge" dongle).
//  UsbAudio : waveform rendered to the DualSense speaker endpoint channels 3-4 (VCM HD haptics, experimental).
//             Automatically falls back to Hid when the endpoint is unavailable.
enum class HapticOutputMode : int { Hid = 0, UsbAudio = 1 };

struct LedColorRgb {
    uint8_t r = 0;
    uint8_t g = 0;
    uint8_t b = 0;

    bool operator==(const LedColorRgb& o) const { return r == o.r && g == o.g && b == o.b; }
    bool operator!=(const LedColorRgb& o) const { return !(*this == o); }
};

enum class LedColorRole : int {
    RpmLow = 0,
    RpmMid,
    RpmHigh,
    RpmRedline,
    Blinker,
    SpeedLimit,
    FinePrimary,
    FineSecondary,
    Sleep,
    Refuel,
    Tollgate,
    FerryTrain,
    JobDelivered,
    JobCancelled,
    Count
};

struct LedColorScheme {
    LedColorRgb rpmLow       {0, 220, 30};     // 0 - 1000 RPM (#00DC1E)
    LedColorRgb rpmMid       {245, 205, 0};    // 1000 - 2000 RPM (#F5CD00)
    LedColorRgb rpmHigh      {255, 65, 0};     // 2000 - 2600 RPM (#FF4100)
    LedColorRgb rpmRedline   {255, 0, 0};      // > 2600 RPM (#FF0000)
    LedColorRgb blinker      {255, 145, 0};    // Turn signal & hazards (#FF9100)
    LedColorRgb speedLimit   {255, 0, 190};    // Speed limit 2x flash (#FF00BE)
    LedColorRgb finePrimary  {0, 85, 255};     // Traffic fines strobe 1 - Blue (#0055FF)
    LedColorRgb fineSecondary{255, 0, 0};      // Traffic fines strobe 2 - Red (#FF0000)
    LedColorRgb sleep        {95, 45, 255};    // Rest / sleep slow breathing (#5F2DFF)
    LedColorRgb refuel       {0, 225, 175};    // Gas station refuel wave (#00E1AF)
    LedColorRgb tollgate     {0, 206, 255};    // Tollgate pass (#00CEFF)
    LedColorRgb ferryTrain   {20, 120, 255};   // Ferry / Train crossing (#1478FF)
    LedColorRgb jobDelivered {40, 255, 120};   // Job completed / delivered (#28FF78)
    LedColorRgb jobCancelled {255, 45, 55};    // Job cancelled warning (#FF2D37)

    bool operator==(const LedColorScheme& o) const;
    bool operator!=(const LedColorScheme& o) const { return !(*this == o); }
};

LedColorRgb GetLedColor(const LedColorScheme& scheme, LedColorRole role);
void SetLedColor(LedColorScheme& scheme, LedColorRole role, LedColorRgb color);
LedColorRgb GetDefaultLedColor(LedColorRole role);
bool IsLedColorDefault(const LedColorScheme& scheme, LedColorRole role);
void ResetLedColorToDefault(LedColorScheme& scheme, LedColorRole role);
std::string LedColorToHex(LedColorRgb color);
bool ParseHexLedColor(const std::string& text, LedColorRgb& out);

// Single source of truth for every user-facing option. UI edits a copy and commits it through SettingsStore;
// the haptic worker reads an immutable copy each tick. No other global/atomic shadows exist.
struct AppSettings {
    Language language = Language::English;
    bool masterEnable = true;
    HapticOutputMode outputMode = HapticOutputMode::UsbAudio;

    // --- Adaptive triggers -------------------------------------------------
    bool enableBrake = true;        float brakeStiffness = 20.0f;     // L2 brake resistance
    bool enableAbs = true;          float absIntensity = 10.0f;       // L2 ABS vibration
    bool enableAirPressure = true;                                    // brake feel follows air pressure
    bool enableBrakeTemp = true;                                      // progressive L2 thermal fade on sustained brake overheat
    bool enableEngineOffBrake = true; float engineOffBrakeStiffness = 70.0f; // dead-pedal L2 stiffness when engine off
    bool enableIdleTriggerSleep = true;                               // relax L2/R2 trigger motors after 25s idle stop
    bool enableParkBrake = true;    float parkBrakeIntensity = 65.0f; // parking brake lock/release & hold
    bool enableThrottle = true;     float throttleResistance = 20.0f; // R2 throttle resistance
    bool enableCruiseControl = true;                                  // free R2 trigger during cruise control
    bool enableTwoStagePedals = false; float twoStageStiffness = 25.0f; // smooth 0x21 2nd-stage stiffness (0..100%)
    float twoStageSplitPct = 50.0f;                                   // 2nd-stage split point (20%..90%, 10% zones)
    bool enableHillStrain = true;   float hillStrainIntensity = 10.0f;// R2 lugging (<= 550 RPM under load)
    bool enableWheelspin = true;    float wheelspinIntensity = 10.0f; // R2 traction loss
    bool enableShift = true;        float shiftIntensity = 55.0f;     // R1 + R2/L2 clutch shifting
    bool enableL1SingleStep = true;                                   // hold R1 + L1 for +/-1 single-step shift
    int shiftUpSteps = 2;                                             // gears shifted per R1+R2/L2 command (1..3)
    bool enableControllerMacros = true;                               // L1 + Right Stick camera hold/cycle & Menu X/O shortcuts
    bool enableHighRpm = true;      float highRpmIntensity = 15.0f;   // >= 2600 RPM, throttle gated

    // --- Body haptics --------------------------------------------------------
    bool enableEngine = true;       float engineIntensity = 25.0f;    // running engine
    bool enableStarter = true;      float starterIntensity = 35.0f;   // cranking + catch lurch
    bool enableSurface = true;      float surfaceIntensity = 10.0f;   // grass / gravel / rumble strips
    bool enableRoadBumps = true;    float roadBumpIntensity = 10.0f;  // expansion joints / potholes
    bool enableTrailer = true;      float trailerIntensity = 70.0f;   // fifth wheel attach / detach
    bool enableCrash = true;        float crashIntensity = 75.0f;     // single collision thud
    bool enableBlinker = true;      float blinkerIntensity = 55.0f;   // directional signal & hazard relay
    bool enableRefuel = true;       float refuelIntensity = 75.0f;    // refueling liquid-fill haptics

    // --- Audio-haptic sync ---------------------------------------------------
    bool enableAudioSync = true;    float audioSyncStrength = 50.0f;

    // --- LEDs & Alerts -------------------------------------------------------
    bool enableLeds = true;         float lightbarBrightness = 70.0f;
    bool enableSpeedLimitAlert = true;                                // brief flash when exceeding speed limit
    bool enableNotificationLeds = true;                               // tollgate, ferry/train, delivery & police strobe alerts
    bool enableMicWarnings = true;                                    // critical engine/overheat Mic LED
    LedColorScheme ledColors{};

    // --- Shift key bindings (Windows virtual-key codes) ------------------------
    int shiftUpKey = 0xA0;   // VK_LSHIFT
    int shiftDownKey = 0xA2; // VK_LCONTROL
};

bool operator==(const AppSettings& a, const AppSettings& b);
inline bool operator!=(const AppSettings& a, const AppSettings& b) { return !(a == b); }

// JSON (de)serialization, usable without the store (unit tests).
std::string SettingsToJson(const AppSettings& s);
bool SettingsFromJson(const std::string& text, AppSettings& out);

class SettingsStore {
public:
    static AppSettings Get();
    // Commit new settings in memory (cheap). Persisted later by SaveIfDirty()/Save().
    static void Set(const AppSettings& s);
    static uint64_t Revision();

    static bool Load(const std::string& path);
    static bool Save();
    static void SaveIfDirty();

private:
    static std::mutex& Mutex();
    struct State {
        AppSettings settings;
        uint64_t revision = 1;
        uint64_t savedRevision = 0;
        std::string path = "settings.json";
    };
    static State& St();
};
