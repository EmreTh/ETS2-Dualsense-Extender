#include "core/Settings.h"

#include <windows.h>
#include <algorithm>
#include <cctype>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <nlohmann/json.hpp>

namespace {
std::filesystem::path Utf8ToPath(const std::string& utf8) {
    if (utf8.empty()) return {};
    int wlen = MultiByteToWideChar(CP_UTF8, 0, utf8.data(), static_cast<int>(utf8.size()), nullptr, 0);
    if (wlen <= 0) return std::filesystem::path(utf8);
    std::wstring wstr(static_cast<size_t>(wlen), L'\0');
    MultiByteToWideChar(CP_UTF8, 0, utf8.data(), static_cast<int>(utf8.size()), wstr.data(), wlen);
    return std::filesystem::path(wstr);
}

struct LedRoleSpec {
    LedColorRole role;
    const char* jsonKey;
    LedColorRgb LedColorScheme::*member;
};

constexpr LedRoleSpec kLedRoleSpecs[] = {
    {LedColorRole::RpmLow,       "rpmLow",       &LedColorScheme::rpmLow},
    {LedColorRole::RpmMid,       "rpmMid",       &LedColorScheme::rpmMid},
    {LedColorRole::RpmHigh,      "rpmHigh",      &LedColorScheme::rpmHigh},
    {LedColorRole::RpmRedline,   "rpmRedline",   &LedColorScheme::rpmRedline},
    {LedColorRole::Blinker,      "blinker",      &LedColorScheme::blinker},
    {LedColorRole::SpeedLimit,   "speedLimit",   &LedColorScheme::speedLimit},
    {LedColorRole::FinePrimary,  "finePrimary",  &LedColorScheme::finePrimary},
    {LedColorRole::FineSecondary,"fineSecondary",&LedColorScheme::fineSecondary},
    {LedColorRole::Sleep,        "sleep",        &LedColorScheme::sleep},
    {LedColorRole::Refuel,       "refuel",       &LedColorScheme::refuel},
    {LedColorRole::Tollgate,     "tollgate",     &LedColorScheme::tollgate},
    {LedColorRole::FerryTrain,   "ferryTrain",   &LedColorScheme::ferryTrain},
    {LedColorRole::JobDelivered, "jobDelivered", &LedColorScheme::jobDelivered},
    {LedColorRole::JobCancelled, "jobCancelled", &LedColorScheme::jobCancelled},
};

const LedRoleSpec* FindLedSpec(LedColorRole role) {
    for (const auto& sp : kLedRoleSpecs) {
        if (sp.role == role) return &sp;
    }
    return &kLedRoleSpecs[0];
}

nlohmann::json LedSchemeToJson(const LedColorScheme& scheme) {
    nlohmann::json obj = nlohmann::json::object();
    for (const auto& sp : kLedRoleSpecs) {
        obj[sp.jsonKey] = LedColorToHex(scheme.*(sp.member));
    }
    return obj;
}

void LedSchemeFromJson(const nlohmann::json& obj, LedColorScheme& out) {
    if (!obj.is_object()) return;
    for (const auto& sp : kLedRoleSpecs) {
        auto it = obj.find(sp.jsonKey);
        if (it != obj.end() && it->is_string()) {
            LedColorRgb parsed{};
            if (ParseHexLedColor(it->get<std::string>(), parsed)) {
                out.*(sp.member) = parsed;
            }
        }
    }
}
struct LanguageCodeEntry {
    Language lang;
    const char* code;
};

constexpr LanguageCodeEntry kLanguageCodes[] = {
    {Language::Turkish, "tr"},
    {Language::English, "en"},
    {Language::German,  "de"},
    {Language::French,  "fr"},
    {Language::Spanish, "es"},
    {Language::Russian, "ru"},
    {Language::Chinese, "zh"},
};
} // namespace

const char* LanguageToCode(Language lang) {
    for (const auto& entry : kLanguageCodes) {
        if (entry.lang == lang) return entry.code;
    }
    return "en";
}

Language LanguageFromCode(const std::string& code) {
    for (const auto& entry : kLanguageCodes) {
        if (code == entry.code) return entry.lang;
    }
    return Language::English;
}

bool LedColorScheme::operator==(const LedColorScheme& o) const {
    for (const auto& sp : kLedRoleSpecs) {
        if ((this->*(sp.member)) != (o.*(sp.member))) return false;
    }
    return true;
}

LedColorRgb GetLedColor(const LedColorScheme& scheme, LedColorRole role) {
    return scheme.*(FindLedSpec(role)->member);
}

