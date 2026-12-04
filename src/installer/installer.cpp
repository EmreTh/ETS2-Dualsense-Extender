#include "installer/installer.h"
#include "core/Settings.h"
#include "i18n/I18n.h"

#include <windows.h>
#include <tlhelp32.h>
#include <shlobj.h>
#include <algorithm>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <regex>
#include <sstream>

namespace fs = std::filesystem;

namespace {
fs::path PathFromUtf8(const std::string& utf8) {
    if (utf8.empty()) return {};
    const int wlen = MultiByteToWideChar(CP_UTF8, 0, utf8.data(), static_cast<int>(utf8.size()), nullptr, 0);
    if (wlen <= 0) return fs::path(utf8);
    std::wstring wstr(static_cast<size_t>(wlen), L'\0');
    MultiByteToWideChar(CP_UTF8, 0, utf8.data(), static_cast<int>(utf8.size()), wstr.data(), wlen);
    return fs::path(wstr);
}

std::string PathToUtf8(const fs::path& p) {
    const std::wstring w = p.wstring();
    if (w.empty()) return {};
    const int u8len = WideCharToMultiByte(CP_UTF8, 0, w.data(), static_cast<int>(w.size()), nullptr, 0, nullptr, nullptr);
    if (u8len <= 0) return p.string();
    std::string out(static_cast<size_t>(u8len), '\0');
    WideCharToMultiByte(CP_UTF8, 0, w.data(), static_cast<int>(w.size()), out.data(), u8len, nullptr, nullptr);
    return out;
}
} // namespace

bool GameInstaller::IsEts2Running() {
    HANDLE hSnapshot = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    if (hSnapshot == INVALID_HANDLE_VALUE) {
        return false;
    }

    PROCESSENTRY32W pe32{};
    pe32.dwSize = sizeof(PROCESSENTRY32W);

    bool running = false;
    if (Process32FirstW(hSnapshot, &pe32)) {
        do {
            if (_wcsicmp(pe32.szExeFile, L"eurotrucks2.exe") == 0) {
                running = true;
                break;
            }
        } while (Process32NextW(hSnapshot, &pe32));
    }

    CloseHandle(hSnapshot);
    return running;
}

static std::string ReadRegistryString(HKEY hRoot, const char* subKey, const char* valueName) {
    HKEY hKey = nullptr;
    if (RegOpenKeyExA(hRoot, subKey, 0, KEY_READ, &hKey) != ERROR_SUCCESS) {
        return "";
    }

    char buffer[MAX_PATH * 2]{};
    DWORD bufferSize = sizeof(buffer);
    DWORD type = 0;
    std::string result;
    if (RegQueryValueExA(hKey, valueName, nullptr, &type, reinterpret_cast<LPBYTE>(buffer), &bufferSize) == ERROR_SUCCESS) {
        if (type == REG_SZ || type == REG_EXPAND_SZ) {
            const size_t maxLen = std::min<size_t>(bufferSize, sizeof(buffer) - 1);
            buffer[maxLen] = '\0';
            result = std::string(buffer);
        }
    }
    RegCloseKey(hKey);
    return result;
}

std::string GameInstaller::AutoDetectEts2Path() {
    std::vector<std::string> candidateSteamRoots;

    std::string regPath1 = ReadRegistryString(HKEY_CURRENT_USER, "Software\\Valve\\Steam", "SteamPath");
    if (!regPath1.empty()) candidateSteamRoots.push_back(regPath1);

    std::string regPath2 = ReadRegistryString(HKEY_LOCAL_MACHINE, "SOFTWARE\\WOW6432Node\\Valve\\Steam", "InstallPath");
    if (!regPath2.empty()) candidateSteamRoots.push_back(regPath2);

    std::string regPath3 = ReadRegistryString(HKEY_LOCAL_MACHINE, "SOFTWARE\\Valve\\Steam", "InstallPath");
    if (!regPath3.empty()) candidateSteamRoots.push_back(regPath3);

    // Common fallback Steam locations on Windows
    candidateSteamRoots.push_back("C:\\Program Files (x86)\\Steam");
    candidateSteamRoots.push_back("C:\\Steam");
    candidateSteamRoots.push_back("D:\\SteamLibrary");
    candidateSteamRoots.push_back("D:\\Steam");

    std::vector<std::string> libraryFolders;
    for (const auto& root : candidateSteamRoots) {
        if (root.empty()) continue;
        libraryFolders.push_back(root);

        fs::path vdfPath = fs::path(root) / "steamapps" / "libraryfolders.vdf";
        if (fs::exists(vdfPath)) {
            std::ifstream vdfFile(vdfPath);
            std::string line;
            std::regex pathRegex("\"path\"\\s+\"([^\"]+)\"");
            while (std::getline(vdfFile, line)) {
                std::smatch match;
                if (std::regex_search(line, match, pathRegex) && match.size() > 1) {
                    std::string libPath = match[1].str();
                    std::string cleaned;
                    for (size_t i = 0; i < libPath.size(); ++i) {
                        if (libPath[i] == '\\' && i + 1 < libPath.size() && libPath[i + 1] == '\\') {
                            cleaned.push_back('\\');
                            ++i;
                        } else {
                            cleaned.push_back(libPath[i]);
                        }
                    }
                    libraryFolders.push_back(cleaned);
                }
            }
        }
    }

    for (const auto& lib : libraryFolders) {
        try {
            fs::path ets2Dir = PathFromUtf8(lib) / "steamapps" / "common" / "Euro Truck Simulator 2";
            fs::path exePath = ets2Dir / "bin" / "win_x64" / "eurotrucks2.exe";
            if (fs::exists(exePath) || fs::exists(ets2Dir / "bin" / "win_x64")) {
                return PathToUtf8(ets2Dir);
            }
            fs::path directEts2 = PathFromUtf8(lib) / "Euro Truck Simulator 2";
            if (fs::exists(directEts2 / "bin" / "win_x64")) {
                return PathToUtf8(directEts2);
            }
        } catch (...) {}
    }

    return "";
}

std::string GameInstaller::DecodeHexProfileName(const std::string& hexStr) {
    if (hexStr.empty() || (hexStr.size() % 2) != 0) {
        return hexStr;
    }
    std::string decoded;
    decoded.reserve(hexStr.size() / 2);
    for (size_t i = 0; i < hexStr.size(); i += 2) {
        char c1 = hexStr[i];
        char c2 = hexStr[i + 1];
        auto isHex = [](char c) {
            return (c >= '0' && c <= '9') || (c >= 'a' && c <= 'f') || (c >= 'A' && c <= 'F');
        };
        if (!isHex(c1) || !isHex(c2)) {
            return hexStr;
        }
        unsigned int byteVal = std::stoul(hexStr.substr(i, 2), nullptr, 16);
        decoded.push_back(static_cast<char>(byteVal));
    }
    return decoded.empty() ? hexStr : decoded;
}

