#include <windows.h>
#include <shellapi.h>
#include <dwmapi.h>
#include <d3d11.h>
#include <dxgi.h>
#include <wincodec.h>
#include <chrono>
#include <cmath>
#include <cstdlib>
#include <cwchar>
#include <filesystem>
#include <fstream>
#include <string>
#include <vector>

#include <imgui.h>
#include <imgui_impl_dx11.h>
#include <imgui_impl_win32.h>

#include "core/AppLogger.h"
#include "core/Settings.h"
#include "engine/HapticEngine.h"
#include "i18n/I18n.h"
#include "ui/HubUi.h"

static constexpr UINT IDI_APP_ICON_RES = 101;
static constexpr UINT IDR_HEADER_LOGO_PNG = 102;
static constexpr UINT WM_TRAYICON = WM_APP + 1;
static constexpr UINT ID_TRAY_RESTORE = 1001;
static constexpr UINT ID_TRAY_TOGGLE_MASTER = 1002;
static constexpr UINT ID_TRAY_EXIT = 1003;

static ID3D11Device*             g_pd3dDevice = nullptr;
static ID3D11DeviceContext*      g_pd3dDeviceContext = nullptr;
static IDXGISwapChain*           g_pSwapChain = nullptr;
static bool                      g_SwapChainOccluded = false;
static UINT                      g_ResizeWidth = 0, g_ResizeHeight = 0;
static ID3D11RenderTargetView*   g_mainRenderTargetView = nullptr;
static ID3D11ShaderResourceView* g_logoTextureSrv = nullptr;

static HICON                     g_appIconBig = nullptr;
static HICON                     g_appIconSmall = nullptr;
static NOTIFYICONDATAW           g_trayIconData{};
static bool                      g_trayIconAdded = false;
static bool                      g_hiddenToTray = false;
static float                     g_dpiScale = 1.0f;

bool CreateDeviceD3D(HWND hWnd);
void CleanupDeviceD3D();
void CreateRenderTarget();
void CleanupRenderTarget();
LRESULT WINAPI WndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);

extern IMGUI_IMPL_API LRESULT ImGui_ImplWin32_WndProcHandler(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);

static std::wstring Utf8ToWide(const char* utf8Str) {
    if (!utf8Str || utf8Str[0] == '\0') return L"";
    const int needed = MultiByteToWideChar(CP_UTF8, 0, utf8Str, -1, nullptr, 0);
    if (needed <= 1) return L"";
    std::wstring out(static_cast<size_t>(needed - 1), L'\0');
    MultiByteToWideChar(CP_UTF8, 0, utf8Str, -1, out.data(), needed);
    return out;
}

static ID3D11ShaderResourceView* LoadEmbeddedPngResourceSRV(HINSTANCE hInst, UINT resId, ID3D11Device* device) {
    if (!hInst || !device) return nullptr;
    HRSRC hRes = FindResourceW(hInst, MAKEINTRESOURCEW(resId), RT_RCDATA);
    if (!hRes) return nullptr;
    HGLOBAL hMem = LoadResource(hInst, hRes);
    if (!hMem) return nullptr;
    DWORD dataSize = SizeofResource(hInst, hRes);
    void* rawPtr = LockResource(hMem);
    if (!rawPtr || dataSize == 0) return nullptr;

    IWICImagingFactory* factory = nullptr;
    HRESULT hr = CoCreateInstance(CLSID_WICImagingFactory, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&factory));
    if (FAILED(hr) || !factory) return nullptr;

    ID3D11ShaderResourceView* srv = nullptr;
    IWICStream* stream = nullptr;
    IWICBitmapDecoder* decoder = nullptr;
    IWICBitmapFrameDecode* frame = nullptr;
    IWICFormatConverter* converter = nullptr;

    if (SUCCEEDED(factory->CreateStream(&stream)) && stream &&
        SUCCEEDED(stream->InitializeFromMemory(static_cast<BYTE*>(rawPtr), dataSize)) &&
        SUCCEEDED(factory->CreateDecoderFromStream(stream, nullptr, WICDecodeMetadataCacheOnLoad, &decoder)) && decoder &&
        SUCCEEDED(decoder->GetFrame(0, &frame)) && frame &&
        SUCCEEDED(factory->CreateFormatConverter(&converter)) && converter &&
        SUCCEEDED(converter->Initialize(frame, GUID_WICPixelFormat32bppRGBA, WICBitmapDitherTypeNone,
                                        nullptr, 0.0, WICBitmapPaletteTypeCustom))) {
        UINT w = 0, h = 0;
        if (SUCCEEDED(converter->GetSize(&w, &h)) && w > 0 && h > 0) {
            std::vector<BYTE> pixels(static_cast<size_t>(w) * static_cast<size_t>(h) * 4u);
            if (SUCCEEDED(converter->CopyPixels(nullptr, w * 4u, static_cast<UINT>(pixels.size()), pixels.data()))) {
                D3D11_TEXTURE2D_DESC desc{};
                desc.Width = w;
                desc.Height = h;
                desc.MipLevels = 1;
                desc.ArraySize = 1;
                desc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
                desc.SampleDesc.Count = 1;
                desc.Usage = D3D11_USAGE_DEFAULT;
                desc.BindFlags = D3D11_BIND_SHADER_RESOURCE;

                D3D11_SUBRESOURCE_DATA initData{};
                initData.pSysMem = pixels.data();
                initData.SysMemPitch = w * 4u;

                ID3D11Texture2D* tex = nullptr;
                if (SUCCEEDED(device->CreateTexture2D(&desc, &initData, &tex)) && tex) {
                    D3D11_SHADER_RESOURCE_VIEW_DESC srvDesc{};
                    srvDesc.Format = desc.Format;
                    srvDesc.ViewDimension = D3D11_SRV_DIMENSION_TEXTURE2D;
                    srvDesc.Texture2D.MipLevels = 1;
                    device->CreateShaderResourceView(tex, &srvDesc, &srv);
                    tex->Release();
                }
            }
        }
    }

    if (converter) converter->Release();
    if (frame) frame->Release();
    if (decoder) decoder->Release();
    if (stream) stream->Release();
    factory->Release();
    return srv;
}

