#include "hal/UsbAudioHaptics.h"
#include "core/MathUtil.h"

#include <windows.h>
#include <mmdeviceapi.h>
#include <audioclient.h>
#include <algorithm>
#include <chrono>
#include <cmath>
#include <cwchar>
#include <cwctype>
#include <string>

// Avoid INITGUID/PKEY header linkage quirks by defining exact GUID constant locally
static const PROPERTYKEY kPkeyFriendlyName = {
    {0xa45c254e, 0xdf1c, 0x4efd, {0x80, 0x20, 0x67, 0xd1, 0x46, 0xa8, 0x50, 0xe0}}, 14
};

UsbAudioHaptics::UsbAudioHaptics() = default;

UsbAudioHaptics::~UsbAudioHaptics() {
    Stop();
}

void UsbAudioHaptics::Start() {
    bool expected = false;
    if (!m_running.compare_exchange_strong(expected, true)) return;
    m_thread = std::thread(&UsbAudioHaptics::RenderLoop, this);
}

void UsbAudioHaptics::Stop() {
    bool expected = true;
    if (m_running.compare_exchange_strong(expected, false)) {
        if (m_thread.joinable()) {
            m_thread.join();
        }
    }
}

void UsbAudioHaptics::SetActiveCommand(bool enableStream, float left01, float right01, float freqLeftHz, float freqRightHz) {
    m_wantStream.store(enableStream, std::memory_order_relaxed);
    m_leftAmp.store(mathu::Clamp01(left01), std::memory_order_relaxed);
    m_rightAmp.store(mathu::Clamp01(right01), std::memory_order_relaxed);
    m_leftHz.store(std::clamp(freqLeftHz, 24.0f, 180.0f), std::memory_order_relaxed);
    m_rightHz.store(std::clamp(freqRightHz, 28.0f, 220.0f), std::memory_order_relaxed);
}

UsbAudioStatus UsbAudioHaptics::GetStatus() const {
    return static_cast<UsbAudioStatus>(m_status.load(std::memory_order_relaxed));
}

static bool ContainsLower(const wchar_t* s, const wchar_t* needle) {
    if (!s || !needle) return false;
    std::wstring low(s);
    for (wchar_t& ch : low) ch = static_cast<wchar_t>(std::towlower(ch));
    return low.find(needle) != std::wstring::npos;
}

static bool ContainsControllerName(const wchar_t* s) {
    return ContainsLower(s, L"dualsense") || ContainsLower(s, L"wireless controller");
}

