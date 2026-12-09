#include "mic_switch.h"

#include <windows.h>
#include <mmdeviceapi.h>

#include <algorithm>
#include <atomic>
#include <cwctype>

// Undocumented IPolicyConfig interface used on Windows 7/8/10/11 to change the default audio endpoint.
// Kept out of the anonymous namespace: with internal linkage GCC -O2 sees no implementation and drops calls.
struct AudioPolicyConfig : public IUnknown {
    virtual HRESULT STDMETHODCALLTYPE GetMixFormat(PCWSTR, void**) = 0;
    virtual HRESULT STDMETHODCALLTYPE GetDeviceFormat(PCWSTR, INT, void**) = 0;
    virtual HRESULT STDMETHODCALLTYPE ResetDeviceFormat(PCWSTR) = 0;
    virtual HRESULT STDMETHODCALLTYPE SetDeviceFormat(PCWSTR, void*, void*) = 0;
    virtual HRESULT STDMETHODCALLTYPE GetProcessingPeriod(PCWSTR, INT, PINT64, PINT64) = 0;
    virtual HRESULT STDMETHODCALLTYPE SetProcessingPeriod(PCWSTR, PINT64) = 0;
    virtual HRESULT STDMETHODCALLTYPE GetShareMode(PCWSTR, void*) = 0;
    virtual HRESULT STDMETHODCALLTYPE SetShareMode(PCWSTR, void*) = 0;
    virtual HRESULT STDMETHODCALLTYPE GetPropertyValue(PCWSTR, BOOL, const PROPERTYKEY&, PROPVARIANT*) = 0;
    virtual HRESULT STDMETHODCALLTYPE SetPropertyValue(PCWSTR, BOOL, const PROPERTYKEY&, PROPVARIANT*) = 0;
    virtual HRESULT STDMETHODCALLTYPE SetDefaultEndpoint(PCWSTR wszDeviceId, ERole role) = 0;
    virtual HRESULT STDMETHODCALLTYPE SetEndpointVisibility(PCWSTR, BOOL) = 0;
};