static void InitTrayIcon(HWND hWnd) {
    if (g_trayIconAdded || !hWnd) return;
    ZeroMemory(&g_trayIconData, sizeof(g_trayIconData));
    g_trayIconData.cbSize = sizeof(NOTIFYICONDATAW);
    g_trayIconData.hWnd = hWnd;
    g_trayIconData.uID = 1;
    g_trayIconData.uFlags = NIF_ICON | NIF_MESSAGE | NIF_TIP;
    g_trayIconData.uCallbackMessage = WM_TRAYICON;
    g_trayIconData.hIcon = g_appIconSmall ? g_appIconSmall : LoadIconW(nullptr, IDI_APPLICATION);
    std::wcsncpy(g_trayIconData.szTip, L"ETS2 DualSense Extender",
                 (sizeof(g_trayIconData.szTip) / sizeof(wchar_t)) - 1);
    if (Shell_NotifyIconW(NIM_ADD, &g_trayIconData)) {
        g_trayIconAdded = true;
    }
}

static void RemoveTrayIcon() {
    if (g_trayIconAdded) {
        Shell_NotifyIconW(NIM_DELETE, &g_trayIconData);
        g_trayIconAdded = false;
    }
}

static void HideWindowToTray(HWND hWnd) {
    if (!hWnd) return;
    InitTrayIcon(hWnd);
    ShowWindow(hWnd, SW_HIDE);
    g_hiddenToTray = true;
    AppLogger::Write("UI", "Window sent to system tray");
}

static void RestoreWindowFromTray(HWND hWnd) {
    if (!hWnd) return;
    g_hiddenToTray = false;
    ShowWindow(hWnd, SW_SHOW);
    ShowWindow(hWnd, SW_RESTORE);
    SetForegroundWindow(hWnd);
    RemoveTrayIcon();
    AppLogger::Write("UI", "Window restored from system tray");
}

static void ShowTrayContextMenu(HWND hWnd) {
    HMENU hMenu = CreatePopupMenu();
    if (!hMenu) return;

    const AppSettings cfg = SettingsStore::Get();
    const Language lang = cfg.language;

    const std::wstring restoreLabel = Utf8ToWide(Tr(StrId::TrayMenuRestore, lang));
    const std::wstring masterLabel = Utf8ToWide(Tr(cfg.masterEnable ? StrId::TrayMenuMasterOn : StrId::TrayMenuMasterOff, lang));
    const std::wstring exitLabel = Utf8ToWide(Tr(StrId::TrayMenuExit, lang));

    AppendMenuW(hMenu, MF_STRING, ID_TRAY_RESTORE, restoreLabel.c_str());
    AppendMenuW(hMenu, MF_STRING, ID_TRAY_TOGGLE_MASTER, masterLabel.c_str());
    AppendMenuW(hMenu, MF_SEPARATOR, 0, nullptr);
    AppendMenuW(hMenu, MF_STRING, ID_TRAY_EXIT, exitLabel.c_str());

    POINT pt{};
    GetCursorPos(&pt);
    SetForegroundWindow(hWnd);
    TrackPopupMenu(hMenu, TPM_RIGHTBUTTON | TPM_BOTTOMALIGN | TPM_LEFTALIGN, pt.x, pt.y, 0, hWnd, nullptr);
    PostMessageW(hWnd, WM_NULL, 0, 0);
    DestroyMenu(hMenu);
}

