#include "audio/AudioSyncEngine.h"
#include "core/MathUtil.h"

#include <windows.h>
#include <mmdeviceapi.h>
#include <audioclient.h>
#include <audiopolicy.h>
#include <endpointvolume.h>
#include <audiosessiontypes.h>

#ifndef __IAudioMeterInformation_INTERFACE_DEFINED__
#define __IAudioMeterInformation_INTERFACE_DEFINED__
MIDL_INTERFACE("C02216F6-8C67-4B5B-9D00-D008E73E0064")
IAudioMeterInformation : public IUnknown {
    virtual HRESULT STDMETHODCALLTYPE GetPeakValue(float* pfPeak) = 0;
    virtual HRESULT STDMETHODCALLTYPE GetMeteringChannelCount(UINT* pnChannelCount) = 0;
    virtual HRESULT STDMETHODCALLTYPE GetChannelsPeakValues(UINT32 u32ChannelCount, float* afPeakValues) = 0;
    virtual HRESULT STDMETHODCALLTYPE QueryHardwareSupport(DWORD* pdwHardwareSupportMask) = 0;
};
#ifdef __CRT_UUID_DECL
__CRT_UUID_DECL(IAudioMeterInformation, 0xc02216f6, 0x8c67, 0x4b5b, 0x9d, 0x00, 0xd0, 0x08, 0xe7, 0x3e, 0x00, 0x64)
#endif
#endif
#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstring>
#include <cwctype>
#include <string>
#include <vector>

#ifndef AUDCLNT_STREAMFLAGS_LOOPBACK
#define AUDCLNT_STREAMFLAGS_LOOPBACK 0x00020000
#endif

#ifndef WAVE_FORMAT_IEEE_FLOAT
#define WAVE_FORMAT_IEEE_FLOAT 0x0003
#endif

#ifndef WAVE_FORMAT_EXTENSIBLE
#define WAVE_FORMAT_EXTENSIBLE 0xFFFE
#endif

void AudioSyncEngine::Biquad::ConfigureBandpass(float sampleRate, float centerHz, float q) {
    if (sampleRate <= 1000.0f) sampleRate = 48000.0f;
    const float w0 = mathu::kTwoPi * std::clamp(centerHz, 15.0f, sampleRate * 0.45f) / sampleRate;
    const float cosW0 = std::cos(w0);
    const float sinW0 = std::sin(w0);
    const float alpha = sinW0 / (2.0f * std::max(0.25f, q));
    const float a0 = 1.0f + alpha;
    b0 = (alpha) / a0;
    b1 = 0.0f;
    b2 = (-alpha) / a0;
    a1 = (-2.0f * cosW0) / a0;
    a2 = (1.0f - alpha) / a0;
}

float AudioSyncEngine::Biquad::Step(float x) {
    const float y = b0 * x + z1;
    z1 = b1 * x - a1 * y + z2;
    z2 = b2 * x - a2 * y;
    return y;
}

AudioSyncEngine::AudioSyncEngine() {
    ResetDsp();
}

AudioSyncEngine::~AudioSyncEngine() {
    Stop();
}

void AudioSyncEngine::ResetDsp() {
    std::lock_guard<std::mutex> lock(m_mutex);
    m_configuredRate = 48000;
    m_lowBp.ConfigureBandpass(48000.0f, 58.0f, 0.90f);  // 25..95 Hz engine/starter/thud band
    m_midBp.ConfigureBandpass(48000.0f, 175.0f, 0.85f); // 95..320 Hz exhaust/surface texture band
    m_lowBp.Reset();
    m_midBp.Reset();
    m_lowFastEnv = 0.0f;
    m_lowSlowEnv = 0.0f;
    m_midEnv = 0.0f;
    m_transientEnv = 0.0f;
    m_prevLowSample = 0.0f;
    m_zeroCrossCount = 0;
    m_sampleCounter = 0;
    m_estHz = 55.0f;
    m_ets2SessionGain = 1.0f;
    m_ets2SessionPeak = 1.0f;
    m_metrics = AudioSyncMetrics{};
}

void AudioSyncEngine::SetSessionGate(float ets2SessionGain01, float ets2SessionPeak01) {
    std::lock_guard<std::mutex> lock(m_mutex);
    m_ets2SessionGain = mathu::Clamp01(ets2SessionGain01);
    m_ets2SessionPeak = mathu::Clamp01(ets2SessionPeak01);
}