void GameInstaller::HealControlsSiiLegacyKeys(const std::string& controlsSiiPath) {
    try {
        fs::path p = PathFromUtf8(controlsSiiPath);
        if (!fs::exists(p)) return;
        std::ifstream inFile(p);
        std::ostringstream buf;
        buf << inFile.rdbuf();
        std::string content = buf.str();
        inFile.close();

        bool modified = false;
        size_t pos = 0;
        while ((pos = content.find("keyboard.lcontrol", pos)) != std::string::npos) {
            content.replace(pos, 17, "keyboard.lctrl");
            pos += 14;
            modified = true;
        }
        pos = 0;
        while ((pos = content.find("keyboard.rcontrol", pos)) != std::string::npos) {
            content.replace(pos, 17, "keyboard.rctrl");
            pos += 14;
            modified = true;
        }
        if (modified) {
            std::ofstream outFile(p, std::ios::trunc);
            outFile << content;
        }
    } catch (...) {}
}

std::vector<Ets2ProfileEntry> GameInstaller::ScanProfiles() {
    std::vector<Ets2ProfileEntry> result;

    PWSTR docsPathW = nullptr;
    if (FAILED(SHGetKnownFolderPath(FOLDERID_Documents, 0, nullptr, &docsPathW)) || !docsPathW) {
        return result;
    }
    fs::path docsDir(docsPathW);
    CoTaskMemFree(docsPathW);

    const Language lang = SettingsStore::Get().language;
    fs::path ets2Docs = docsDir / "Euro Truck Simulator 2";
    std::vector<std::pair<std::string, fs::path>> profileRoots = {
        {Tr(StrId::ProfileTypeLocal, lang), ets2Docs / "profiles"},
        {Tr(StrId::ProfileTypeSteam, lang), ets2Docs / "steam_profiles"}
    };

    for (const auto& [typeLabel, rootPath] : profileRoots) {
        try {
            if (!fs::exists(rootPath) || !fs::is_directory(rootPath)) continue;
            for (const auto& entry : fs::directory_iterator(rootPath)) {
                if (!entry.is_directory()) continue;
                fs::path folder = entry.path();
                std::string hexName = PathToUtf8(folder.filename());
                std::string readableName = DecodeHexProfileName(hexName);

                Ets2ProfileEntry item;
                item.folderPath = PathToUtf8(folder);
                item.displayName = readableName + " [" + typeLabel + " - " + hexName + "]";
                item.hasBackup = fs::exists(folder / "config.cfg.orig_bak") ||
                                 fs::exists(folder / "controls.sii.orig_bak") ||
                                 fs::exists(folder / "config.cfg.bak") ||
                                 fs::exists(folder / "controls.sii.bak");
                item.hasPrevBackup = fs::exists(folder / "config.cfg.prev_bak") ||
                                     fs::exists(folder / "controls.sii.prev_bak");
                result.push_back(item);

                fs::path ctrlSiiPath = folder / "controls.sii";
                if (!IsEts2Running() && fs::exists(ctrlSiiPath)) {
                    HealControlsSiiLegacyKeys(PathToUtf8(ctrlSiiPath));
                }
            }
        } catch (...) {}
    }

    return result;
}

std::string GameInstaller::VkToEts2KeyName(int vkCode) {
    switch (vkCode) {
        case VK_LSHIFT:   return "lshift";
        case VK_RSHIFT:   return "rshift";
        case VK_LCONTROL: return "lctrl";
        case VK_RCONTROL: return "rctrl";
        case VK_LMENU:    return "lalt";
        case VK_RMENU:    return "ralt";
        case VK_SPACE:    return "space";
        case VK_RETURN:   return "enter";
        case VK_TAB:      return "tab";
        default:          return "lshift";
    }
}

void GameInstaller::EnsureProfileBackups(const std::string& profileFolderPath, std::string* ioLog) {
    const Language lang = SettingsStore::Get().language;
    fs::path profDir = PathFromUtf8(profileFolderPath);
    fs::path configCfg = profDir / "config.cfg";
    fs::path configOrigBak = profDir / "config.cfg.orig_bak";
    fs::path configLegacyBak = profDir / "config.cfg.bak";

    fs::path configLocal = profDir / "config_local.cfg";
    fs::path configLocalOrigBak = profDir / "config_local.cfg.orig_bak";
    fs::path configLocalLegacyBak = profDir / "config_local.cfg.bak";

    fs::path controlsSii = profDir / "controls.sii";
    fs::path controlsOrigBak = profDir / "controls.sii.orig_bak";
    fs::path controlsLegacyBak = profDir / "controls.sii.bak";

    // Save permanent untouched snapshot to .orig_bak (only once, never overwrite)
    // and always save pre-patch .bak backups before modifying config.cfg / controls.sii
    if (!fs::exists(configOrigBak)) {
        if (fs::exists(configLegacyBak)) {
            fs::copy_file(configLegacyBak, configOrigBak);
            if (ioLog) *ioLog += Tr(StrId::InstOkOrigBakCfg, lang);
        } else if (fs::exists(configCfg)) {
            fs::copy_file(configCfg, configOrigBak);
            if (ioLog) *ioLog += Tr(StrId::InstOkOrigBakCfg, lang);
        }
    }
    if (fs::exists(configCfg)) {
        fs::copy_file(configCfg, configLegacyBak, fs::copy_options::overwrite_existing);
        if (ioLog) *ioLog += Tr(StrId::InstOkBakCfg, lang);
    }
    if (!fs::exists(configLocalOrigBak)) {
        if (fs::exists(configLocalLegacyBak)) {
            fs::copy_file(configLocalLegacyBak, configLocalOrigBak);
        } else if (fs::exists(configLocal)) {
            fs::copy_file(configLocal, configLocalOrigBak);
        }
    }
    if (fs::exists(configLocal)) {
        fs::copy_file(configLocal, configLocalLegacyBak, fs::copy_options::overwrite_existing);
    }
    if (!fs::exists(controlsOrigBak)) {
        if (fs::exists(controlsLegacyBak)) {
            fs::copy_file(controlsLegacyBak, controlsOrigBak);
            if (ioLog) *ioLog += Tr(StrId::InstOkOrigBakCtrl, lang);
        } else if (fs::exists(controlsSii)) {
            fs::copy_file(controlsSii, controlsOrigBak);
            if (ioLog) *ioLog += Tr(StrId::InstOkOrigBakCtrl, lang);
        }
    }
    if (fs::exists(controlsSii)) {
        fs::copy_file(controlsSii, controlsLegacyBak, fs::copy_options::overwrite_existing);
        if (ioLog) *ioLog += Tr(StrId::InstOkBakCtrl, lang);
    }
}