static void SafeHardwareShutdownHook() {
    RemoveTrayIcon();
    HapticEngine::Instance().EmergencyResetController();
}

static BOOL WINAPI ConsoleCtrlHandlerRoutine(DWORD dwCtrlType) {
    (void)dwCtrlType;
    RemoveTrayIcon();
    HapticEngine::Instance().EmergencyResetController();
    return FALSE;
}

static LONG WINAPI CrashSafeExceptionFilter(EXCEPTION_POINTERS*) {
    RemoveTrayIcon();
    HapticEngine::Instance().EmergencyResetController(true);
    return EXCEPTION_EXECUTE_HANDLER;
}

static std::string PathNearExeUtf8(const wchar_t* fileName) {
    wchar_t exePath[MAX_PATH]{};
    const DWORD len = GetModuleFileNameW(nullptr, exePath, MAX_PATH);
    std::filesystem::path fullPath = (len > 0 && len < MAX_PATH)
                                         ? (std::filesystem::path(exePath).parent_path() / fileName)
                                         : std::filesystem::path(fileName);
    const std::wstring w = fullPath.wstring();
    if (w.empty()) return "settings.json";
    const int u8Len = WideCharToMultiByte(CP_UTF8, 0, w.data(), static_cast<int>(w.size()), nullptr, 0, nullptr, nullptr);
    if (u8Len <= 0) return "settings.json";
    std::string out(static_cast<size_t>(u8Len), '\0');
    WideCharToMultiByte(CP_UTF8, 0, w.data(), static_cast<int>(w.size()), out.data(), u8Len, nullptr, nullptr);
    return out;
}

static std::vector<uint8_t> g_cjkFontBytes;

static std::vector<uint8_t> LoadFirstExistingFontBytes(std::initializer_list<const char*> paths) {
    for (const char* p : paths) {
        if (!p || !std::filesystem::exists(p)) continue;
        std::ifstream f(p, std::ios::binary | std::ios::ate);
        if (!f.is_open()) continue;
        const std::streamsize sz = f.tellg();
        if (sz <= 128) continue;
        std::vector<uint8_t> buf(static_cast<size_t>(sz));
        f.seekg(0, std::ios::beg);
        if (f.read(reinterpret_cast<char*>(buf.data()), sz)) {
            return buf;
        }
    }
    return {};
}

static void MergeSharedCjkFallback(ImGuiIO& io, float pxSize) {
    if (g_cjkFontBytes.empty()) return;
    ImFontConfig mergeCfg{};
    mergeCfg.MergeMode = true;
    mergeCfg.FontDataOwnedByAtlas = false; // Share one 19MB buffer across fonts instead of copying 5x
    mergeCfg.OversampleH = 1;              // Lightweight atlas footprint & zero GPU bloat
    mergeCfg.OversampleV = 1;
    mergeCfg.PixelSnapH = true;
    mergeCfg.Flags |= ImFontFlags_NoLoadError;
    io.Fonts->AddFontFromMemoryTTF(
        g_cjkFontBytes.data(),
        static_cast<int>(g_cjkFontBytes.size()),
        std::round(pxSize),
        &mergeCfg,
        nullptr);
}

static ImFont* LoadWinFont(ImGuiIO& io, const char* path, float pxSize, float mult = 1.14f) {
    if (!std::filesystem::exists(path)) return nullptr;
    ImFontConfig cfg{};
    cfg.OversampleH = 3;
    cfg.OversampleV = 1;
    cfg.PixelSnapH = true;
    cfg.RasterizerMultiply = mult;
    ImFont* font = io.Fonts->AddFontFromFileTTF(path, std::round(pxSize), &cfg, nullptr);
    if (font) {
        MergeSharedCjkFallback(io, pxSize);
    }
    return font;
}