namespace {

const CLSID kClsidPolicyConfigClient = { 0x870AF99C, 0x171D, 0x4F9E, { 0xAF, 0x0D, 0xE6, 0x3D, 0xF4, 0x0C, 0x2B, 0xC9 } };
const IID kIidPolicyConfig = { 0xF8679F50, 0x850A, 0x41CF, { 0x9C, 0x72, 0x43, 0x0F, 0x29, 0x02, 0x90, 0xC8 } };
// PKEY_Device_FriendlyName {A45C254E-DF1C-4EFD-8020-67D146A850E0}, 14
const PROPERTYKEY kFriendlyName = { { 0xA45C254E, 0xDF1C, 0x4EFD, { 0x80, 0x20, 0x67, 0xD1, 0x46, 0xA8, 0x50, 0xE0 } }, 14 };

std::wstring EndpointId(IMMDevice* dev) {
    std::wstring id;
    LPWSTR raw = nullptr;
    if (SUCCEEDED(dev->GetId(&raw)) && raw) {
        id = raw;
        CoTaskMemFree(raw);
    }
    return id;
}

std::wstring FriendlyName(IMMDevice* dev) {
    std::wstring name;
    IPropertyStore* props = nullptr;
    if (SUCCEEDED(dev->OpenPropertyStore(STGM_READ, &props)) && props) {
        PROPVARIANT pv;
        PropVariantInit(&pv);
        if (SUCCEEDED(props->GetValue(kFriendlyName, &pv)) && pv.vt == VT_LPWSTR && pv.pwszVal)
            name = pv.pwszVal;
        PropVariantClear(&pv);
        props->Release();
    }
    return name;
}

std::wstring DefaultIdWithEnum(IMMDeviceEnumerator* en, EDataFlow flow, ERole role) {
    std::wstring id;
    IMMDevice* dev = nullptr;
    if (SUCCEEDED(en->GetDefaultAudioEndpoint(flow, role, &dev)) && dev) {
        id = EndpointId(dev);
        dev->Release();
    }
    return id;
}

std::vector<mic_switch::CaptureDevice> ListEndpoints(EDataFlow flow) {
    std::vector<mic_switch::CaptureDevice> out;
    HRESULT init = CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
    IMMDeviceEnumerator* en = nullptr;
    if (SUCCEEDED(CoCreateInstance(__uuidof(MMDeviceEnumerator), nullptr, CLSCTX_INPROC_SERVER,
                                   __uuidof(IMMDeviceEnumerator), reinterpret_cast<void**>(&en))) && en) {
        IMMDeviceCollection* list = nullptr;
        if (SUCCEEDED(en->EnumAudioEndpoints(flow, DEVICE_STATE_ACTIVE | DEVICE_STATE_UNPLUGGED, &list)) && list) {
            UINT count = 0;
            list->GetCount(&count);
            for (UINT i = 0; i < count; i++) {
                IMMDevice* dev = nullptr;
                if (FAILED(list->Item(i, &dev)) || !dev) continue;
                DWORD state = 0;
                dev->GetState(&state);
                mic_switch::CaptureDevice cd;
                cd.id = EndpointId(dev);
                cd.name = FriendlyName(dev);
                cd.active = (state == DEVICE_STATE_ACTIVE);
                if (!cd.id.empty()) {
                    if (cd.name.empty()) cd.name = cd.id;
                    out.push_back(std::move(cd));
                }
                dev->Release();
            }
            list->Release();
        }
        en->Release();
    }
    if (SUCCEEDED(init)) CoUninitialize();

    std::sort(out.begin(), out.end(), [](const mic_switch::CaptureDevice& a, const mic_switch::CaptureDevice& b) {
        if (a.active != b.active) return a.active > b.active;
        return _wcsicmp(a.name.c_str(), b.name.c_str()) < 0;
    });
    return out;
}

bool SetDefaultEndpointForFlow(const std::wstring& deviceId, EDataFlow flow) {
    if (deviceId.empty()) return false;
    bool ok = false;
    HRESULT init = CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
    IMMDeviceEnumerator* en = nullptr;
    if (SUCCEEDED(CoCreateInstance(__uuidof(MMDeviceEnumerator), nullptr, CLSCTX_INPROC_SERVER,
                                   __uuidof(IMMDeviceEnumerator), reinterpret_cast<void**>(&en))) && en) {
        IMMDevice* dev = nullptr;
        if (SUCCEEDED(en->GetDevice(deviceId.c_str(), &dev)) && dev) {
            DWORD state = 0;
            if (SUCCEEDED(dev->GetState(&state)) && state == DEVICE_STATE_ACTIVE) {
                const bool alreadyConsole = (DefaultIdWithEnum(en, flow, eConsole) == deviceId);
                const bool alreadyComm = (DefaultIdWithEnum(en, flow, eCommunications) == deviceId);
                if (alreadyConsole && alreadyComm) {
                    ok = true;
                } else {
                    AudioPolicyConfig* cfg = nullptr;
                    if (SUCCEEDED(CoCreateInstance(kClsidPolicyConfigClient, nullptr, CLSCTX_INPROC_SERVER,
                                                   kIidPolicyConfig, reinterpret_cast<void**>(&cfg))) && cfg) {
                        HRESULT hrConsole = cfg->SetDefaultEndpoint(deviceId.c_str(), eConsole);
                        cfg->SetDefaultEndpoint(deviceId.c_str(), eMultimedia);
                        cfg->SetDefaultEndpoint(deviceId.c_str(), eCommunications);
                        ok = SUCCEEDED(hrConsole);
                        cfg->Release();
                    }
                }
            }
            dev->Release();
        }
        en->Release();
    }
    if (SUCCEEDED(init)) CoUninitialize();
    return ok;
}

class EndpointNotifyClient final : public IMMNotificationClient {
public:
    EndpointNotifyClient(HWND hwnd, UINT msg) : m_hwnd(hwnd), m_msg(msg) {}

    ULONG STDMETHODCALLTYPE AddRef() override {
        return static_cast<ULONG>(++m_ref);
    }
    ULONG STDMETHODCALLTYPE Release() override {
        const long c = --m_ref;
        if (c == 0) delete this;
        return static_cast<ULONG>(c);
    }
    HRESULT STDMETHODCALLTYPE QueryInterface(REFIID riid, void** ppv) override {
        if (!ppv) return E_POINTER;
        if (riid == __uuidof(IUnknown) || riid == __uuidof(IMMNotificationClient)) {
            *ppv = static_cast<IMMNotificationClient*>(this);
            AddRef();
            return S_OK;
        }
        *ppv = nullptr;
        return E_NOINTERFACE;
    }

    HRESULT STDMETHODCALLTYPE OnDeviceStateChanged(LPCWSTR, DWORD) override {
        Notify();
        return S_OK;
    }
    HRESULT STDMETHODCALLTYPE OnDeviceAdded(LPCWSTR) override {
        Notify();
        return S_OK;
    }
    HRESULT STDMETHODCALLTYPE OnDeviceRemoved(LPCWSTR) override {
        Notify();
        return S_OK;
    }
    HRESULT STDMETHODCALLTYPE OnDefaultDeviceChanged(EDataFlow, ERole, LPCWSTR) override {
        return S_OK;
    }
    HRESULT STDMETHODCALLTYPE OnPropertyValueChanged(LPCWSTR, const PROPERTYKEY) override {
        return S_OK;
    }

private:
    void Notify() const {
        if (m_hwnd) PostMessageW(m_hwnd, m_msg, 0, 0);
    }
    std::atomic<long> m_ref{ 1 };
    HWND m_hwnd = nullptr;
    UINT m_msg = 0;
};

IMMDeviceEnumerator* g_watchEnum = nullptr;
EndpointNotifyClient* g_watchClient = nullptr;

}  // namespace