static bool CopyFileIfExists(const fs::path& src, const fs::path& dst) {
    if (!fs::exists(src)) return false;
    fs::copy_file(src, dst, fs::copy_options::overwrite_existing);
    return true;
}

static bool SnapshotProfileToPrevBak(const fs::path& profDir, std::string* ioLog, Language lang) {
    bool savedAny = false;
    if (CopyFileIfExists(profDir / "config.cfg", profDir / "config.cfg.prev_bak")) {
        if (ioLog) *ioLog += Tr(StrId::InstOkSavePrevCfg, lang);
        savedAny = true;
    }
    CopyFileIfExists(profDir / "config_local.cfg", profDir / "config_local.cfg.prev_bak");
    if (CopyFileIfExists(profDir / "controls.sii", profDir / "controls.sii.prev_bak")) {
        if (ioLog) *ioLog += Tr(StrId::InstOkSavePrevCtrl, lang);
        savedAny = true;
    }
    return savedAny;
}

struct DualSenseMixBinding {
    const char* mixName;
    const char* expr;
};

static constexpr DualSenseMixBinding kDualSenseManagedMixes[] = {
    // 2-Layer L1 Modifier (L1 = joy.b5, suppressed while R1 clutch = joy.b6 | joy.shoulder_r is held)
    {"cstm_mod_1",    "joy.b5?0 & (!(joy.b6?0 | joy.shoulder_r?0))"},
    {"no_cstm_mod",   "(! cstm_mod_1) & (! cstm_mod_2) & (! cstm_mod_3) & (! cstm_mod_4) & (! cstm_mod_5) & (! cstm_mod_6)"},
    // Freeze right-stick camera look while L1 is held so Extender handles L1+RStick mirrors & camera cycle cleanly
    {"j_look_lr_c",   "no_cstm_mod?0"},
    {"j_look_ud_c",   "no_cstm_mod?0"},
    // Layer 1 (No L1) & Layer 2 (Hold L1): Face Buttons
    {"parkingbrake",  "keyboard.space?0 || modifier(no_cstm_mod?0, joy.b2?0) | semantical.parkingbrake?0"},
    {"attach",        "keyboard.t?0 || modifier(cstm_mod_1?0, joy.b2?0) | semantical.attach?0"},
    {"activate",      "keyboard.enter?0 || modifier(no_cstm_mod?0, joy.b3?0) | semantical.activate?0"},
    {"engine",        "keyboard.e?0 || modifier(cstm_mod_1?0, joy.b3?0) | semantical.engine?0"},
    {"horn",          "keyboard.h?0 || modifier(no_cstm_mod?0, joy.b1?0) | semantical.horn?0"},
    {"airhorn",       "keyboard.n?0 || modifier(cstm_mod_1?0, joy.b1?0) | semantical.airhorn?0"},
    {"lighthorn",     "keyboard.j?0 || modifier(no_cstm_mod?0, joy.b4?0) | semantical.lighthorn?0"},
    {"hblight",       "keyboard.k?0 || modifier(cstm_mod_1?0, joy.b4?0) | semantical.hblight?0"},
    // Layer 1 (No L1) & Layer 2 (Hold L1): D-Pad
    {"lblinker",      "keyboard.lbracket?0 || modifier(no_cstm_mod?0, joy.pov1_left?0) | semantical.lblinker?0"},
    {"cruiectrldec",  "modifier(cstm_mod_1?0, joy.pov1_left?0) | semantical.cruiectrldec?0"},
    {"rblinker",      "keyboard.rbracket?0 || modifier(no_cstm_mod?0, joy.pov1_right?0) | semantical.rblinker?0"},
    {"cruiectrlinc",  "modifier(cstm_mod_1?0, joy.pov1_right?0) | semantical.cruiectrlinc?0"},
    {"flasher4way",   "keyboard.f?0 || modifier(no_cstm_mod?0, joy.pov1_up?0) | semantical.flasher4way?0"},
    {"cruiectrl",     "keyboard.c?0 || modifier(cstm_mod_1?0, joy.pov1_up?0) | semantical.cruiectrl?0"},
    {"light",         "keyboard.l?0 || modifier(no_cstm_mod?0, joy.pov1_down?0) | semantical.light?0"},
    {"beacon",        "keyboard.o?0 || modifier(cstm_mod_1?0, joy.pov1_down?0) | semantical.beacon?0"},
    // Layer 1 (No L1) & Layer 2 (Hold L1): Sticks (L3 / R3)
    // R3 (joy.b12) zooms unconditionally so users can zoom while looking left/right at mirrors (even with L1 held)
    {"wipers",        "keyboard.p?0 || modifier(no_cstm_mod?0, joy.b11?0) | semantical.wipers?0"},
    {"cruiectrlres",  "modifier(cstm_mod_1?0, joy.b11?0) | semantical.cruiectrlres?0"},
    {"camzoom",       "mouse.button_middle?0 || joy.b12?0 | semantical.camzoom?0"},
    {"camreset",      "unbound?0 | semantical.camreset?0"},
    // Smooth animated interior head-turn keys driven by L1 + Right Stick macros
    {"lookleft",      "keyboard.numslash?0 | semantical.lookleft?0"},
    {"lookright",     "keyboard.nummultiply?0 | semantical.lookright?0"},
    {"lookpos1",      "keyboard.num5?0 | semantical.lookpos1?0"},
    // Layer 1 (No L1) & Layer 2 (Hold L1): System / Menu / Advisor / Touchpad / Create
    {"menu",          "keyboard.esc?0 || modifier(no_cstm_mod?0, joy.b10?0) | semantical.menu?0"},
    {"advmouse",      "keyboard.f1?0 || modifier(cstm_mod_1?0, joy.b10?0) | semantical.advmouse?0"},
    {"navmap",        "keyboard.m?0 || modifier(no_cstm_mod?0, joy.b14?0) | semantical.navmap?0"},
    {"display",       "keyboard.i?0 || modifier(cstm_mod_1?0, joy.b14?0) | semantical.display?0"},
    {"showhud",       "keyboard.f3?0 || modifier(no_cstm_mod?0, joy.b9?0) | semantical.showhud?0"},
    {"screenshot",    "keyboard.f10?0 || modifier(cstm_mod_1?0, joy.b9?0) | semantical.screenshot?0"},
};