static HubUi::UiFonts BuildUiFonts(ImGuiIO& io, float dpiScale, bool withCjk) {
    if (withCjk) {
        if (g_cjkFontBytes.empty()) {
            g_cjkFontBytes = LoadFirstExistingFontBytes({
                "C:\\Windows\\Fonts\\msyh.ttc",
                "C:\\Windows\\Fonts\\simhei.ttf",
                "C:\\Windows\\Fonts\\simsun.ttc"
            });
        }
    } else if (!g_cjkFontBytes.empty()) {
        g_cjkFontBytes.clear();
        g_cjkFontBytes.shrink_to_fit();
    }

    HubUi::UiFonts fonts{};
    fonts.body = LoadWinFont(io, "C:\\Windows\\Fonts\\segoeui.ttf", 18.5f * dpiScale, 1.16f);
    if (!fonts.body) {
        fonts.body = io.Fonts->AddFontDefault();
        MergeSharedCjkFallback(io, 18.5f * dpiScale);
    }
    fonts.semi = LoadWinFont(io, "C:\\Windows\\Fonts\\seguisb.ttf", 18.5f * dpiScale, 1.12f);
    fonts.display = LoadWinFont(io, "C:\\Windows\\Fonts\\segoeuib.ttf", 25.0f * dpiScale, 1.08f);
    fonts.small = LoadWinFont(io, "C:\\Windows\\Fonts\\seguisb.ttf", 15.5f * dpiScale, 1.12f);
    fonts.mono = LoadWinFont(io, "C:\\Windows\\Fonts\\consolab.ttf", 16.5f * dpiScale, 1.10f);
    if (!fonts.mono) fonts.mono = LoadWinFont(io, "C:\\Windows\\Fonts\\consola.ttf", 16.5f * dpiScale, 1.18f);
    return fonts;
}