static bool IsEts2OrAtsProcessId(DWORD pid) {
    if (pid == 0) return false;
    HANDLE hProc = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, pid);
    if (!hProc) return false;
    wchar_t pathBuf[MAX_PATH] = {};
    DWORD sz = MAX_PATH;
    bool match = false;
    if (QueryFullProcessImageNameW(hProc, 0, pathBuf, &sz) && sz > 0) {
        std::wstring low(pathBuf, sz);
        for (wchar_t& ch : low) ch = static_cast<wchar_t>( std::towlower(ch));
        if (low.find(L"eurotrucks2.exe") != std::wstring::npos ||
            low.find(L"amtrucks.exe") != std::wstring::npos) {
            match = true;
        }
    }
    CloseHandle(hProc);
    return match;
}

static void QueryEts2SessionActivity(IAudioSessionManager2* pSessMgr,
                                     float& outSessionGain01,
                                     float& outEts2Peak01) {
    outSessionGain01 = 0.0f;
    outEts2Peak01 = 0.0f;
    if (!pSessMgr) return;

    IAudioSessionEnumerator* pEnum = nullptr;
    if (FAILED(pSessMgr->GetSessionEnumerator(&pEnum)) || !pEnum) return;

    int count = 0;
    pEnum->GetCount(&count);
    float ets2Peak = 0.0f;
    float otherPeak = 0.0f;

    for (int i = 0; i < count; ++i) {
        IAudioSessionControl* pCtrl = nullptr;
        if (FAILED(pEnum->GetSession(i, &pCtrl)) || !pCtrl) continue;

        IAudioSessionControl2* pCtrl2 = nullptr;
        IAudioMeterInformation* pMeter = nullptr;
        DWORD pid = 0;
        float peak = 0.0f;

        if (SUCCEEDED(pCtrl->QueryInterface(__uuidof(IAudioSessionControl2), reinterpret_cast<void**>(&pCtrl2))) && pCtrl2) {
            pCtrl2->GetProcessId(&pid);
        }
        if (SUCCEEDED(pCtrl->QueryInterface(__uuidof(IAudioMeterInformation), reinterpret_cast<void**>(&pMeter))) && pMeter) {
            pMeter->GetPeakValue(&peak);
        }

        if (peak > 0.0005f) {
            if (IsEts2OrAtsProcessId(pid)) {
                ets2Peak = std::max(ets2Peak, peak);
            } else if (pid != 0) {
                otherPeak = std::max(otherPeak, peak);
            }
        }

        if (pMeter) pMeter->Release();
        if (pCtrl2) pCtrl2->Release();
        pCtrl->Release();
    }
    pEnum->Release();

    // Strict isolation: if eurotrucks2.exe / amtrucks.exe is silent or not running,
    // background music/Discord/YouTube must NEVER pass through to haptics.
    if (ets2Peak <= 0.0015f) {
        outSessionGain01 = 0.0f;
        outEts2Peak01 = 0.0f;
        return;
    }

    outEts2Peak01 = mathu::Clamp01(ets2Peak);
    outSessionGain01 = mathu::Clamp01(ets2Peak / std::max(0.001f, ets2Peak + 0.85f * otherPeak));
}

void AudioSyncEngine::Start() {
    bool expected = false;
    if (!m_running.compare_exchange_strong(expected, true)) return;
    m_thread = std::thread(&AudioSyncEngine::CaptureLoop, this);
}

void AudioSyncEngine::Stop() {
    bool expected = true;
    if (m_running.compare_exchange_strong(expected, false)) {
        if (m_thread.joinable()) {
            m_thread.join();
        }
    }
}

AudioSyncMetrics AudioSyncEngine::GetMetrics() const {
    std::lock_guard<std::mutex> lock(m_mutex);
    return m_metrics;
}

