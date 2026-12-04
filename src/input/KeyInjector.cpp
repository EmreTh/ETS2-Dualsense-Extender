#include "input/KeyInjector.h"

#include <algorithm>
#include <atomic>
#include <chrono>
#include <condition_variable>
#include <mutex>
#include <queue>
#include <thread>
#include <vector>

namespace {
struct InputWorkItem {
    WORD scanCode = 0;
    WORD vkFallback = 0;
    bool extendedKey = false;
    int holdMs = KeyInjector::kMacroKeyHoldMs;
};

struct HeldKeyEntry {
    WORD scanCode = 0;
    WORD vkFallback = 0;
    bool extendedKey = false;
};

std::mutex g_heldMutex;
std::vector<HeldKeyEntry> g_heldKeys;

void SendRawKeyEvent(WORD scanCode, WORD vkFallback, bool extendedKey, bool keyDown) {
    if (scanCode == 0 && vkFallback != 0) {
        scanCode = static_cast<WORD>(MapVirtualKeyW(vkFallback, MAPVK_VK_TO_VSC));
    }
    const DWORD extFlag = extendedKey ? KEYEVENTF_EXTENDEDKEY : 0;
    INPUT ev{};
    ev.type = INPUT_KEYBOARD;
    ev.ki.wVk = vkFallback;
    ev.ki.wScan = scanCode;
    ev.ki.dwFlags = KEYEVENTF_SCANCODE | extFlag | (keyDown ? 0 : KEYEVENTF_KEYUP);
    SendInput(1, &ev, sizeof(INPUT));
}

std::mutex g_queueMutex;
std::condition_variable g_queueCv;
std::queue<InputWorkItem> g_queue;
std::thread g_workerThread;
bool g_workerStarted = false;
bool g_shutdownRequested = false;

std::mutex g_idleMutex;
std::condition_variable g_idleCv;
std::atomic<int> g_inFlightCount{0};

void ExecuteWorkItem(const InputWorkItem& item) {
    const DWORD extFlag = item.extendedKey ? KEYEVENTF_EXTENDEDKEY : 0;

    INPUT downInput{};
    downInput.type = INPUT_KEYBOARD;
    downInput.ki.wVk = item.vkFallback;
    downInput.ki.wScan = item.scanCode;
    downInput.ki.dwFlags = KEYEVENTF_SCANCODE | extFlag;
    SendInput(1, &downInput, sizeof(INPUT));

    std::this_thread::sleep_for(std::chrono::milliseconds(item.holdMs));

    INPUT upInput{};
    upInput.type = INPUT_KEYBOARD;
    upInput.ki.wVk = item.vkFallback;
    upInput.ki.wScan = item.scanCode;
    upInput.ki.dwFlags = KEYEVENTF_SCANCODE | KEYEVENTF_KEYUP | extFlag;
    SendInput(1, &upInput, sizeof(INPUT));
}

void WorkerLoop() {
    while (true) {
        InputWorkItem item{};
        {
            std::unique_lock<std::mutex> lock(g_queueMutex);
            g_queueCv.wait(lock, []() { return g_shutdownRequested || !g_queue.empty(); });
            if (g_shutdownRequested && g_queue.empty()) {
                return;
            }
            item = g_queue.front();
            g_queue.pop();
        }

        ExecuteWorkItem(item);

        if (g_inFlightCount.fetch_sub(1, std::memory_order_acq_rel) == 1) {
            std::lock_guard<std::mutex> idleLock(g_idleMutex);
            g_idleCv.notify_all();
        }

        // Preserve a clean 15ms key-up gap when consecutive queued actions fire back-to-back.
        bool morePending = false;
        {
            std::lock_guard<std::mutex> lock(g_queueMutex);
            morePending = !g_queue.empty() && !g_shutdownRequested;
        }
        if (morePending) {
            std::this_thread::sleep_for(std::chrono::milliseconds(15));
        }
    }
}

void EnqueueWork(const InputWorkItem& item) {
    std::lock_guard<std::mutex> lock(g_queueMutex);
    if (g_shutdownRequested) return;
    g_inFlightCount.fetch_add(1, std::memory_order_acq_rel);
    g_queue.push(item);
    if (!g_workerStarted) {
        g_workerStarted = true;
        g_workerThread = std::thread(WorkerLoop);
    }
    g_queueCv.notify_one();
}

struct WorkerShutdownGuard {
    ~WorkerShutdownGuard() {
        KeyInjector::Shutdown();
    }
};
WorkerShutdownGuard g_shutdownGuard;
} // namespace