int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, LPSTR lpCmdLine, int nCmdShow) {
    (void)hPrevInstance;
    (void)lpCmdLine;
    (void)nCmdShow;

    const HRESULT comHr = CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
    SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
    ImGui_ImplWin32_EnableDpiAwareness();

    std::atexit(SafeHardwareShutdownHook);
    SetConsoleCtrlHandler(ConsoleCtrlHandlerRoutine, TRUE);
    SetUnhandledExceptionFilter(CrashSafeExceptionFilter);

    AppLogger::InitNearExe("ets2_dualsense_log.txt");
    SettingsStore::Load(PathNearExeUtf8(L"settings.json"));
    {
        const AppSettings s = SettingsStore::Get();
        AppLogger::Write("INIT", "Loaded settings: lang=%s mode=%s twoStage=%d brk=%.0f%% abs=%.0f%% engOffBrk=%d(%.0f%%) shiftSteps=%d l1Single=%d",
                         LanguageToCode(s.language),
                         (s.outputMode == HapticOutputMode::UsbAudio) ? "usb_audio" : "hid",
                         s.enableTwoStagePedals ? 1 : 0,
                         s.brakeStiffness,
                         s.absIntensity,
                         s.enableEngineOffBrake ? 1 : 0,
                         s.engineOffBrakeStiffness,
                         s.shiftUpSteps,
                         s.enableL1SingleStep ? 1 : 0);
    }
    HapticEngine::Instance().Start();

    g_appIconBig = static_cast<HICON>(LoadImageW(
        hInstance, MAKEINTRESOURCEW(IDI_APP_ICON_RES), IMAGE_ICON,
        GetSystemMetrics(SM_CXICON), GetSystemMetrics(SM_CYICON), LR_DEFAULTCOLOR));
    g_appIconSmall = static_cast<HICON>(LoadImageW(
        hInstance, MAKEINTRESOURCEW(IDI_APP_ICON_RES), IMAGE_ICON,
        GetSystemMetrics(SM_CXSMICON), GetSystemMetrics(SM_CYSMICON), LR_DEFAULTCOLOR));

    WNDCLASSEXW wc = {
        sizeof(wc), CS_CLASSDC, WndProc, 0L, 0L, hInstance,
        g_appIconBig ? g_appIconBig : LoadIconW(nullptr, IDI_APPLICATION),
        LoadCursorW(nullptr, IDC_ARROW),
        nullptr, nullptr, L"ETS2_DualSense_Extender_Class",
        g_appIconSmall ? g_appIconSmall : LoadIconW(nullptr, IDI_APPLICATION)
    };
    RegisterClassExW(&wc);

    const DWORD windowStyle = WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX | WS_MAXIMIZEBOX | WS_THICKFRAME;
    const int baseW = 1260;
    const int baseH = 860;
    RECT wr = {0, 0, baseW, baseH};
    AdjustWindowRect(&wr, windowStyle, FALSE);

    HWND hwnd = CreateWindowW(
        wc.lpszClassName,
        L"ETS2 DualSense Extender",
        windowStyle,
        60, 35,
        wr.right - wr.left,
        wr.bottom - wr.top,
        nullptr, nullptr, wc.hInstance, nullptr
    );

    // Match Windows 10/11 native title bar & border to the dark Obsidian palette
    BOOL darkMode = TRUE;
    DwmSetWindowAttribute(hwnd, 20 /* DWMWA_USE_IMMUTABLE_DARK_MODE */, &darkMode, sizeof(darkMode));
    COLORREF captionCol = RGB(8, 11, 17);
    COLORREF borderCol = RGB(26, 34, 50);
    DwmSetWindowAttribute(hwnd, 35 /* DWMWA_CAPTION_COLOR */, &captionCol, sizeof(captionCol));
    DwmSetWindowAttribute(hwnd, 34 /* DWMWA_BORDER_COLOR */, &borderCol, sizeof(borderCol));

    UINT windowDpi = GetDpiForWindow(hwnd);
    g_dpiScale = (windowDpi > 0) ? (static_cast<float>(windowDpi) / 96.0f) : ImGui_ImplWin32_GetDpiScaleForHwnd(hwnd);
    if (g_dpiScale <= 0.0f) g_dpiScale = 1.0f;

    RECT scaledRect = {
        0, 0,
        static_cast<LONG>(std::round(static_cast<float>(baseW) * g_dpiScale)),
        static_cast<LONG>(std::round(static_cast<float>(baseH) * g_dpiScale))
    };
    AdjustWindowRectExForDpi(&scaledRect, windowStyle, FALSE, 0, windowDpi > 0 ? windowDpi : 96);
    SetWindowPos(hwnd, nullptr, 0, 0,
                 scaledRect.right - scaledRect.left,
                 scaledRect.bottom - scaledRect.top,
                 SWP_NOMOVE | SWP_NOZORDER | SWP_NOACTIVATE);

    if (!CreateDeviceD3D(hwnd)) {
        CleanupDeviceD3D();
        DestroyWindow(hwnd);
        UnregisterClassW(wc.lpszClassName, wc.hInstance);
        if (g_appIconBig) DestroyIcon(g_appIconBig);
        if (g_appIconSmall) DestroyIcon(g_appIconSmall);
        HapticEngine::Instance().Stop();
        AppLogger::Shutdown();
        if (SUCCEEDED(comHr)) CoUninitialize();
        return 1;
    }

    g_logoTextureSrv = LoadEmbeddedPngResourceSRV(hInstance, IDR_HEADER_LOGO_PNG, g_pd3dDevice);

    ShowWindow(hwnd, SW_SHOWDEFAULT);
    UpdateWindow(hwnd);

    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO();
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;
    io.IniFilename = nullptr;

    // Dear ImGui 1.93 DX11 dynamic font atlas bakes glyphs on demand.
    // Lazy-load the ~19MB CJK fallback font only when Simplified Chinese is active to save RAM on other locales.
    bool cjkFontsLoaded = (SettingsStore::Get().language == Language::Chinese);
    HubUi::UiFonts fonts = BuildUiFonts(io, g_dpiScale, cjkFontsLoaded);

    HubUi::Initialize(g_dpiScale * 1.12f, static_cast<void*>(g_logoTextureSrv), fonts);
    HubUi::SetHideToTrayCallback([hwnd]() { HideWindowToTray(hwnd); });

    ImGui_ImplWin32_Init(hwnd);
    ImGui_ImplDX11_Init(g_pd3dDevice, g_pd3dDeviceContext);

    const float clearColor[4] = {0.031f, 0.043f, 0.067f, 1.00f};
    auto interactiveUntil = std::chrono::steady_clock::now() + std::chrono::milliseconds(800);
    int settleFramesRemaining = 4;
    bool hasRenderedInitialFrame = false;
    RuntimeSnapshot lastRenderedSnap{};
    uint64_t lastRenderedSettingsRev = 0;
    uint64_t lastDirtyObservedRev = SettingsStore::Revision();
    auto lastSettingsChangeAt = std::chrono::steady_clock::time_point{};

    auto isInteractiveMsg = [](UINT m) {
        return (m >= WM_MOUSEFIRST && m <= WM_MOUSELAST) ||
               (m >= WM_NCMOUSEMOVE && m <= WM_NCMBUTTONDBLCLK) ||
               m == WM_MOUSELEAVE || m == WM_NCMOUSELEAVE ||
               (m >= WM_KEYFIRST && m <= WM_KEYLAST) ||
               m == WM_SIZE || m == WM_PAINT || m == WM_ACTIVATE ||
               m == WM_SETFOCUS || m == WM_SHOWWINDOW || m == WM_WINDOWPOSCHANGED ||
               m == WM_COMMAND || m == WM_SYSCOMMAND || m == WM_DPICHANGED;
    };

    auto hasVisualSnapshotChanged = [](const RuntimeSnapshot& a, const RuntimeSnapshot& b) {
        return a.telemetryConnected != b.telemetryConnected ||
               a.controllerConnected != b.controllerConnected ||
               a.sdkActive != b.sdkActive ||
               a.pausedOrBackground != b.pausedOrBackground ||
               a.usbAudioStatus != b.usbAudioStatus ||
               a.r1ClutchHeld != b.r1ClutchHeld ||
               a.parkBrakeActive != b.parkBrakeActive ||
               a.cruiseControlActive != b.cruiseControlActive ||
               a.brakeOverheatActive != b.brakeOverheatActive ||
               a.refuelingActive != b.refuelingActive ||
               a.criticalWarningActive != b.criticalWarningActive ||
               a.absActive != b.absActive ||
               a.boggingActive != b.boggingActive ||
               a.wheelspinActive != b.wheelspinActive ||
               a.gearGrindingActive != b.gearGrindingActive ||
               a.trailerAttached != b.trailerAttached ||
               a.starterStage != b.starterStage ||
               a.activeSurfaceName != b.activeSurfaceName ||
               a.activeTest != b.activeTest ||
               a.engineGear != b.engineGear ||
               a.displayedGear != b.displayedGear ||
               a.audio.captureReady != b.audio.captureReady ||
               a.audio.ets2ProcessAudioDetected != b.audio.ets2ProcessAudioDetected ||
               std::abs(a.speedKmh - b.speedKmh) >= 0.5f ||
               std::abs(a.engineRpm - b.engineRpm) >= 15.0f ||
               std::abs(a.airPressurePsi - b.airPressurePsi) >= 0.5f ||
               std::abs(a.fuelPercent - b.fuelPercent) >= 0.5f ||
               std::abs(a.brakeTempC - b.brakeTempC) >= 0.5f ||
               std::abs(a.speedLimitKmh - b.speedLimitKmh) >= 0.5f ||
               std::abs(static_cast<int>(a.outLeftRumble) - static_cast<int>(b.outLeftRumble)) >= 3 ||
               std::abs(static_cast<int>(a.outRightRumble) - static_cast<int>(b.outRightRumble)) >= 3 ||
               std::abs(a.audio.lowBand01 - b.audio.lowBand01) >= 0.02f ||
               std::abs(a.audio.midBand01 - b.audio.midBand01) >= 0.02f;
    };

    bool done = false;
    while (!done) {
        MSG msg;
        while (PeekMessage(&msg, nullptr, 0U, 0U, PM_REMOVE)) {
            TranslateMessage(&msg);
            DispatchMessage(&msg);
            if (msg.message == WM_QUIT) {
                done = true;
            } else if (isInteractiveMsg(msg.message)) {
                // 750ms covers ImGui DelayNormal tooltips (~400ms) + hover fade cleanly before sleeping
                interactiveUntil = std::chrono::steady_clock::now() + std::chrono::milliseconds(750);
                settleFramesRemaining = 2;
            }
        }
        if (done) break;

        if (g_hiddenToTray || IsIconic(hwnd)) {
            settleFramesRemaining = 2;
            MsgWaitForMultipleObjects(0, nullptr, FALSE, 500, QS_ALLINPUT);
            continue;
        }

        if (g_SwapChainOccluded && g_pSwapChain->Present(0, DXGI_PRESENT_TEST) == DXGI_STATUS_OCCLUDED) {
            MsgWaitForMultipleObjects(0, nullptr, FALSE, 250, QS_ALLINPUT);
            continue;
        }
        g_SwapChainOccluded = false;

        bool resizeNeeded = false;
        if (g_ResizeWidth != 0 && g_ResizeHeight != 0) {
            CleanupRenderTarget();
            g_pSwapChain->ResizeBuffers(0, g_ResizeWidth, g_ResizeHeight, DXGI_FORMAT_UNKNOWN, 0);
            g_ResizeWidth = g_ResizeHeight = 0;
            CreateRenderTarget();
            resizeNeeded = true;
        }

        const bool wantCjkFonts = (SettingsStore::Get().language == Language::Chinese);
        if (wantCjkFonts != cjkFontsLoaded) {
            ImGui_ImplDX11_InvalidateDeviceObjects();
            io.FontDefault = nullptr;
            io.Fonts->Clear();
            fonts = BuildUiFonts(io, g_dpiScale, wantCjkFonts);
            HubUi::SetFonts(fonts);
            cjkFontsLoaded = wantCjkFonts;
            settleFramesRemaining = std::max(settleFramesRemaining, 3);
        }

        const auto now = std::chrono::steady_clock::now();
        const RuntimeSnapshot curSnap = HapticEngine::Instance().GetSnapshot();
        const uint64_t curSettingsRev = SettingsStore::Revision();
        if (curSettingsRev != lastDirtyObservedRev) {
            lastDirtyObservedRev = curSettingsRev;
            lastSettingsChangeAt = now;
        } else if (lastSettingsChangeAt.time_since_epoch().count() > 0 &&
                   (now - lastSettingsChangeAt) >= std::chrono::milliseconds(600)) {
            SettingsStore::SaveIfDirty();
            lastSettingsChangeAt = std::chrono::steady_clock::time_point{};
        }
        const bool snapDirty = !hasRenderedInitialFrame ||
                               resizeNeeded ||
                               (curSettingsRev != lastRenderedSettingsRev) ||
                               hasVisualSnapshotChanged(curSnap, lastRenderedSnap);
        const bool isAnimatingTest = (curSnap.activeTest != TestEffectType::None);
        const bool isInteractiveWindow = (now < interactiveUntil) ||
                                         ImGui::IsAnyMouseDown() ||
                                         ImGui::IsPopupOpen(nullptr, ImGuiPopupFlags_AnyPopupId);

        const bool shouldRender = snapDirty || isAnimatingTest || isInteractiveWindow || (settleFramesRemaining > 0);
        if (shouldRender) {
            if (settleFramesRemaining > 0) --settleFramesRemaining;
            if (ImGui::IsAnyMouseDown() || ImGui::IsPopupOpen(nullptr, ImGuiPopupFlags_AnyPopupId)) {
                interactiveUntil = now + std::chrono::milliseconds(200);
            }

            ImGui_ImplDX11_NewFrame();
            ImGui_ImplWin32_NewFrame();
            ImGui::NewFrame();

            HubUi::RenderFrame();

            ImGui::Render();
            g_pd3dDeviceContext->OMSetRenderTargets(1, &g_mainRenderTargetView, nullptr);
            g_pd3dDeviceContext->ClearRenderTargetView(g_mainRenderTargetView, clearColor);
            ImGui_ImplDX11_RenderDrawData(ImGui::GetDrawData());

            HRESULT hr = g_pSwapChain->Present(1, 0);
            g_SwapChainOccluded = (hr == DXGI_STATUS_OCCLUDED);

            lastRenderedSnap = curSnap;
            lastRenderedSettingsRev = curSettingsRev;
            hasRenderedInitialFrame = true;
        }

        // Event-driven sleep: ~0% GPU when idle/background while still waking instantaneously on any Win32 input
        DWORD waitMs = 450;
        if (isInteractiveWindow) {
            waitMs = 14;
        } else if (isAnimatingTest) {
            waitMs = 33;
        } else if (curSnap.telemetryConnected && GetForegroundWindow() == hwnd) {
            waitMs = 66;
        } else if (curSnap.telemetryConnected || curSnap.controllerConnected) {
            waitMs = 250;
        }
        MsgWaitForMultipleObjects(0, nullptr, FALSE, waitMs, QS_ALLINPUT);
    }

    RemoveTrayIcon();
    SettingsStore::SaveIfDirty();
    HapticEngine::Instance().Stop();
    AppLogger::Shutdown();

    ImGui_ImplDX11_Shutdown();
    ImGui_ImplWin32_Shutdown();
    ImGui::DestroyContext();
    g_cjkFontBytes.clear();
    g_cjkFontBytes.shrink_to_fit();

    if (g_logoTextureSrv) {
        g_logoTextureSrv->Release();
        g_logoTextureSrv = nullptr;
    }
    CleanupDeviceD3D();
    DestroyWindow(hwnd);
    UnregisterClassW(wc.lpszClassName, wc.hInstance);
    if (g_appIconBig) DestroyIcon(g_appIconBig);
    if (g_appIconSmall) DestroyIcon(g_appIconSmall);
    if (SUCCEEDED(comHr)) CoUninitialize();
    return 0;
}

