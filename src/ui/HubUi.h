#pragma once

#include <functional>

#ifdef small
#undef small
#endif

struct ImFont;

namespace HubUi {
    struct UiFonts {
        ImFont* body = nullptr;
        ImFont* semi = nullptr;
        ImFont* display = nullptr;
        ImFont* small = nullptr;
        ImFont* mono = nullptr;
    };

    void Initialize(float dpiScale, void* logoSrv = nullptr, const UiFonts& fonts = UiFonts{});
    void SetFonts(const UiFonts& fonts);
    void SetHideToTrayCallback(std::function<void()> onHideToTray);
    void RenderFrame();
}