static int FindManagedMixIndex(const std::string& mixName) {
    for (size_t i = 0; i < std::size(kDualSenseManagedMixes); ++i) {
        if (mixName == kDualSenseManagedMixes[i].mixName) {
            return static_cast<int>(i);
        }
    }
    return -1;
}

static std::string ExtractMixNameFromLine(const std::string& line) {
    size_t pos = line.find("\"mix ");
    if (pos != std::string::npos) {
        pos += 5;
    } else if (line.rfind("mix ", 0) == 0) {
        pos = 4;
    } else {
        return "";
    }
    const size_t endPos = line.find_first_of(" \t`", pos);
    if (endPos == std::string::npos || endPos <= pos) return "";
    return line.substr(pos, endPos - pos);
}

static bool ContainsConflictingJoyButton(const std::string& expr) {
    if (expr.find("joy.pov") != std::string::npos ||
        expr.find("joy.shoulder_") != std::string::npos ||
        expr.find(".b6") != std::string::npos ||
        expr.find(".shoulder_r") != std::string::npos) {
        return true;
    }
    size_t pos = 0;
    while ((pos = expr.find("joy.b", pos)) != std::string::npos) {
        if (pos + 5 < expr.size()) {
            const unsigned char next = static_cast<unsigned char>(expr[pos + 5]);
            if (next >= '0' && next <= '9') {
                return true;
            }
        }
        pos += 5;
    }
    return false;
}

static std::string StripConflictingJoyButtonsFromExpr(const std::string& expr) {
    // Split at top-level '|' / '||' (outside modifier parentheses) and remove stale DirectInput button/R1 tokens
    std::vector<std::string> keptParts;
    int depth = 0;
    size_t start = 0;
    for (size_t i = 0; i <= expr.size(); ++i) {
        const bool atEnd = (i == expr.size());
        if (!atEnd) {
            if (expr[i] == '(') ++depth;
            else if (expr[i] == ')' && depth > 0) --depth;
        }
        if (atEnd || (depth == 0 && expr[i] == '|')) {
            const std::string seg = expr.substr(start, i - start);
            const size_t first = seg.find_first_not_of(" \t");
            const size_t last = seg.find_last_not_of(" \t");
            if (first != std::string::npos && last != std::string::npos) {
                std::string trimmed = seg.substr(first, last - first + 1);
                if (!trimmed.empty() && !ContainsConflictingJoyButton(trimmed)) {
                    keptParts.push_back(std::move(trimmed));
                }
            }
            if (!atEnd && i + 1 < expr.size() && expr[i + 1] == '|') {
                ++i;
            }
            start = i + 1;
        }
    }
    std::string rebuilt;
    for (size_t i = 0; i < keptParts.size(); ++i) {
        if (i > 0) rebuilt += " | ";
        rebuilt += keptParts[i];
    }
    return rebuilt;
}