void AudioSyncEngine::ProcessSamples(const float* interleavedSamples, uint32_t frames, uint32_t channels, uint32_t sampleRate) {
    if (frames == 0 || channels == 0) return;
    std::lock_guard<std::mutex> lock(m_mutex);

    if (sampleRate != m_configuredRate && sampleRate >= 8000) {
        m_configuredRate = sampleRate;
        m_lowBp.ConfigureBandpass(static_cast<float>(sampleRate), 58.0f, 0.90f);
        m_midBp.ConfigureBandpass(static_cast<float>(sampleRate), 175.0f, 0.85f);
    }

    const float sr = static_cast<float>(m_configuredRate > 0 ? m_configuredRate : 48000);
    const float fastAttack = 1.0f - std::exp(-1.0f / (sr * 0.006f));
    const float fastRelease = 1.0f - std::exp(-1.0f / (sr * 0.045f));
    const float slowCoeff = 1.0f - std::exp(-1.0f / (sr * 0.160f));
    const float transRelease = 1.0f - std::exp(-1.0f / (sr * 0.055f));

    const float sessGain = (m_ets2SessionGain <= 0.001f) ? 0.0f : m_ets2SessionGain;

    for (uint32_t i = 0; i < frames; ++i) {
        float mono = 0.0f;
        if (interleavedSamples != nullptr && sessGain > 0.0f) {
            const uint32_t useCh = std::min<uint32_t>(channels, 2u);
            for (uint32_t c = 0; c < useCh; ++c) {
                mono += interleavedSamples[i * channels + c];
            }
            mono = (mono / static_cast<float>(useCh)) * sessGain;
        }

        const float low = m_lowBp.Step(mono);
        const float mid = m_midBp.Step(mono);
        const float absLow = std::abs(low);
        const float absMid = std::abs(mid);

        m_lowFastEnv += ((absLow > m_lowFastEnv) ? fastAttack : fastRelease) * (absLow - m_lowFastEnv);
        m_lowSlowEnv += slowCoeff * (absLow - m_lowSlowEnv);
        m_midEnv += ((absMid > m_midEnv) ? fastAttack : fastRelease) * (absMid - m_midEnv);

        const float onset = std::max(0.0f, m_lowFastEnv - m_lowSlowEnv * 1.15f);
        if (onset * 4.2f > m_transientEnv) {
            m_transientEnv = std::min(1.0f, onset * 4.2f);
        } else {
            m_transientEnv += transRelease * (0.0f - m_transientEnv);
        }

        if ((m_prevLowSample <= 0.0f && low > 0.0f) && absLow > 0.004f) {
            ++m_zeroCrossCount;
        }
        m_prevLowSample = low;
        ++m_sampleCounter;
        if (m_sampleCounter >= static_cast<uint32_t>(sr * 0.10f)) {
            const float winSec = static_cast<float>(m_sampleCounter) / sr;
            const float rawHz = static_cast<float>(m_zeroCrossCount) / std::max(0.02f, winSec);
            if (rawHz >= 22.0f && rawHz <= 140.0f) {
                m_estHz = 0.65f * m_estHz + 0.35f * rawHz;
            }
            m_zeroCrossCount = 0;
            m_sampleCounter = 0;
        }
    }

    // Normalize with a small noise-floor gate so silent desktop noise yields strictly 0.
    auto gateNorm = [](float env, float floorVal, float fullScale) {
        if (env <= floorVal) return 0.0f;
        return mathu::Clamp01((env - floorVal) / std::max(0.001f, fullScale - floorVal));
    };

    m_metrics.captureReady = true;
    if (sessGain <= 0.0f) {
        m_metrics.lowBand01 = 0.0f;
        m_metrics.midBand01 = 0.0f;
        m_metrics.transient01 = 0.0f;
        m_metrics.ets2ProcessAudioDetected = false;
    } else {
        const float peakCap = std::clamp(m_ets2SessionPeak * 3.5f, 0.0f, 1.0f);
        m_metrics.lowBand01 = std::min(peakCap, gateNorm(m_lowFastEnv, 0.0035f, 0.16f));
        m_metrics.midBand01 = std::min(peakCap, gateNorm(m_midEnv, 0.0030f, 0.14f));
        m_metrics.transient01 = std::min(peakCap, gateNorm(m_transientEnv, 0.015f, 0.55f));
        m_metrics.estFundamentalHz = std::clamp(m_estHz, 28.0f, 130.0f);
        m_metrics.ets2ProcessAudioDetected = (m_metrics.lowBand01 > 0.01f || m_metrics.midBand01 > 0.01f);
    }
}

