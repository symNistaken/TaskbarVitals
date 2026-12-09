#pragma once
// Enumerates Windows audio endpoints (capture/playback) and switches the default device.
#include <windows.h>

#include <string>
#include <vector>

namespace mic_switch {

struct CaptureDevice {
    std::wstring id;       // IMMDevice endpoint ID
    std::wstring name;     // Friendly name
    bool active = false;   // DEVICE_STATE_ACTIVE (vs DEVICE_STATE_UNPLUGGED)
};

// Lists recording (capture) or playback (render) endpoints (active and unplugged, active first).
std::vector<CaptureDevice> ListCaptureDevices();
std::vector<CaptureDevice> ListPlaybackDevices();

// Returns the current default capture endpoint ID for the given role (0=Console, 2=Communications), or empty.
std::wstring DefaultCaptureDeviceId(int role = 0);
// Returns the current default playback endpoint ID (Console role), or empty.
std::wstring DefaultPlaybackDeviceId();

// Sets the default capture or playback endpoint for Console, Multimedia, and Communications roles.
// Returns true if the endpoint is active and setting the default succeeded (or was already active default).
bool SetDefaultCaptureDevice(const std::wstring& deviceId);
bool SetDefaultPlaybackDevice(const std::wstring& deviceId);

// Returns true if the given endpoint exists and is currently DEVICE_STATE_ACTIVE.
bool IsCaptureDeviceActive(const std::wstring& deviceId);

// Registers/unregisters a CoreAudio IMMNotificationClient that posts `msg` to `hwnd`
// whenever audio endpoint state/presence changes. Safe to call from the UI thread.
void StartEndpointWatcher(HWND hwnd, UINT msg);
void StopEndpointWatcher();

// Resolves a stored endpoint ID to a human-readable name.
std::wstring DisplayNameForId(const std::vector<CaptureDevice>& devices,
                              const std::wstring& deviceId,
                              const std::wstring& fallbackName = L"");

}  // namespace mic_switch