void SetLedColor(LedColorScheme& scheme, LedColorRole role, LedColorRgb color) {
    scheme.*(FindLedSpec(role)->member) = color;
}

LedColorRgb GetDefaultLedColor(LedColorRole role) {
    static const LedColorScheme kDefaults{};
    return kDefaults.*(FindLedSpec(role)->member);
}

bool IsLedColorDefault(const LedColorScheme& scheme, LedColorRole role) {
    return GetLedColor(scheme, role) == GetDefaultLedColor(role);
}

void ResetLedColorToDefault(LedColorScheme& scheme, LedColorRole role) {
    SetLedColor(scheme, role, GetDefaultLedColor(role));
}

std::string LedColorToHex(LedColorRgb color) {
    char buf[16];
    std::snprintf(buf, sizeof(buf), "#%02X%02X%02X",
                  static_cast<unsigned>(color.r),
                  static_cast<unsigned>(color.g),
                  static_cast<unsigned>(color.b));
    return buf;
}

bool ParseHexLedColor(const std::string& text, LedColorRgb& out) {
    std::string cleaned;
    cleaned.reserve(text.size());
    for (unsigned char ch : text) {
        if (ch == '#' || std::isspace(ch)) continue;
        cleaned.push_back(static_cast<char>(ch));
    }
    auto hexDigit = [](char c) -> int {
        if (c >= '0' && c <= '9') return c - '0';
        if (c >= 'a' && c <= 'f') return 10 + (c - 'a');
        if (c >= 'A' && c <= 'F') return 10 + (c - 'A');
        return -1;
    };
    if (cleaned.size() == 3) {
        int r = hexDigit(cleaned[0]), g = hexDigit(cleaned[1]), b = hexDigit(cleaned[2]);
        if (r < 0 || g < 0 || b < 0) return false;
        out = {static_cast<uint8_t>(r * 17), static_cast<uint8_t>(g * 17), static_cast<uint8_t>(b * 17)};
        return true;
    }
    if (cleaned.size() == 6) {
        int d[6];
        for (int i = 0; i < 6; ++i) {
            d[i] = hexDigit(cleaned[i]);
            if (d[i] < 0) return false;
        }
        out = {
            static_cast<uint8_t>((d[0] << 4) | d[1]),
            static_cast<uint8_t>((d[2] << 4) | d[3]),
            static_cast<uint8_t>((d[4] << 4) | d[5])
        };
        return true;
    }
    return false;
}

// X-macro list of every persisted field: one place to add a setting.
#define APP_SETTINGS_BOOL_FIELDS(X) \
    X(masterEnable) \
    X(enableBrake) X(enableAbs) X(enableAirPressure) X(enableBrakeTemp) X(enableEngineOffBrake) X(enableIdleTriggerSleep) X(enableParkBrake) \
    X(enableThrottle) X(enableCruiseControl) X(enableTwoStagePedals) X(enableHillStrain) X(enableWheelspin) X(enableShift) X(enableL1SingleStep) X(enableControllerMacros) X(enableHighRpm) \
    X(enableEngine) X(enableStarter) X(enableSurface) X(enableRoadBumps) X(enableTrailer) X(enableCrash) \
    X(enableBlinker) X(enableRefuel) X(enableAudioSync) \
    X(enableLeds) X(enableSpeedLimitAlert) X(enableNotificationLeds) X(enableMicWarnings)

#define APP_SETTINGS_FLOAT_FIELDS(X) \
    X(brakeStiffness) X(absIntensity) X(engineOffBrakeStiffness) X(parkBrakeIntensity) \
    X(throttleResistance) X(twoStageStiffness) X(twoStageSplitPct) X(hillStrainIntensity) X(wheelspinIntensity) X(shiftIntensity) X(highRpmIntensity) \
    X(engineIntensity) X(starterIntensity) X(surfaceIntensity) X(roadBumpIntensity) X(trailerIntensity) \
    X(crashIntensity) X(blinkerIntensity) X(refuelIntensity) X(audioSyncStrength) X(lightbarBrightness)

#define APP_SETTINGS_INT_FIELDS(X) X(shiftUpKey) X(shiftDownKey) X(shiftUpSteps)

bool operator==(const AppSettings& a, const AppSettings& b) {
#define CMP(f) if (a.f != b.f) return false;
    APP_SETTINGS_BOOL_FIELDS(CMP)
    APP_SETTINGS_FLOAT_FIELDS(CMP)
    APP_SETTINGS_INT_FIELDS(CMP)
#undef CMP
    return a.language == b.language &&
           a.outputMode == b.outputMode &&
           a.ledColors == b.ledColors;
}