void AudioSyncEngine::CaptureLoop() {
    HRESULT hrCo = CoInitializeEx(nullptr, COINIT_MULTITHREADED);
    const bool coInitOk = SUCCEEDED(hrCo) || (hrCo == RPC_E_CHANGED_MODE);

    while (m_running.load(std::memory_order_relaxed)) {
        IMMDeviceEnumerator* pEnum = nullptr;
        IMMDevice* pDevice = nullptr;
        IAudioClient* pAudioClient = nullptr;
        IAudioCaptureClient* pCapture = nullptr;
        IAudioSessionManager2* pSessionMgr = nullptr;
        WAVEFORMATEX* pwfx = nullptr;

        HRESULT hr = CoCreateInstance(__uuidof(MMDeviceEnumerator), nullptr, CLSCTX_ALL,
                                      __uuidof(IMMDeviceEnumerator), reinterpret_cast<void**>(&pEnum));
        if (SUCCEEDED(hr) && pEnum) {
            hr = pEnum->GetDefaultAudioEndpoint(eRender, eConsole, &pDevice);
        }
        if (SUCCEEDED(hr) && pDevice) {
            pDevice->Activate(__uuidof(IAudioSessionManager2), CLSCTX_ALL, nullptr,
                              reinterpret_cast<void**>(&pSessionMgr));
            hr = pDevice->Activate(__uuidof(IAudioClient), CLSCTX_ALL, nullptr, reinterpret_cast<void**>(&pAudioClient));
        }
        if (SUCCEEDED(hr) && pAudioClient) {
            hr = pAudioClient->GetMixFormat(&pwfx);
        }
        if (SUCCEEDED(hr) && pwfx) {
            // 20 ms loopback buffer
            hr = pAudioClient->Initialize(AUDCLNT_SHAREMODE_SHARED,
                                          AUDCLNT_STREAMFLAGS_LOOPBACK,
                                          200000, 0, pwfx, nullptr);
        }
        if (SUCCEEDED(hr) && pAudioClient) {
            hr = pAudioClient->GetService(__uuidof(IAudioCaptureClient), reinterpret_cast<void**>(&pCapture));
        }
        if (SUCCEEDED(hr) && pAudioClient && pCapture) {
            hr = pAudioClient->Start();
        }

        if (SUCCEEDED(hr) && pCapture && pwfx) {
            {
                std::lock_guard<std::mutex> lock(m_mutex);
                m_metrics.captureReady = true;
                m_ets2SessionGain = 0.0f;
                m_ets2SessionPeak = 0.0f;
            }
            const uint32_t sampleRate = pwfx->nSamplesPerSec;
            const uint32_t channels = pwfx->nChannels;
            const uint16_t bits = pwfx->wBitsPerSample;

            std::vector<float> convBuf;
            auto lastSessionPoll = std::chrono::steady_clock::now() - std::chrono::milliseconds(100);

            while (m_running.load(std::memory_order_relaxed)) {
                const auto now = std::chrono::steady_clock::now();
                if (pSessionMgr && (now - lastSessionPoll >= std::chrono::milliseconds(45))) {
                    lastSessionPoll = now;
                    float sessGain = 0.0f;
                    float sessPeak = 0.0f;
                    QueryEts2SessionActivity(pSessionMgr, sessGain, sessPeak);
                    SetSessionGate(sessGain, sessPeak);
                }

                UINT32 packetLength = 0;
                hr = pCapture->GetNextPacketSize(&packetLength);
                if (FAILED(hr)) break;

                if (packetLength == 0) {
                    // Decay envelopes smoothly when no packets are queued (silence)
                    ProcessSamples(nullptr, sampleRate / 100, channels, sampleRate);
                    std::this_thread::sleep_for(std::chrono::milliseconds(8));
                    continue;
                }

                while (packetLength > 0 && m_running.load(std::memory_order_relaxed)) {
                    BYTE* pData = nullptr;
                    UINT32 numFrames = 0;
                    DWORD flags = 0;
                    hr = pCapture->GetBuffer(&pData, &numFrames, &flags, nullptr, nullptr);
                    if (FAILED(hr)) break;

                    const bool silent = (flags & AUDCLNT_BUFFERFLAGS_SILENT) != 0 || (pData == nullptr);
                    if (silent) {
                        ProcessSamples(nullptr, numFrames, channels, sampleRate);
                    } else if (bits == 32) {
                        ProcessSamples(reinterpret_cast<const float*>(pData), numFrames, channels, sampleRate);
                    } else if (bits == 16) {
                        const int16_t* s16 = reinterpret_cast<const int16_t*>(pData);
                        const size_t total = static_cast<size_t>(numFrames) * channels;
                        convBuf.resize(total);
                        for (size_t k = 0; k < total; ++k) {
                            convBuf[k] = static_cast<float>(s16[k]) / 32768.0f;
                        }
                        ProcessSamples(convBuf.data(), numFrames, channels, sampleRate);
                    }
                    pCapture->ReleaseBuffer(numFrames);
                    hr = pCapture->GetNextPacketSize(&packetLength);
                    if (FAILED(hr)) break;
                }
                std::this_thread::sleep_for(std::chrono::milliseconds(5));
            }
        } else {
            std::lock_guard<std::mutex> lock(m_mutex);
            m_metrics = AudioSyncMetrics{};
        }

        if (pAudioClient) pAudioClient->Stop();
        if (pwfx) CoTaskMemFree(pwfx);
        if (pCapture) pCapture->Release();
        if (pAudioClient) pAudioClient->Release();
        if (pSessionMgr) pSessionMgr->Release();
        if (pDevice) pDevice->Release();
        if (pEnum) pEnum->Release();

        for (int w = 0; w < 20 && m_running.load(std::memory_order_relaxed); ++w) {
            std::this_thread::sleep_for(std::chrono::milliseconds(50));
        }
    }

    if (coInitOk && hrCo != RPC_E_CHANGED_MODE) {
        CoUninitialize();
    }
}