bool GameInstaller::ApplySetupAndPatch(
    const std::string& ets2BasePath,
    const std::string& profileFolderPath,
    int shiftUpVk,
    int shiftDownVk,
    std::string& outLogMessage,
    bool bypassRunningCheck
) {
    (void)shiftUpVk;
    (void)shiftDownVk;
    const Language lang = SettingsStore::Get().language;
    std::ostringstream log;

    if (!bypassRunningCheck && IsEts2Running()) {
        outLogMessage = Tr(StrId::InstErrRunning, lang);
        return false;
    }

    if (ets2BasePath.empty()) {
        outLogMessage = Tr(StrId::InstErrNoPath, lang);
        return false;
    }

    try {
        // 1. Copy scs-telemetry.dll into bin\win_x64\plugins
        fs::path pluginsDir = PathFromUtf8(ets2BasePath) / "bin" / "win_x64" / "plugins";
        fs::create_directories(pluginsDir);

        wchar_t exePathBuf[MAX_PATH]{};
        GetModuleFileNameW(nullptr, exePathBuf, MAX_PATH);
        fs::path exeDir = fs::path(exePathBuf).parent_path();

        fs::path srcDll = exeDir / "scs-telemetry.dll";
        if (!fs::exists(srcDll)) {
            srcDll = exeDir / "Release" / "scs-telemetry.dll";
        }
        if (!fs::exists(srcDll)) {
            srcDll = fs::current_path() / "scs-telemetry.dll";
        }
        if (!fs::exists(srcDll)) {
            srcDll = fs::current_path() / "Release" / "scs-telemetry.dll";
        }

        if (fs::exists(srcDll)) {
            fs::path dstDll = pluginsDir / "scs-telemetry.dll";
            fs::copy_file(srcDll, dstDll, fs::copy_options::overwrite_existing);
            log << Tr(StrId::InstOkDllCopied, lang);
        } else {
            log << Tr(StrId::InstWarnNoDll, lang);
        }

        if (profileFolderPath.empty() || !fs::exists(PathFromUtf8(profileFolderPath))) {
            log << Tr(StrId::InstInfoPluginOnly, lang);
            outLogMessage = log.str();
            return true;
        }

        fs::path profDir = PathFromUtf8(profileFolderPath);
        fs::path configCfg = profDir / "config.cfg";
        fs::path configLocal = profDir / "config_local.cfg";
        fs::path controlsSii = profDir / "controls.sii";

        // 2. Ensure permanent .orig_bak/.bak and auto-snapshot current settings to .prev_bak before patching
        std::string bakLog;
        EnsureProfileBackups(profileFolderPath, &bakLog);
        SnapshotProfileToPrevBak(profDir, nullptr, lang);
        log << bakLog;

        // 3. Set uset g_transmission "sequential", calm Eco adaptive shift ("1.0"),
        //    and disable throttle auto-start (uset g_engine_start_auto "0") so engine starts strictly via L1 + O / E.
        auto patchConfigFile = [&](const fs::path& cfgPath, bool createIfMissing, bool setProfileOptions) {
            std::vector<std::string> lines;
            bool foundTrans = false;
            bool foundAdaptive = false;
            bool foundEngineStartAuto = false;
            if (fs::exists(cfgPath)) {
                std::ifstream in(cfgPath);
                std::string line;
                while (std::getline(in, line)) {
                    if (line.rfind("uset g_transmission ", 0) == 0 || line == "uset g_transmission") {
                        lines.push_back("uset g_transmission \"sequential\"");
                        foundTrans = true;
                        continue;
                    }
                    if (setProfileOptions &&
                        (line.rfind("uset g_adaptive_shift ", 0) == 0 || line == "uset g_adaptive_shift")) {
                        lines.push_back("uset g_adaptive_shift \"1.0\"");
                        foundAdaptive = true;
                        continue;
                    }
                    if (setProfileOptions &&
                        (line.rfind("uset g_engine_start_auto ", 0) == 0 || line == "uset g_engine_start_auto")) {
                        lines.push_back("uset g_engine_start_auto \"0\"");
                        foundEngineStartAuto = true;
                        continue;
                    }
                    lines.push_back(line);
                }
                in.close();
            } else if (!createIfMissing) {
                return false;
            }

            if (!foundTrans) {
                lines.push_back("uset g_transmission \"sequential\"");
            }
            if (setProfileOptions && !foundAdaptive) {
                lines.push_back("uset g_adaptive_shift \"1.0\"");
            }
            if (setProfileOptions && !foundEngineStartAuto) {
                lines.push_back("uset g_engine_start_auto \"0\"");
            }
            std::ofstream out(cfgPath, std::ios::trunc);
            for (const auto& l : lines) {
                out << l << "\n";
            }
            return true;
        };

        patchConfigFile(configCfg, true, true);
        if (fs::exists(configLocal)) {
            patchConfigFile(configLocal, false, false);
        }
        log << Tr(StrId::InstOkCfgSequential, lang);

        // 4. Write Complete Ready-Made DualSense controls.sii Preset while preserving exact `device joy` header line
        const std::string gearUpExpr = "keyboard." + VkToEts2KeyName(shiftUpVk) + "?0 | semantical.gearup?0";
        const std::string gearDownExpr = "keyboard." + VkToEts2KeyName(shiftDownVk) + "?0 | semantical.geardown?0";
        if (fs::exists(controlsSii)) {
            std::ifstream in(controlsSii);
            std::vector<std::string> rawLines;
            std::string line;
            while (std::getline(in, line)) {
                rawLines.push_back(line);
            }
            in.close();

            auto getBacktickExpr = [](const std::string& l) -> std::string {
                size_t firstBt = l.find('`');
                size_t lastBt = l.rfind('`');
                if (firstBt != std::string::npos && lastBt != std::string::npos && lastBt > firstBt) {
                    return l.substr(firstBt + 1, lastBt - firstBt - 1);
                }
                return "";
            };

            auto setBacktickExpr = [](const std::string& existingLine, const std::string& prefixCmd, const std::string& newExpr) -> std::string {
                size_t firstBt = existingLine.find('`');
                size_t lastBt = existingLine.rfind('`');
                if (firstBt != std::string::npos && lastBt != std::string::npos && lastBt >= firstBt) {
                    return existingLine.substr(0, firstBt + 1) + newExpr + existingLine.substr(lastBt);
                }
                size_t colonPos = existingLine.find(':');
                if (colonPos != std::string::npos) {
                    return existingLine.substr(0, colonPos + 1) + " \"" + prefixCmd + " `" + newExpr + "`\"";
                }
                return " config_lines[0]: \"" + prefixCmd + " `" + newExpr + "`\"";
            };

            std::string detectedDeviceJoy;
            bool hasJoyThrottleInput = false;
            bool hasJoyBrakeInput = false;
            bool throttleOnTriggerAxis = false;
            bool throttleStickBound = false;
            for (const auto& l : rawLines) {
                std::string expr = getBacktickExpr(l);
                if (l.find("device joy ") != std::string::npos) {
                    detectedDeviceJoy = expr;
                }
                if (l.find("input j_throttle ") != std::string::npos && expr.find("joy.") != std::string::npos) {
                    hasJoyThrottleInput = true;
                    throttleOnTriggerAxis = (expr.find("joy.rx") != std::string::npos ||
                                             expr.find("joy.ry") != std::string::npos ||
                                             expr.find("joy.rz") != std::string::npos ||
                                             expr.find("joy.z") != std::string::npos);
                    throttleStickBound = (expr == "joy.x" || expr == "joy.y");
                }
                if (l.find("input j_brake ") != std::string::npos && expr.find("joy.") != std::string::npos) {
                    hasJoyBrakeInput = true;
                }
            }

            bool foundMixSteering = false;
            bool foundMixAforward = false;
            bool foundMixAbackward = false;
            bool foundMixGearUp = false;
            bool foundMixGearDown = false;
            bool foundMixClutch = false;
            bool foundConstKrspeed = false;
            std::vector<bool> foundManaged(std::size(kDualSenseManagedMixes), false);

            int firstMixLineIdx = -1;
            int lastConfigLinesIdx = -1;
            int maxConfigLineIndex = -1;
            std::regex cfgIdxRegex("config_lines\\[([0-9]+)\\]");

            for (size_t i = 0; i < rawLines.size(); ++i) {
                std::smatch m;
                if (std::regex_search(rawLines[i], m, cfgIdxRegex) && m.size() > 1) {
                    lastConfigLinesIdx = static_cast<int>(i);
                    if (firstMixLineIdx < 0 && rawLines[i].find("\"mix ") != std::string::npos) {
                        firstMixLineIdx = static_cast<int>(i);
                    }
                    int idxVal = std::stoi(m[1].str());
                    if (idxVal > maxConfigLineIndex) maxConfigLineIndex = idxVal;
                }

                // Preserve `device joy`, `device keyboard`, `device mouse` header lines untouched
                if (rawLines[i].find("device joy") != std::string::npos ||
                    rawLines[i].find("device keyboard") != std::string::npos ||
                    rawLines[i].find("device mouse") != std::string::npos) {
                    continue;
                }

                // Keep existing user j_* analog axis input mappings untouched
                if (rawLines[i].find("input j_steer ") != std::string::npos ||
                    rawLines[i].find("input j_throttle ") != std::string::npos ||
                    rawLines[i].find("input j_brake ") != std::string::npos ||
                    rawLines[i].find("input j_look_lr ") != std::string::npos ||
                    rawLines[i].find("input j_look_ud ") != std::string::npos ||
                    rawLines[i].find("input j_clutch ") != std::string::npos) {
                    continue;
                }

                // Ensure minimum 6% throttle resting deadzone and uncentered trigger axis mode
                if (rawLines[i].find("constant c_throt_dz ") != std::string::npos) {
                    const size_t dzPos = rawLines[i].find("constant c_throt_dz ");
                    try {
                        const float curDz = std::stof(rawLines[i].substr(dzPos + 20));
                        if (curDz < 0.055f) {
                            size_t colonPos = rawLines[i].find(':');
                            if (colonPos != std::string::npos) {
                                rawLines[i] = rawLines[i].substr(0, colonPos + 1) + " \"constant c_throt_dz 0.060000\"";
                            }
                        }
                    } catch (...) {}
                    continue;
                }
                if ((throttleOnTriggerAxis || !hasJoyThrottleInput) &&
                    rawLines[i].find("constant c_jzthrottle ") != std::string::npos) {
                    size_t colonPos = rawLines[i].find(':');
                    if (colonPos != std::string::npos) {
                        rawLines[i] = rawLines[i].substr(0, colonPos + 1) + " \"constant c_jzthrottle 0.000000\"";
                    }
                    continue;
                }
                // Snappy smooth interior head-turn speed (~390 deg/s) for animated L1+RStick mirror & look-back
                if (rawLines[i].find("constant c_krspeed ") != std::string::npos) {
                    foundConstKrspeed = true;
                    size_t colonPos = rawLines[i].find(':');
                    if (colonPos != std::string::npos) {
                        rawLines[i] = rawLines[i].substr(0, colonPos + 1) + " \"constant c_krspeed 6.800000\"";
                    }
                    continue;
                }

                if (rawLines[i].find("mix steering ") != std::string::npos) {
                    foundMixSteering = true;
                    std::string expr = getBacktickExpr(rawLines[i]);
                    if (expr.find("joy.") == std::string::npos) {
                        std::string newExpr = expr.empty()
                            ? "dsteering - joy.x?0 | semantical.steering?0"
                            : ("-joy.x?0 | " + expr);
                        rawLines[i] = setBacktickExpr(rawLines[i], "mix steering", newExpr);
                    }
                    continue;
                }

                auto wrapR1Cutout = [](const std::string& e) -> std::string {
                    if (e.empty()) return e;
                    if (e.find("joy.b6?0 | joy.shoulder_r?0") != std::string::npos) {
                        return e;
                    }
                    return "sel(joy.b6?0 | joy.shoulder_r?0, 0, " + e + ")";
                };

                auto applyThrottleSmoothing = [](const std::string& exprIn) -> std::string {
                    if (exprIn.empty()) return exprIn;
                    std::string core = exprIn;
                    const std::string r1Prefix = "sel(joy.b6?0 | joy.shoulder_r?0, 0, ";
                    if (core.rfind(r1Prefix, 0) == 0 && core.back() == ')') {
                        core = core.substr(r1Prefix.size(), core.size() - r1Prefix.size() - 1);
                    }
                    if (core.find("pow(") != std::string::npos) {
                        return core;
                    }
                    const std::string plusSem = " + semantical.aforward?0";
                    const std::string orSem = " | semantical.aforward?0";
                    if (core.size() > plusSem.size() &&
                        core.compare(core.size() - plusSem.size(), plusSem.size(), plusSem) == 0) {
                        std::string left = core.substr(0, core.size() - plusSem.size());
                        return "pow(clamp(" + left + ", 0.0, 1.0), 2.35)" + plusSem;
                    }
                    if (core.size() > orSem.size() &&
                        core.compare(core.size() - orSem.size(), orSem.size(), orSem) == 0) {
                        std::string left = core.substr(0, core.size() - orSem.size());
                        return "pow(clamp(" + left + ", 0.0, 1.0), 2.35)" + orSem;
                    }
                    return "pow(clamp(" + core + ", 0.0, 1.0), 2.35)";
                };

                if (rawLines[i].find("mix aforward ") != std::string::npos) {
                    foundMixAforward = true;
                    std::string expr = getBacktickExpr(rawLines[i]);
                    std::string baseExpr = expr;
                    if (!hasJoyThrottleInput && expr.find("joy.") == std::string::npos) {
                        baseExpr = expr.empty()
                            ? "joy.rz?0 | semantical.aforward?0"
                            : ("joy.rz?0 | " + expr);
                    }
                    std::string smoothed = applyThrottleSmoothing(baseExpr);
                    std::string wrapped = wrapR1Cutout(smoothed);
                    if (wrapped != expr) {
                        rawLines[i] = setBacktickExpr(rawLines[i], "mix aforward", wrapped);
                    }
                    continue;
                }

                if (rawLines[i].find("mix abackward ") != std::string::npos) {
                    foundMixAbackward = true;
                    std::string expr = getBacktickExpr(rawLines[i]);
                    std::string baseExpr = expr;
                    if (!hasJoyBrakeInput && expr.find("joy.") == std::string::npos) {
                        baseExpr = expr.empty()
                            ? "joy.z?0 | semantical.abackward?0"
                            : ("joy.z?0 | " + expr);
                    }
                    std::string wrapped = wrapR1Cutout(baseExpr);
                    if (wrapped != expr) {
                        rawLines[i] = setBacktickExpr(rawLines[i], "mix abackward", wrapped);
                    }
                    continue;
                }

                if (rawLines[i].find("mix gearup ") != std::string::npos) {
                    foundMixGearUp = true;
                    rawLines[i] = setBacktickExpr(rawLines[i], "mix gearup", gearUpExpr);
                    continue;
                }

                if (rawLines[i].find("mix geardown ") != std::string::npos) {
                    foundMixGearDown = true;
                    rawLines[i] = setBacktickExpr(rawLines[i], "mix geardown", gearDownExpr);
                    continue;
                }

                if (rawLines[i].find("mix clutch ") != std::string::npos) {
                    foundMixClutch = true;
                    rawLines[i] = setBacktickExpr(rawLines[i], "mix clutch", "semantical.clutch?0");
                    continue;
                }

                const std::string mixName = ExtractMixNameFromLine(rawLines[i]);
                if (!mixName.empty()) {
                    const int mIdx = FindManagedMixIndex(mixName);
                    if (mIdx >= 0) {
                        foundManaged[mIdx] = true;
                        rawLines[i] = setBacktickExpr(
                            rawLines[i],
                            "mix " + mixName,
                            kDualSenseManagedMixes[mIdx].expr);
                        continue;
                    }
                }

                std::string expr = getBacktickExpr(rawLines[i]);
                if (!expr.empty() && ContainsConflictingJoyButton(expr)) {
                    std::string cleanedExpr = StripConflictingJoyButtonsFromExpr(expr);
                    size_t firstBt = rawLines[i].find('`');
                    size_t lastBt = rawLines[i].rfind('`');
                    if (firstBt != std::string::npos && lastBt != std::string::npos && lastBt > firstBt) {
                        rawLines[i] = rawLines[i].substr(0, firstBt + 1) + cleanedExpr + rawLines[i].substr(lastBt);
                    }
                }
            }

            std::vector<std::string> toAppend;
            auto queueMissingMix = [&](const std::string& name, const std::string& expr) {
                ++maxConfigLineIndex;
                toAppend.push_back(" config_lines[" + std::to_string(maxConfigLineIndex) + "]: \"mix " + name + " `" + expr + "`\"");
            };
            if (!foundMixSteering) {
                queueMissingMix("steering", "-joy.x?0 | dsteering | semantical.steering?0");
            }
            if (!foundMixAforward) {
                queueMissingMix("aforward", "sel(joy.b6?0 | joy.shoulder_r?0, 0, pow(clamp(joy.rz?0, 0.0, 1.0), 2.35) | semantical.aforward?0)");
            }
            if (!foundMixAbackward) {
                queueMissingMix("abackward", "sel(joy.b6?0 | joy.shoulder_r?0, 0, joy.z?0 | semantical.abackward?0)");
            }
            if (!foundMixGearUp) {
                queueMissingMix("gearup", gearUpExpr);
            }
            if (!foundMixGearDown) {
                queueMissingMix("geardown", gearDownExpr);
            }
            if (!foundMixClutch) {
                queueMissingMix("clutch", "semantical.clutch?0");
            }
            bool insertedConstBeforeMix = false;
            if (!foundConstKrspeed) {
                if (firstMixLineIdx >= 0) {
                    rawLines.insert(rawLines.begin() + firstMixLineIdx,
                                    " config_lines[0]: \"constant c_krspeed 6.800000\"");
                    if (lastConfigLinesIdx >= firstMixLineIdx) {
                        ++lastConfigLinesIdx;
                    }
                    insertedConstBeforeMix = true;
                } else {
                    ++maxConfigLineIndex;
                    toAppend.push_back(" config_lines[" + std::to_string(maxConfigLineIndex) + "]: \"constant c_krspeed 6.800000\"");
                }
            }
            for (size_t m = 0; m < std::size(kDualSenseManagedMixes); ++m) {
                if (!foundManaged[m]) {
                    queueMissingMix(kDualSenseManagedMixes[m].mixName, kDualSenseManagedMixes[m].expr);
                }
            }

            if (!toAppend.empty()) {
                if (lastConfigLinesIdx >= 0) {
                    rawLines.insert(rawLines.begin() + lastConfigLinesIdx + 1, toAppend.begin(), toAppend.end());
                } else {
                    for (const auto& item : toAppend) {
                        rawLines.push_back(item);
                    }
                }
            }

            if (insertedConstBeforeMix || (!toAppend.empty() && lastConfigLinesIdx >= 0)) {
                int newCount = maxConfigLineIndex + 1;
                if (insertedConstBeforeMix) {
                    int reindex = 0;
                    std::regex cfgLinePrefix("^(\\s*config_lines\\[)[0-9]+(\\]\\s*:.*)$");
                    for (auto& l : rawLines) {
                        std::smatch lm;
                        if (std::regex_match(l, lm, cfgLinePrefix) && lm.size() > 2) {
                            l = lm[1].str() + std::to_string(reindex++) + lm[2].str();
                        }
                    }
                    newCount = reindex;
                }
                std::regex countHeaderRegex("^(\\s*config_lines\\s*:\\s*)([0-9]+)(.*)$");
                for (auto& l : rawLines) {
                    std::smatch cm;
                    if (std::regex_match(l, cm, countHeaderRegex) && cm.size() > 2) {
                        l = cm[1].str() + std::to_string(newCount) + cm[3].str();
                        break;
                    }
                }
            }

            std::ofstream out(controlsSii, std::ios::trunc);
            for (const auto& l : rawLines) {
                out << l << "\n";
            }

            log << Tr(StrId::InstOkControlsPatchedPrefix, lang)
                << (detectedDeviceJoy.empty() ? "" : (": " + detectedDeviceJoy))
                << Tr(StrId::InstOkControlsPatchedSuffix, lang);
            if (throttleStickBound) {
                log << Tr(StrId::InstWarnStickThrottle, lang);
            }
        } else {
            // Write a complete ready-to-drive DualSense 2-layer L1-macro controls.sii preset from scratch
            std::vector<std::string> lines = {
                "device keyboard `sys.keyboard`",
                "device mouse `fusion.mouse`",
                "device joy ``",
                "input j_steer ``",
                "input j_throttle ``",
                "input j_brake ``",
                "constant c_krspeed 6.800000",
                "mix steering `-joy.x?0 | dsteering | semantical.steering?0`",
                "mix aforward `sel(joy.b6?0 | joy.shoulder_r?0, 0, pow(clamp(joy.rz?0, 0.0, 1.0), 2.35) | semantical.aforward?0)`",
                "mix abackward `sel(joy.b6?0 | joy.shoulder_r?0, 0, joy.z?0 | semantical.abackward?0)`",
                "mix gearup `" + gearUpExpr + "`",
                "mix geardown `" + gearDownExpr + "`",
                "mix clutch `semantical.clutch?0`",
                "mix looklrdigspd `(bool(lookleft) - bool(lookright)) * c_krspeed`",
                "mix looklrspd `looklrdigspd + looklranaspd`",
                "mix showmirrors `keyboard.f2?0 | semantical.showmirrors?0`",
            };
            for (int cam = 1; cam <= 8; ++cam) {
                const std::string cStr = std::to_string(cam);
                lines.push_back("mix cam" + cStr + " `keyboard.key" + cStr + "?0 | semantical.cam" + cStr + "?0`");
            }
            for (const auto& entry : kDualSenseManagedMixes) {
                lines.push_back(std::string("mix ") + entry.mixName + " `" + entry.expr + "`");
            }

            std::ofstream out(controlsSii, std::ios::trunc);
            out << "SiiNunit\n{\ninput_config : _nameless.dualsense.pro {\n"
                << " version: 2\n"
                << " config_lines: " << lines.size() << "\n";
            for (size_t idx = 0; idx < lines.size(); ++idx) {
                out << " config_lines[" << idx << "]: \"" << lines[idx] << "\"\n";
            }
            out << "}\n}\n";
            out.close();

            log << Tr(StrId::InstOkControlsCreated, lang);
        }

        outLogMessage = log.str();
        return true;
    } catch (const std::exception& ex) {
        outLogMessage = std::string(Tr(StrId::InstErrExceptionPrefix, lang)) + ex.what();
        return false;
    }
}