void KeyInjector::SendShiftTap(WORD scanCode, WORD vkFallback) {
    const bool extended = (vkFallback == VK_RCONTROL || vkFallback == VK_RMENU);
    SendKeyTap(scanCode, vkFallback, extended, kShiftKeyHoldMs);
}

void KeyInjector::SendKeyTap(WORD scanCode, WORD vkFallback, bool extendedKey, int holdMs) {
    if (scanCode == 0 && vkFallback != 0) {
        scanCode = static_cast<WORD>(MapVirtualKeyW(vkFallback, MAPVK_VK_TO_VSC));
    }
    InputWorkItem item{};
    item.scanCode = scanCode;
    item.vkFallback = vkFallback;
    item.extendedKey = extendedKey;
    item.holdMs = (holdMs > 0) ? holdMs : kMacroKeyHoldMs;
    EnqueueWork(item);
}

void KeyInjector::SetKeyHeld(WORD scanCode, WORD vkFallback, bool extendedKey, bool keyDown) {
    if (scanCode == 0 && vkFallback != 0) {
        scanCode = static_cast<WORD>(MapVirtualKeyW(vkFallback, MAPVK_VK_TO_VSC));
    }
    std::lock_guard<std::mutex> lock(g_heldMutex);
    auto it = std::find_if(g_heldKeys.begin(), g_heldKeys.end(), [&](const HeldKeyEntry& e) {
        return e.scanCode == scanCode && e.extendedKey == extendedKey;
    });
    if (keyDown) {
        if (it == g_heldKeys.end()) {
            g_heldKeys.push_back(HeldKeyEntry{scanCode, vkFallback, extendedKey});
            SendRawKeyEvent(scanCode, vkFallback, extendedKey, true);
        }
    } else {
        if (it != g_heldKeys.end()) {
            const HeldKeyEntry entry = *it;
            g_heldKeys.erase(it);
            SendRawKeyEvent(entry.scanCode, entry.vkFallback, entry.extendedKey, false);
        }
    }
}

void KeyInjector::ReleaseAllHeldKeys() {
    std::vector<HeldKeyEntry> toRelease;
    {
        std::lock_guard<std::mutex> lock(g_heldMutex);
        toRelease.swap(g_heldKeys);
    }
    for (const auto& entry : toRelease) {
        SendRawKeyEvent(entry.scanCode, entry.vkFallback, entry.extendedKey, false);
    }
}

void KeyInjector::WaitIdle(DWORD timeoutMs) {
    std::unique_lock<std::mutex> lock(g_idleMutex);
    g_idleCv.wait_for(lock, std::chrono::milliseconds(timeoutMs), []() {
        return g_inFlightCount.load(std::memory_order_acquire) <= 0;
    });
}

void KeyInjector::Shutdown() {
    ReleaseAllHeldKeys();
    std::thread toJoin;
    {
        std::lock_guard<std::mutex> lock(g_queueMutex);
        g_shutdownRequested = true;
        if (g_workerThread.joinable()) {
            toJoin = std::move(g_workerThread);
        }
    }
    g_queueCv.notify_all();
    if (toJoin.joinable()) {
        toJoin.join();
    }
    {
        std::lock_guard<std::mutex> lock(g_queueMutex);
        g_workerStarted = false;
        g_shutdownRequested = false;
    }
}
