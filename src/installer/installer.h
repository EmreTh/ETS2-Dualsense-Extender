#pragma once

#include <string>
#include <vector>

struct Ets2ProfileEntry {
    std::string displayName;
    std::string folderPath;
    bool hasBackup = false;
    bool hasPrevBackup = false;
};

class GameInstaller {
public:
    static bool IsEts2Running();
    static std::string AutoDetectEts2Path();
    static std::vector<Ets2ProfileEntry> ScanProfiles();

    // User-triggered One-Click Game Setup (NEVER called automatically at startup)
    static bool ApplySetupAndPatch(
        const std::string& ets2BasePath,
        const std::string& profileFolderPath,
        int shiftUpVk,
        int shiftDownVk,
        std::string& outLogMessage,
        bool bypassRunningCheck = false
    );

    // One-Click Apply DualSense Setup across ALL detected profiles (with .orig_bak backups)
    static bool ApplySetupToAllProfiles(
        const std::string& ets2BasePath,
        const std::vector<std::string>& profileFolderPaths,
        int shiftUpVk,
        int shiftDownVk,
        std::string& outLogMessage,
        bool bypassRunningCheck = false
    );

    // Save quick snapshot (.prev_bak) of current config.cfg & controls.sii before modifying
    static bool SavePreviousBackup(
        const std::string& profileFolderPath,
        std::string& outLogMessage,
        bool bypassRunningCheck = false
    );

    // Revert to quick snapshot (.prev_bak) saved before recent changes
    static bool RestorePreviousBackup(
        const std::string& profileFolderPath,
        std::string& outLogMessage,
        bool bypassRunningCheck = false
    );

    // One-Click Restore Original Backup (.orig_bak / .bak)
    static bool RestoreOriginalBackup(
        const std::string& profileFolderPath,
        std::string& outLogMessage,
        bool bypassRunningCheck = false
    );

private:
    static std::string DecodeHexProfileName(const std::string& hexStr);
    static std::string VkToEts2KeyName(int vkCode);
    static void EnsureProfileBackups(const std::string& profileFolderPath, std::string* ioLog);
    static void HealControlsSiiLegacyKeys(const std::string& controlsSiiPath);
};