bool GameInstaller::ApplySetupToAllProfiles(
    const std::string& ets2BasePath,
    const std::vector<std::string>& profileFolderPaths,
    int shiftUpVk,
    int shiftDownVk,
    std::string& outLogMessage,
    bool bypassRunningCheck
) {
    const Language lang = SettingsStore::Get().language;
    if (!bypassRunningCheck && IsEts2Running()) {
        outLogMessage = Tr(StrId::InstErrRunning, lang);
        return false;
    }
    if (ets2BasePath.empty()) {
        outLogMessage = Tr(StrId::InstErrNoPath, lang);
        return false;
    }
    if (profileFolderPaths.empty()) {
        return ApplySetupAndPatch(ets2BasePath, "", shiftUpVk, shiftDownVk, outLogMessage, bypassRunningCheck);
    }

    int patchedCount = 0;
    std::string lastLog;
    for (const auto& folder : profileFolderPaths) {
        if (folder.empty() || !fs::exists(PathFromUtf8(folder))) continue;
        std::string stepLog;
        if (ApplySetupAndPatch(ets2BasePath, folder, shiftUpVk, shiftDownVk, stepLog, bypassRunningCheck)) {
            ++patchedCount;
            lastLog = stepLog;
        }
    }

    if (patchedCount <= 0) {
        outLogMessage = lastLog.empty() ? Tr(StrId::InstErrNoProfile, lang) : lastLog;
        return false;
    }

    char summary[256]{};
    std::snprintf(summary, sizeof(summary), Tr(StrId::InstOkInstalledAllFmt, lang), patchedCount);
    outLogMessage = std::string(summary) + "\n" + lastLog;
    return true;
}