std::string SettingsToJson(const AppSettings& s) {
    nlohmann::json j;
    j["schema"] = 2;
    j["language"] = LanguageToCode(s.language);
    j["outputMode"] = (s.outputMode == HapticOutputMode::UsbAudio) ? "usb_audio" : "hid";
#define PUT(f) j[#f] = s.f;
    APP_SETTINGS_BOOL_FIELDS(PUT)
    APP_SETTINGS_FLOAT_FIELDS(PUT)
    APP_SETTINGS_INT_FIELDS(PUT)
#undef PUT
    j["ledColors"] = LedSchemeToJson(s.ledColors);
    return j.dump(4);
}

bool SettingsFromJson(const std::string& text, AppSettings& out) {
    try {
        nlohmann::json j = nlohmann::json::parse(text);
        AppSettings s; // defaults for any missing key
        s.language = LanguageFromCode(j.value("language", std::string("en")));
        s.outputMode = (j.value("outputMode", std::string("usb_audio")) == "hid") ? HapticOutputMode::Hid
                                                                                  : HapticOutputMode::UsbAudio;
#define GET(f) s.f = j.value(#f, s.f);
        APP_SETTINGS_BOOL_FIELDS(GET)
        APP_SETTINGS_FLOAT_FIELDS(GET)
        APP_SETTINGS_INT_FIELDS(GET)
#undef GET
#define CLAMPF(f) s.f = std::clamp(s.f, 0.0f, 100.0f);
        APP_SETTINGS_FLOAT_FIELDS(CLAMPF)
#undef CLAMPF
        s.twoStageSplitPct = std::clamp(static_cast<float>(static_cast<int>((s.twoStageSplitPct + 5.0f) / 10.0f) * 10),
                                        20.0f, 90.0f);
        s.shiftUpSteps = std::clamp(s.shiftUpSteps, 1, 3);
        if (j.contains("ledColors")) {
            LedSchemeFromJson(j["ledColors"], s.ledColors);
        }
        out = s;
        return true;
    } catch (...) {
        return false;
    }
}

std::mutex& SettingsStore::Mutex() {
    static std::mutex m;
    return m;
}

SettingsStore::State& SettingsStore::St() {
    static State st;
    return st;
}

AppSettings SettingsStore::Get() {
    std::lock_guard<std::mutex> lock(Mutex());
    return St().settings;
}

void SettingsStore::Set(const AppSettings& s) {
    std::lock_guard<std::mutex> lock(Mutex());
    if (St().settings != s) {
        St().settings = s;
        ++St().revision;
    }
}

uint64_t SettingsStore::Revision() {
    std::lock_guard<std::mutex> lock(Mutex());
    return St().revision;
}

bool SettingsStore::Load(const std::string& path) {
    std::string text;
    {
        std::ifstream f(Utf8ToPath(path), std::ios::binary);
        if (f.is_open()) {
            std::stringstream ss;
            ss << f.rdbuf();
            text = ss.str();
        }
    }
    AppSettings loaded;
    const bool ok = !text.empty() && SettingsFromJson(text, loaded);
    {
        std::lock_guard<std::mutex> lock(Mutex());
        St().path = path;
        if (ok) St().settings = loaded;
        ++St().revision;
        St().savedRevision = ok ? St().revision : 0;
    }
    if (!ok) Save(); // create a fresh file with defaults
    return ok;
}

bool SettingsStore::Save() {
    AppSettings s;
    std::string path;
    uint64_t rev = 0;
    {
        std::lock_guard<std::mutex> lock(Mutex());
        s = St().settings;
        path = St().path;
        rev = St().revision;
    }
    const std::string text = SettingsToJson(s);
    const std::filesystem::path dstPath = Utf8ToPath(path);
    const std::filesystem::path tmpPath = Utf8ToPath(path + ".tmp");
    {
        std::ofstream f(tmpPath, std::ios::binary | std::ios::trunc);
        if (!f.is_open()) return false;
        f << text;
        if (!f.good()) return false;
    }
    if (!MoveFileExW(tmpPath.c_str(), dstPath.c_str(), MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH)) {
        std::error_code ec;
        std::filesystem::remove(tmpPath, ec);
        return false;
    }
    std::lock_guard<std::mutex> lock(Mutex());
    St().savedRevision = rev;
    return true;
}

void SettingsStore::SaveIfDirty() {
    bool dirty = false;
    {
        std::lock_guard<std::mutex> lock(Mutex());
        dirty = St().revision != St().savedRevision;
    }
    if (dirty) Save();
}