bool CreateDeviceD3D(HWND hWnd) {
    DXGI_SWAP_CHAIN_DESC sd{};
    sd.BufferCount = 2;
    sd.BufferDesc.Width = 0;
    sd.BufferDesc.Height = 0;
    sd.BufferDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
    sd.BufferDesc.RefreshRate.Numerator = 60;
    sd.BufferDesc.RefreshRate.Denominator = 1;
    sd.Flags = DXGI_SWAP_CHAIN_FLAG_ALLOW_MODE_SWITCH;
    sd.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
    sd.OutputWindow = hWnd;
    sd.SampleDesc.Count = 1;
    sd.SampleDesc.Quality = 0;
    sd.Windowed = TRUE;

    D3D_FEATURE_LEVEL featureLevel;
    const D3D_FEATURE_LEVEL featureLevels[2] = {D3D_FEATURE_LEVEL_11_0, D3D_FEATURE_LEVEL_10_0};
    auto tryCreate = [&](DXGI_SWAP_EFFECT swapEffect, D3D_DRIVER_TYPE drv) {
        sd.SwapEffect = swapEffect;
        return D3D11CreateDeviceAndSwapChain(
            nullptr, drv, nullptr, 0,
            featureLevels, 2, D3D11_SDK_VERSION, &sd, &g_pSwapChain,
            &g_pd3dDevice, &featureLevel, &g_pd3dDeviceContext);
    };

    // Prefer modern flip presentation to minimize DWM composition overhead, falling back if unsupported.
    HRESULT res = tryCreate(DXGI_SWAP_EFFECT_FLIP_DISCARD, D3D_DRIVER_TYPE_HARDWARE);
    if (res != S_OK) {
        res = tryCreate(DXGI_SWAP_EFFECT_DISCARD, D3D_DRIVER_TYPE_HARDWARE);
    }
    if (res == DXGI_ERROR_UNSUPPORTED) {
        res = tryCreate(DXGI_SWAP_EFFECT_DISCARD, D3D_DRIVER_TYPE_WARP);
    }
    if (res != S_OK) return false;

    CreateRenderTarget();
    return true;
}