bool GameInstaller::SavePreviousBackup(
    const std::string& profileFolderPath,
    std::string& outLogMessage,
    bool bypassRunningCheck
) {
    const Language lang = SettingsStore::Get().language;
    if (!bypassRunningCheck && IsEts2Running()) {
        outLogMessage = Tr(StrId::InstErrRunning, lang);
        return false;
    }
    if (profileFolderPath.empty() || !fs::exists(PathFromUtf8(profileFolderPath))) {
        outLogMessage = Tr(StrId::InstErrNoProfile, lang);
        return false;
    }

    try {
        std::string logStr;
        if (!SnapshotProfileToPrevBak(PathFromUtf8(profileFolderPath), &logStr, lang)) {
            outLogMessage = Tr(StrId::InstInfoNoFilesToSave, lang);
            return false;
        }
        logStr += Tr(StrId::InstOkSavePrevDone, lang);
        outLogMessage = logStr;
        return true;
    } catch (const std::exception& ex) {
        outLogMessage = std::string(Tr(StrId::InstErrExceptionPrefix, lang)) + ex.what();
        return false;
    }
}

bool GameInstaller::RestorePreviousBackup(
    const std::string& profileFolderPath,
    std::string& outLogMessage,
    bool bypassRunningCheck
) {
    const Language lang = SettingsStore::Get().language;
    if (!bypassRunningCheck && IsEts2Running()) {
        outLogMessage = Tr(StrId::InstErrRunning, lang);
        return false;
    }
    if (profileFolderPath.empty() || !fs::exists(PathFromUtf8(profileFolderPath))) {
        outLogMessage = Tr(StrId::InstErrNoProfile, lang);
        return false;
    }

    try {
        fs::path profDir = PathFromUtf8(profileFolderPath);
        std::ostringstream log;
        bool restoredAny = false;

        if (CopyFileIfExists(profDir / "config.cfg.prev_bak", profDir / "config.cfg")) {
            log << Tr(StrId::InstOkRestorePrevCfg, lang);
            restoredAny = true;
        }
        CopyFileIfExists(profDir / "config_local.cfg.prev_bak", profDir / "config_local.cfg");
        if (CopyFileIfExists(profDir / "controls.sii.prev_bak", profDir / "controls.sii")) {
            log << Tr(StrId::InstOkRestorePrevCtrl, lang);
            restoredAny = true;
        }

        if (!restoredAny) {
            outLogMessage = Tr(StrId::InstInfoNoPrevBackup, lang);
            return false;
        }
        outLogMessage = log.str();
        return true;
    } catch (const std::exception& ex) {
        outLogMessage = std::string(Tr(StrId::InstErrRestoreFailedPrefix, lang)) + ex.what();
        return false;
    }
}