void UsbAudioHaptics::RenderLoop() {
    HRESULT hrCo = CoInitializeEx(nullptr, COINIT_MULTITHREADED);
    const bool coInitOk = SUCCEEDED(hrCo) || (hrCo == RPC_E_CHANGED_MODE);

    float phaseL = 0.0f;
    float phaseR = 0.0f;

    while (m_running.load(std::memory_order_relaxed)) {
        if (!m_wantStream.load(std::memory_order_relaxed)) {
            m_status.store(static_cast<int>(UsbAudioStatus::DisabledHidMode), std::memory_order_relaxed);
            std::this_thread::sleep_for(std::chrono::milliseconds(40));
            continue;
        }

        IMMDeviceEnumerator* pEnum = nullptr;
        IMMDeviceCollection* pColl = nullptr;
        IMMDevice* pTargetDev = nullptr;
        IAudioClient* pClient = nullptr;
        IAudioRenderClient* pRender = nullptr;
        WAVEFORMATEX* pwfx = nullptr;

        HRESULT hr = CoCreateInstance(__uuidof(MMDeviceEnumerator), nullptr, CLSCTX_ALL,
                                      __uuidof(IMMDeviceEnumerator), reinterpret_cast<void**>(&pEnum));
        if (SUCCEEDED(hr) && pEnum) {
            hr = pEnum->EnumAudioEndpoints(eRender, DEVICE_STATE_ACTIVE, &pColl);
        }

        UINT count = 0;
        if (SUCCEEDED(hr) && pColl) {
            pColl->GetCount(&count);
        }

        for (UINT idx = 0; idx < count && !pTargetDev; ++idx) {
            IMMDevice* pDev = nullptr;
            if (FAILED(pColl->Item(idx, &pDev)) || !pDev) continue;

            IPropertyStore* pProps = nullptr;
            bool match = false;
            if (SUCCEEDED(pDev->OpenPropertyStore(STGM_READ, &pProps)) && pProps) {
                PROPVARIANT varName;
                PropVariantInit(&varName);
                if (SUCCEEDED(pProps->GetValue(kPkeyFriendlyName, &varName)) && varName.vt == VT_LPWSTR) {
                    match = ContainsControllerName(varName.pwszVal);
                }
                PropVariantClear(&varName);
                pProps->Release();
            }
            if (match) {
                pTargetDev = pDev;
            } else {
                pDev->Release();
            }
        }

        bool valid4Ch = false;
        if (pTargetDev) {
            IAudioClient2* pClient2 = nullptr;
            if (SUCCEEDED(pTargetDev->Activate(__uuidof(IAudioClient2), CLSCTX_ALL, nullptr,
                                               reinterpret_cast<void**>(&pClient2))) && pClient2) {
                AudioClientProperties props{};
                props.cbSize = sizeof(props);
                props.bIsOffload = FALSE;
                props.eCategory = AudioCategory_GameEffects;
                props.Options = AUDCLNT_STREAMOPTIONS_RAW;
                pClient2->SetClientProperties(&props); // Bypass OEM/Dolby/Intel SST APOs that drop Ch 3-4
                pClient = pClient2;
            } else {
                pTargetDev->Activate(__uuidof(IAudioClient), CLSCTX_ALL, nullptr, reinterpret_cast<void**>(&pClient));
            }

            if (pClient && SUCCEEDED(pClient->GetMixFormat(&pwfx)) && pwfx) {
                if (pwfx->nChannels >= 4 && pwfx->wBitsPerSample == 32) {
                    WAVEFORMATEX* initFmt = pwfx;
                    WAVEFORMATEXTENSIBLE fmtQuad{};
                    if (pwfx->wFormatTag == WAVE_FORMAT_EXTENSIBLE &&
                        pwfx->cbSize >= (sizeof(WAVEFORMATEXTENSIBLE) - sizeof(WAVEFORMATEX))) {
                        fmtQuad = *reinterpret_cast<const WAVEFORMATEXTENSIBLE*>(pwfx);
                        if (fmtQuad.dwChannelMask == 0) {
                            fmtQuad.dwChannelMask = 0x33; // SPEAKER_FRONT_L|R | SPEAKER_BACK_L|R (4.0 Quad)
                            initFmt = &fmtQuad.Format;
                        }
                    }

                    HRESULT hrInit = pClient->Initialize(AUDCLNT_SHAREMODE_SHARED, 0, 300000, 0, initFmt, nullptr);
                    if (FAILED(hrInit) && initFmt != pwfx) {
                        hrInit = pClient->Initialize(AUDCLNT_SHAREMODE_SHARED, 0, 300000, 0, pwfx, nullptr);
                    }
                    if (SUCCEEDED(hrInit)) {
                        if (SUCCEEDED(pClient->GetService(__uuidof(IAudioRenderClient),
                                                          reinterpret_cast<void**>(&pRender))) && pRender) {
                            if (SUCCEEDED(pClient->Start())) {
                                valid4Ch = true;
                            }
                        }
                    }
                }
            }
        }

        if (!valid4Ch) {
            m_status.store(static_cast<int>(UsbAudioStatus::FallbackStereoOrMissing), std::memory_order_relaxed);
            if (pwfx) CoTaskMemFree(pwfx);
            if (pRender) pRender->Release();
            if (pClient) pClient->Release();
            if (pTargetDev) pTargetDev->Release();
            if (pColl) pColl->Release();
            if (pEnum) pEnum->Release();

            for (int w = 0; w < 15 && m_running.load(std::memory_order_relaxed) && m_wantStream.load(std::memory_order_relaxed); ++w) {
                std::this_thread::sleep_for(std::chrono::milliseconds(40));
            }
            continue;
        }

        m_status.store(static_cast<int>(UsbAudioStatus::Active4Ch), std::memory_order_relaxed);
        UINT32 bufferFrames = 0;
        pClient->GetBufferSize(&bufferFrames);
        const float sr = static_cast<float>(pwfx->nSamplesPerSec > 0 ? pwfx->nSamplesPerSec : 48000);
        const uint32_t nCh = pwfx->nChannels;

        while (m_running.load(std::memory_order_relaxed) && m_wantStream.load(std::memory_order_relaxed)) {
            UINT32 padding = 0;
            if (FAILED(pClient->GetCurrentPadding(&padding))) break;
            const UINT32 avail = (bufferFrames > padding) ? (bufferFrames - padding) : 0;
            if (avail > 0) {
                BYTE* pData = nullptr;
                if (SUCCEEDED(pRender->GetBuffer(avail, &pData)) && pData) {
                    float* out = reinterpret_cast<float*>(pData);
                    const float ampL = m_leftAmp.load(std::memory_order_relaxed) * 0.82f;
                    const float ampR = m_rightAmp.load(std::memory_order_relaxed) * 0.82f;
                    const float dPhaseL = mathu::kTwoPi * m_leftHz.load(std::memory_order_relaxed) / sr;
                    const float dPhaseR = mathu::kTwoPi * m_rightHz.load(std::memory_order_relaxed) / sr;

                    for (UINT32 f = 0; f < avail; ++f) {
                        phaseL += dPhaseL;
                        if (phaseL >= mathu::kTwoPi) phaseL -= mathu::kTwoPi;
                        phaseR += dPhaseR;
                        if (phaseR >= mathu::kTwoPi) phaseR -= mathu::kTwoPi;

                        const float vcmL = ampL * std::sin(phaseL);
                        const float vcmR = ampR * std::sin(phaseR);

                        // Channels 0 & 1 (Controller Speaker/Headphone) MUST stay strictly 0.0f!
                        // Channels 2 & 3 drive the Left & Right VCM haptic voice coils directly.
                        for (uint32_t c = 0; c < nCh; ++c) {
                            out[f * nCh + c] = 0.0f;
                        }
                        out[f * nCh + 2] = vcmL;
                        out[f * nCh + 3] = vcmR;
                    }
                    pRender->ReleaseBuffer(avail, 0);
                }
            }
            std::this_thread::sleep_for(std::chrono::milliseconds(6));
        }

        pClient->Stop();
        if (pwfx) CoTaskMemFree(pwfx);
        if (pRender) pRender->Release();
        if (pClient) pClient->Release();
        if (pTargetDev) pTargetDev->Release();
        if (pColl) pColl->Release();
        if (pEnum) pEnum->Release();
    }

    if (coInitOk && hrCo != RPC_E_CHANGED_MODE) {
        CoUninitialize();
    }
}