void CleanupDeviceD3D() {
    CleanupRenderTarget();
    if (g_pSwapChain) { g_pSwapChain->Release(); g_pSwapChain = nullptr; }
    if (g_pd3dDeviceContext) { g_pd3dDeviceContext->Release(); g_pd3dDeviceContext = nullptr; }
    if (g_pd3dDevice) { g_pd3dDevice->Release(); g_pd3dDevice = nullptr; }
}

void CreateRenderTarget() {
    ID3D11Texture2D* pBackBuffer = nullptr;
    g_pSwapChain->GetBuffer(0, IID_PPV_ARGS(&pBackBuffer));
    if (pBackBuffer) {
        g_pd3dDevice->CreateRenderTargetView(pBackBuffer, nullptr, &g_mainRenderTargetView);
        pBackBuffer->Release();
    }
}

void CleanupRenderTarget() {
    if (g_mainRenderTargetView) {
        g_mainRenderTargetView->Release();
        g_mainRenderTargetView = nullptr;
    }
}

LRESULT WINAPI WndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    if (ImGui_ImplWin32_WndProcHandler(hWnd, msg, wParam, lParam))
        return true;

    switch (msg) {
        case WM_GETMINMAXINFO: {
            auto* mmi = reinterpret_cast<MINMAXINFO*>(lParam);
            if (mmi) {
                mmi->ptMinTrackSize.x = static_cast<LONG>(std::round(1040.0f * g_dpiScale));
                mmi->ptMinTrackSize.y = static_cast<LONG>(std::round(700.0f * g_dpiScale));
            }
            return 0;
        }
        case WM_SIZE:
            if (wParam == SIZE_MINIMIZED) {
                return 0;
            }
            g_ResizeWidth = (UINT)LOWORD(lParam);
            g_ResizeHeight = (UINT)HIWORD(lParam);
            return 0;
        case WM_SYSCOMMAND:
            if ((wParam & 0xfff0) == SC_KEYMENU) return 0;
            break;
        case WM_TRAYICON:
            if (LOWORD(lParam) == WM_LBUTTONUP || LOWORD(lParam) == WM_LBUTTONDBLCLK) {
                RestoreWindowFromTray(hWnd);
                return 0;
            }
            if (LOWORD(lParam) == WM_RBUTTONUP || LOWORD(lParam) == WM_CONTEXTMENU) {
                ShowTrayContextMenu(hWnd);
                return 0;
            }
            return 0;
        case WM_COMMAND:
            switch (LOWORD(wParam)) {
                case ID_TRAY_RESTORE:
                    RestoreWindowFromTray(hWnd);
                    return 0;
                case ID_TRAY_TOGGLE_MASTER: {
                    AppSettings cfg = SettingsStore::Get();
                    cfg.masterEnable = !cfg.masterEnable;
                    SettingsStore::Set(cfg);
                    SettingsStore::SaveIfDirty();
                    if (!cfg.masterEnable) {
                        HapticEngine::Instance().EmergencyResetController();
                    }
                    AppLogger::Write("UI", "Tray toggled masterEnable=%d", cfg.masterEnable ? 1 : 0);
                    return 0;
                }
                case ID_TRAY_EXIT:
                    PostMessageW(hWnd, WM_CLOSE, 0, 0);
                    return 0;
            }
            break;
        case WM_CLOSE:
            // Direct clean exit on X: stop worker thread + USB audio + reset all trigger/rumble/LED effects
            RemoveTrayIcon();
            SettingsStore::SaveIfDirty();
            HapticEngine::Instance().Stop();
            DestroyWindow(hWnd);
            return 0;
        case WM_ENDSESSION:
            if (wParam) {
                RemoveTrayIcon();
                SettingsStore::SaveIfDirty();
                HapticEngine::Instance().Stop();
            }
            return 0;
        case WM_DESTROY:
            RemoveTrayIcon();
            HapticEngine::Instance().EmergencyResetController();
            PostQuitMessage(0);
            return 0;
    }
    return DefWindowProcW(hWnd, msg, wParam, lParam);
}