bool GameInstaller::RestoreOriginalBackup(
    const std::string& profileFolderPath,
    std::string& outLogMessage,
    bool bypassRunningCheck
) {
    const Language lang = SettingsStore::Get().language;
    if (!bypassRunningCheck && IsEts2Running()) {
        outLogMessage = Tr(StrId::InstErrRunning, lang);
        return false;
    }

    if (profileFolderPath.empty() || !fs::exists(PathFromUtf8(profileFolderPath))) {
        outLogMessage = Tr(StrId::InstErrNoProfile, lang);
        return false;
    }

    try {
        fs::path profDir = PathFromUtf8(profileFolderPath);
        bool restoredAny = false;
        std::ostringstream log;

        if (CopyFileIfExists(profDir / "config.cfg.orig_bak", profDir / "config.cfg")) {
            log << Tr(StrId::InstOkRestoreCfgOrig, lang);
            restoredAny = true;
        } else if (CopyFileIfExists(profDir / "config.cfg.bak", profDir / "config.cfg")) {
            log << Tr(StrId::InstOkRestoreCfgBak, lang);
            restoredAny = true;
        }

        if (!CopyFileIfExists(profDir / "config_local.cfg.orig_bak", profDir / "config_local.cfg")) {
            CopyFileIfExists(profDir / "config_local.cfg.bak", profDir / "config_local.cfg");
        }

        if (CopyFileIfExists(profDir / "controls.sii.orig_bak", profDir / "controls.sii")) {
            log << Tr(StrId::InstOkRestoreCtrlOrig, lang);
            restoredAny = true;
        } else if (CopyFileIfExists(profDir / "controls.sii.bak", profDir / "controls.sii")) {
            log << Tr(StrId::InstOkRestoreCtrlBak, lang);
            restoredAny = true;
        }

        if (!restoredAny) {
            outLogMessage = Tr(StrId::InstInfoNoBackup, lang);
            return false;
        }

        outLogMessage = log.str();
        return true;
    } catch (const std::exception& ex) {
        outLogMessage = std::string(Tr(StrId::InstErrRestoreFailedPrefix, lang)) + ex.what();
        return false;
    }
}