namespace mic_switch {

std::vector<CaptureDevice> ListCaptureDevices() {
    return ListEndpoints(eCapture);
}

std::vector<CaptureDevice> ListPlaybackDevices() {
    return ListEndpoints(eRender);
}

std::wstring DefaultCaptureDeviceId(int role) {
    std::wstring id;
    HRESULT init = CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
    IMMDeviceEnumerator* en = nullptr;
    if (SUCCEEDED(CoCreateInstance(__uuidof(MMDeviceEnumerator), nullptr, CLSCTX_INPROC_SERVER,
                                   __uuidof(IMMDeviceEnumerator), reinterpret_cast<void**>(&en))) && en) {
        ERole er = role == 2 ? eCommunications : role == 1 ? eMultimedia : eConsole;
        id = DefaultIdWithEnum(en, eCapture, er);
        en->Release();
    }
    if (SUCCEEDED(init)) CoUninitialize();
    return id;
}

std::wstring DefaultPlaybackDeviceId() {
    std::wstring id;
    HRESULT init = CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
    IMMDeviceEnumerator* en = nullptr;
    if (SUCCEEDED(CoCreateInstance(__uuidof(MMDeviceEnumerator), nullptr, CLSCTX_INPROC_SERVER,
                                   __uuidof(IMMDeviceEnumerator), reinterpret_cast<void**>(&en))) && en) {
        id = DefaultIdWithEnum(en, eRender, eConsole);
        en->Release();
    }
    if (SUCCEEDED(init)) CoUninitialize();
    return id;
}

bool SetDefaultCaptureDevice(const std::wstring& deviceId) {
    return SetDefaultEndpointForFlow(deviceId, eCapture);
}

bool SetDefaultPlaybackDevice(const std::wstring& deviceId) {
    return SetDefaultEndpointForFlow(deviceId, eRender);
}

bool IsCaptureDeviceActive(const std::wstring& deviceId) {
    if (deviceId.empty()) return false;
    bool active = false;
    HRESULT init = CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
    IMMDeviceEnumerator* en = nullptr;
    if (SUCCEEDED(CoCreateInstance(__uuidof(MMDeviceEnumerator), nullptr, CLSCTX_INPROC_SERVER,
                                   __uuidof(IMMDeviceEnumerator), reinterpret_cast<void**>(&en))) && en) {
        IMMDevice* dev = nullptr;
        if (SUCCEEDED(en->GetDevice(deviceId.c_str(), &dev)) && dev) {
            DWORD state = 0;
            active = SUCCEEDED(dev->GetState(&state)) && state == DEVICE_STATE_ACTIVE;
            dev->Release();
        }
        en->Release();
    }
    if (SUCCEEDED(init)) CoUninitialize();
    return active;
}

void StartEndpointWatcher(HWND hwnd, UINT msg) {
    StopEndpointWatcher();
    if (!hwnd) return;
    IMMDeviceEnumerator* en = nullptr;
    if (SUCCEEDED(CoCreateInstance(__uuidof(MMDeviceEnumerator), nullptr, CLSCTX_INPROC_SERVER,
                                   __uuidof(IMMDeviceEnumerator), reinterpret_cast<void**>(&en))) && en) {
        auto* client = new EndpointNotifyClient(hwnd, msg);
        if (SUCCEEDED(en->RegisterEndpointNotificationCallback(client))) {
            g_watchEnum = en;
            g_watchClient = client;
        } else {
            client->Release();
            en->Release();
        }
    }
}

void StopEndpointWatcher() {
    if (g_watchEnum && g_watchClient) {
        g_watchEnum->UnregisterEndpointNotificationCallback(g_watchClient);
    }
    if (g_watchClient) {
        g_watchClient->Release();
        g_watchClient = nullptr;
    }
    if (g_watchEnum) {
        g_watchEnum->Release();
        g_watchEnum = nullptr;
    }
}

std::wstring DisplayNameForId(const std::vector<CaptureDevice>& devices,
                              const std::wstring& deviceId,
                              const std::wstring& fallbackName) {
    if (deviceId.empty()) return L"";
    for (const auto& d : devices)
        if (d.id == deviceId) return d.name;
    if (!fallbackName.empty()) return fallbackName;
    return deviceId;
}

}  // namespace mic_switch
