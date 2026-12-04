#pragma once

#include <windows.h>

class KeyInjector {
public:
    static constexpr int kShiftKeyHoldMs = 45;
    static constexpr int kMacroKeyHoldMs = 35;

    static void SendShiftTap(WORD scanCode, WORD vkFallback);
    static void SendKeyTap(WORD scanCode, WORD vkFallback, bool extendedKey = false, int holdMs = kMacroKeyHoldMs);
    static void SetKeyHeld(WORD scanCode, WORD vkFallback, bool extendedKey, bool keyDown);
    static void ReleaseAllHeldKeys();
    static void WaitIdle(DWORD timeoutMs = 200);
    static void Shutdown();
};
