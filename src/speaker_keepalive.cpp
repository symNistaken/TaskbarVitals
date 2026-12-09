#include "speaker_keepalive.h"

#include <windows.h>
#include <mmdeviceapi.h>
#include <audioclient.h>
#include <mmreg.h>

#include <map>
#include <mutex>
#include <vector>

namespace {

// PKEY_Device_ContainerId {8C7ED206-3F8A-4827-B3AB-AE9E1FAEFC6C}, 2
const PROPERTYKEY kContainerId = { { 0x8C7ED206, 0x3F8A, 0x4827, { 0xB3, 0xAB, 0xAE, 0x9E, 0x1F, 0xAE, 0xFC, 0x6C } }, 2 };
// PKEY_AudioEndpoint_FormFactor {1DA5D803-D492-4EDD-8C23-E0C0FFEE7F0E}, 0
const PROPERTYKEY kFormFactor = { { 0x1DA5D803, 0xD492, 0x4EDD, { 0x8C, 0x23, 0xE0, 0xC0, 0xFF, 0xEE, 0x7F, 0x0E } }, 0 };
// KSDATAFORMAT_SUBTYPE_IEEE_FLOAT {00000003-0000-0010-8000-00AA00389B71}
const GUID kSubtypeFloat = { 0x00000003, 0x0000, 0x0010, { 0x80, 0x00, 0x00, 0xAA, 0x00, 0x38, 0x9B, 0x71 } };

constexpr DWORD kTickMs = 250;              // refill the buffer this often
constexpr ULONGLONG kRescanMs = 5000;       // look for arrived or removed endpoints this often
constexpr REFERENCE_TIME kBuffer = 10000000;  // 1 s, in 100 ns units

std::mutex g_lock;
std::set<std::wstring> g_targets;
HANDLE g_thread = nullptr;
HANDLE g_wake = nullptr;
HANDLE g_stop = nullptr;

struct Stream {
    IAudioClient* client = nullptr;
    IAudioRenderClient* render = nullptr;
    UINT32 frames = 0;
    WORD channels = 0;
    bool isFloat = false;
    bool is16 = false;
    WORD blockAlign = 0;
};

unsigned g_rng = 0x2545F491u;

// -1, 0 or +1.
int Dither() {
    g_rng = g_rng * 1664525u + 1013904223u;
    return static_cast<int>((g_rng >> 16) % 3u) - 1;
}

void Close(Stream& s) {
    if (s.client) s.client->Stop();
    if (s.render) s.render->Release();
    if (s.client) s.client->Release();
    s = Stream{};
}

// Writes as many dither frames as the buffer has room for. False when the endpoint is gone.
bool Fill(Stream& s) {
    UINT32 padding = 0;
    if (FAILED(s.client->GetCurrentPadding(&padding))) return false;
    const UINT32 room = s.frames - padding;
    if (!room) return true;
    BYTE* data = nullptr;
    if (FAILED(s.render->GetBuffer(room, &data)) || !data) return false;
    const UINT32 samples = room * s.channels;
    if (s.isFloat) {
        auto* f = reinterpret_cast<float*>(data);
        for (UINT32 i = 0; i < samples; i++) f[i] = static_cast<float>(Dither()) * speaker_keepalive::kDitherPeak;
    } else if (s.is16) {
        auto* p = reinterpret_cast<INT16*>(data);
        for (UINT32 i = 0; i < samples; i++) p[i] = static_cast<INT16>(Dither());
    } else {
        ZeroMemory(data, static_cast<SIZE_T>(room) * s.blockAlign);  // rare mix formats: plain silence
    }
    return SUCCEEDED(s.render->ReleaseBuffer(room, 0));
}

bool Open(IMMDevice* dev, Stream& s) {
    if (FAILED(dev->Activate(__uuidof(IAudioClient), CLSCTX_INPROC_SERVER, nullptr,
                             reinterpret_cast<void**>(&s.client))) || !s.client)
        return false;
    WAVEFORMATEX* fmt = nullptr;
    bool ok = SUCCEEDED(s.client->GetMixFormat(&fmt)) && fmt;
    if (ok) {
        s.channels = fmt->nChannels;
        s.blockAlign = fmt->nBlockAlign;
        if (fmt->wFormatTag == WAVE_FORMAT_IEEE_FLOAT) {
            s.isFloat = fmt->wBitsPerSample == 32;
        } else if (fmt->wFormatTag == WAVE_FORMAT_EXTENSIBLE && fmt->cbSize >= 22) {
            const auto* ext = reinterpret_cast<const WAVEFORMATEXTENSIBLE*>(fmt);
            s.isFloat = IsEqualGUID(ext->SubFormat, kSubtypeFloat) && fmt->wBitsPerSample == 32;
            s.is16 = !s.isFloat && fmt->wBitsPerSample == 16;
        } else {
            s.is16 = fmt->wFormatTag == WAVE_FORMAT_PCM && fmt->wBitsPerSample == 16;
        }
        ok = SUCCEEDED(s.client->Initialize(AUDCLNT_SHAREMODE_SHARED, 0, kBuffer, 0, fmt, nullptr)) &&
             SUCCEEDED(s.client->GetBufferSize(&s.frames)) && s.frames &&
             SUCCEEDED(s.client->GetService(__uuidof(IAudioRenderClient), reinterpret_cast<void**>(&s.render))) &&
             s.render && Fill(s) && SUCCEEDED(s.client->Start());
        CoTaskMemFree(fmt);
    }
    if (!ok) Close(s);
    return ok;
}

std::wstring ContainerOf(IPropertyStore* props) {
    std::wstring id;
    PROPVARIANT pv;
    PropVariantInit(&pv);
    if (SUCCEEDED(props->GetValue(kContainerId, &pv)) && pv.vt == VT_CLSID && pv.puuid) {
        wchar_t g[64];
        if (StringFromGUID2(*pv.puuid, g, 64)) id = g;
    }
    PropVariantClear(&pv);
    return id;
}

unsigned long FormFactorOf(IPropertyStore* props) {
    unsigned long ff = 0xFFFFFFFFul;
    PROPVARIANT pv;
    PropVariantInit(&pv);
    if (SUCCEEDED(props->GetValue(kFormFactor, &pv)) && pv.vt == VT_UI4) ff = pv.ulVal;
    PropVariantClear(&pv);
    return ff;
}

// Endpoint ID -> container GUID of the active music endpoints that belong to a target.
std::map<std::wstring, std::wstring> FindEndpoints(IMMDeviceEnumerator* en, const std::set<std::wstring>& targets) {
    std::map<std::wstring, std::wstring> out;
    IMMDeviceCollection* list = nullptr;
    if (FAILED(en->EnumAudioEndpoints(eRender, DEVICE_STATE_ACTIVE, &list)) || !list) return out;
    UINT count = 0;
    list->GetCount(&count);
    for (UINT i = 0; i < count; i++) {
        IMMDevice* dev = nullptr;
        if (FAILED(list->Item(i, &dev)) || !dev) continue;
        IPropertyStore* props = nullptr;
        if (SUCCEEDED(dev->OpenPropertyStore(STGM_READ, &props)) && props) {
            const std::wstring container = ContainerOf(props);
            LPWSTR id = nullptr;
            if (targets.count(container) && speaker_keepalive::IsMusicFormFactor(FormFactorOf(props)) &&
                SUCCEEDED(dev->GetId(&id)) && id) {
                out[id] = container;
                CoTaskMemFree(id);
            }
            props->Release();
        }
        dev->Release();
    }
    list->Release();
    return out;
}

DWORD InputIdleMs() {
    LASTINPUTINFO lii = { sizeof(lii) };
    return GetLastInputInfo(&lii) ? GetTickCount() - lii.dwTime : 0;
}

DWORD WINAPI Worker(LPVOID) {
    const HRESULT init = CoInitializeEx(nullptr, COINIT_MULTITHREADED);
    IMMDeviceEnumerator* en = nullptr;
    CoCreateInstance(__uuidof(MMDeviceEnumerator), nullptr, CLSCTX_INPROC_SERVER, __uuidof(IMMDeviceEnumerator),
                     reinterpret_cast<void**>(&en));
    std::map<std::wstring, Stream> streams;  // by endpoint ID
    ULONGLONG lastScan = 0;
    bool forceScan = true;
    HANDLE events[2] = { g_stop, g_wake };
    for (;;) {
        std::set<std::wstring> targets;
        {
            std::lock_guard<std::mutex> guard(g_lock);
            targets = g_targets;
        }
        const bool run = en && speaker_keepalive::ShouldRun(!targets.empty(), InputIdleMs());
        if (!run) {
            for (auto& [id, s] : streams) Close(s);
            streams.clear();
            forceScan = true;
        } else {
            for (auto it = streams.begin(); it != streams.end();) {
                if (Fill(it->second)) {
                    ++it;
                } else {  // endpoint removed or invalidated: reopen on the next scan if it is back
                    Close(it->second);
                    it = streams.erase(it);
                    forceScan = true;
                }
            }
            const ULONGLONG now = GetTickCount64();
            if (forceScan || now - lastScan >= kRescanMs) {
                lastScan = now;
                forceScan = false;
                const auto wanted = FindEndpoints(en, targets);
                for (auto it = streams.begin(); it != streams.end();) {
                    if (wanted.count(it->first)) {
                        ++it;
                    } else {
                        Close(it->second);
                        it = streams.erase(it);
                    }
                }
                for (const auto& [id, container] : wanted) {
                    if (streams.count(id)) continue;
                    IMMDevice* dev = nullptr;
                    if (SUCCEEDED(en->GetDevice(id.c_str(), &dev)) && dev) {
                        Stream s;
                        if (Open(dev, s)) streams[id] = s;
                        dev->Release();
                    }
                }
            }
        }
        const DWORD wait = WaitForMultipleObjects(2, events, FALSE, streams.empty() ? 5000 : kTickMs);
        if (wait == WAIT_OBJECT_0) break;
        if (wait == WAIT_OBJECT_0 + 1) forceScan = true;
    }
    for (auto& [id, s] : streams) Close(s);
    if (en) en->Release();
    if (SUCCEEDED(init)) CoUninitialize();
    return 0;
}

}  // namespace

namespace speaker_keepalive {

void SetTargets(const std::set<std::wstring>& containers) {
    {
        std::lock_guard<std::mutex> guard(g_lock);
        g_targets = containers;
    }
    if (!g_thread) {
        if (containers.empty()) return;  // nothing to keep awake: no thread at all
        g_stop = CreateEventW(nullptr, TRUE, FALSE, nullptr);
        g_wake = CreateEventW(nullptr, FALSE, FALSE, nullptr);
        if (!g_stop || !g_wake) return;
        g_thread = CreateThread(nullptr, 0, Worker, nullptr, 0, nullptr);
    }
    if (g_wake) SetEvent(g_wake);
}

void Shutdown() {
    if (g_thread) {
        SetEvent(g_stop);
        WaitForSingleObject(g_thread, 3000);
        CloseHandle(g_thread);
        g_thread = nullptr;
    }
    if (g_stop) { CloseHandle(g_stop); g_stop = nullptr; }
    if (g_wake) { CloseHandle(g_wake); g_wake = nullptr; }
}

}  // namespace speaker_keepalive
