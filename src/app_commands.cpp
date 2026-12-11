// Win32 context menu builders, settings panel host, setters, and command routing for Taskbar Vitals.
#include <windows.h>
#include <shellapi.h>
#include <dbt.h>
#include <initguid.h>
#include <hidclass.h>
#include <bthdef.h>
#include <bluetoothapis.h>

#include <algorithm>
#include <atomic>
#include <climits>
#include <cstddef>
#include <cstdio>
#include <cstring>
#include <ctime>
#include <cwchar>
#include <cwctype>
#include <deque>
#include <map>
#include <memory>
#include <set>
#include <string>
#include <utility>
#include <vector>

#include "device_aliases.h"
#include "drivers/hidpp_events.h"
#include "hid_listener.h"
#include "alert_rules.h"
#include "command_routing.h"
#include "devices.h"
#include "battery_history.h"
#include "battery_intelligence.h"
#include "charge_estimate.h"
#include "dashboard.h"
#include "evening_reminder.h"
#include "file_dialog.h"
#include "i18n.h"
#include "ignore_devices.h"
#include "json_output.h"
#include "labels.h"
#include "live_api_json.h"
#include "live_api_pipe.h"
#include "osd_overlay.h"
#include "osd_policy.h"
#include "quiet_hours.h"
#include "reading_freshness.h"
#include "status_json.h"
#include "refresh_policy.h"
#include "settings_port.h"
#include "memory_trim.h"
#include "panel.h"
#include "quick_menu.h"
#include "ram_purge.h"
#include "report.h"
#include "rename_dialog.h"
#include "audio_shortcuts.h"
#include "hotkey_dialog.h"
#include "speaker_keepalive.h"
#include "offset_dialog.h"
#include "cputemp_client.h"
#include "diskmon.h"
#include "gpumon.h"
#include "laptopbat.h"
#include "mic_switch.h"
#include "netmon.h"
#include "sysmon.h"
#include "system_order.h"
#include "vector_icons.h"
#include "vitals_strip.h"
#include "widget.h"
#include "update_win.h"
#include "update_apply.h"
#include "app_commands.h"
#include "app_settings.h"
#include "app_state.h"
#include "notifications.h"

namespace app {

namespace {
bool ParseOffsetText(const std::wstring& value, int& out) {
    const wchar_t* text = value.c_str();
    while (*text == L' ') ++text;
    if (!*text) return false;
    wchar_t* end = nullptr;
    const long v = wcstol(text, &end, 10);
    while (end && *end == L' ') ++end;
    if (!end || *end || v < kMinTaskbarOffset || v > kMaxTaskbarOffset) return false;
    out = static_cast<int>(v);
    return true;
}

void PushDashboardDevices() {
    std::vector<DeviceStatus> live;
    for (TrayEntry* e : OrderedEntries(false)) {
        DeviceStatus st = e->st;
        st.name = DisplayName(*e);
        live.push_back(std::move(st));
    }
    dashboard::UpdateDevices(live, battery_history::GetStore());
}
}  // namespace

void SetWidgetMonitor(const std::wstring& v) {
    g_widgetMonitor = v;
    SaveWidgetMonitor(v);
    widget::SetMonitorChoice(v);
    vitals_strip::SetMonitorChoice(v);
}

void SetMode(bool useWidget) {
    g_wantWidget = useWidget;
    SaveWidgetMode(useWidget);
    Reconcile();
}

void SetWidgetBackground(bool on) {
    g_widgetBackground = on;
    SaveWidgetBackground(on);
    widget::SetBackground(on);
    vitals_strip::SetBackground(on);
}

void SetKeepMouseLastKnown(bool on) {
    g_keepMouseLastKnown = on;
    SaveBoolSetting(L"KeepMouseLastKnown", on);
    for (auto& [k, e] : g_entries) ApplyEntry(e);
    UpdatePlaceholder();
    UpdateWidget();
}

void SetHideLastKnown(bool on) {
    g_hideLastKnown = on;
    SaveHideLastKnown(on);
    for (auto& [k, e] : g_entries) ApplyEntry(e);
    UpdatePlaceholder();
    UpdateWidget();
}

void SetTrayWhenEmpty(bool on) {
    g_trayWhenEmpty = on;
    SaveTrayWhenEmpty(on);
    Reconcile();
}

void SetShowDisconnectedDevices(bool on) {
    g_showDisconnectedDevices = on;
    SaveShowDisconnectedDevices(on);
    for (auto& [k, e] : g_entries) ApplyEntry(e);
    UpdatePlaceholder();
    UpdateWidget();
}

void SetDimSleeping(bool on) {
    g_dimSleeping = on;
    SaveDimSleeping(on);
    for (auto& [k, e] : g_entries) ApplyEntry(e);
    UpdateWidget();
}

void SetLanguage(const std::wstring& code) {
    i18n::SetChoice(code);
    RedrawAll();
    UpdateWidget();
}

void SetConnectionIcons(bool on) {
    g_connectionIcons = on;
    SaveConnectionIcons(on);
    widget::SetConnectionIcons(on);
}

void SetRingStyle(bool on) {
    g_ringStyle = on;
    SaveRingStyle(on);
    widget::SetRingStyle(on);
}

void SetShowPercentSign(bool on) {
    g_showPercentSign = on;
    SaveShowPercentSign(on);
    widget::SetShowPercentSign(on);
}

void SetTwoRows(bool on) {
    g_twoRows = on;
    SaveBoolSetting(L"TwoRowsLayout", on);
    widget::SetTwoRows(on);
    if (vitals_strip::Alive()) vitals_strip::SetTwoRows(on);
}

void SetCustomIcons(bool on) {
    g_customIcons = on;
    SaveBoolSetting(L"CustomVectorIcons", on);
    widget::SetCustomIcons(on);
    if (vitals_strip::Alive()) vitals_strip::SetCustomIcons(on);
}

void SetTrackSince(bool on) {
    g_trackSince = on;
    SaveTrackSince(on);
    RedrawAll();
    UpdateWidget();
}

void SetTrackAwake(bool on) {
    g_trackAwake = on;
    SaveTrackAwake(on);
    RedrawAll();
    UpdateWidget();
}

void SetTrackEmpty(bool on) {
    g_trackEmpty = on;
    SaveTrackEmpty(on);
    RedrawAll();
    UpdateWidget();
}

void SetStacked(bool on) {
    g_stacked = on;
    SaveStacked(on);
    widget::SetStacked(on);
    vitals_strip::SetStacked(on);
}

void SetMakeRoom(bool on) {
    g_makeRoom = on;
    SaveMakeRoom(on);
    widget::SetMakeRoom(on);
    vitals_strip::SetMakeRoom(on);
}

void SetTaskbarOffset(int px) {
    SaveTaskbarOffset(px);
    if (g_useWidget) widget::Reposition();
    if (vitals_strip::Alive()) vitals_strip::Reposition();
}

void SetWidgetPlace(widget::VerticalPlace p) {
    g_verticalPlace = p;
    SaveVerticalPlace(p);
    widget::SetVerticalPlace(p);
}

void SetShowCpuTemp(bool on) {
    if (on) {
        if (!cputemp::PawnIoInstalled()) {
            if (MessageBoxW(g_hwnd, T(L"The CPU temperature needs the free PawnIO driver, which is not installed. Open pawnio.eu to get it?"),
                            kAppName, MB_YESNO | MB_ICONINFORMATION | MB_SETFOREGROUND) == IDYES)
                ShellExecuteW(nullptr, L"open", L"https://pawnio.eu", nullptr, nullptr, SW_SHOWNORMAL);
            return;
        }
        if (!cputemp::HelperInstalled()) {
            if (MessageBoxW(g_hwnd,
                            T(L"The CPU temperature is read by a small helper that needs administrator rights. Setup copies it to "
                              L"Program Files and adds a task that starts it when you sign in, so you will not be asked again. "
                              L"Windows asks for your permission once, now. Continue?"),
                            kAppName, MB_YESNO | MB_ICONQUESTION | MB_SETFOREGROUND) != IDYES)
                return;
            cputemp::InstallResult r = cputemp::InstallHelper(g_hwnd);
            if (r == cputemp::InstallResult::Failed)
                MessageBoxW(g_hwnd, T(L"The helper could not be set up."), kAppName, MB_OK | MB_ICONWARNING | MB_SETFOREGROUND);
            if (r != cputemp::InstallResult::Ok) return;
        }
        g_showCpuTemp = true;
        SaveBoolSetting(L"ShowCpuTemp", true);
        cputemp::StartHelper();
    } else {
        g_showCpuTemp = false;
        SaveBoolSetting(L"ShowCpuTemp", false);
        cputemp::StopHelper();
        g_cpuTemp = cputemp::Reading();
        g_cpuTempWarned = false;
    }
    TickSystemReadings(true);
    SyncVitalsStrip();
    UpdateWidget();
    UpdateSystemTrayIcons();
    UpdatePlaceholder();
}

void RemoveCpuTempHelper() {
    if (MessageBoxW(g_hwnd, T(L"Remove the CPU temperature helper? Windows asks for your permission. The CPU temperature turns off."),
                    kAppName, MB_YESNO | MB_ICONQUESTION | MB_SETFOREGROUND) != IDYES)
        return;
    g_showCpuTemp = false;
    SaveBoolSetting(L"ShowCpuTemp", false);
    cputemp::StopHelper();
    g_cpuTemp = cputemp::Reading();
    g_cpuTempWarned = false;
    cputemp::RemoveHelper(g_hwnd);
    TickSystemReadings(true);
    SyncVitalsStrip();
    UpdateWidget();
    UpdateSystemTrayIcons();
    UpdatePlaceholder();
}

void SetShowReading(bool& flag, const wchar_t* name, bool on) {
    flag = on;
    SaveBoolSetting(name, on);
    if (!g_showCpuW) sysmon::StopPower();
    if (!AnyCpuReading() && !dashboard::IsOpen()) g_cpuHist.clear();
    if (!g_showRam && !dashboard::IsOpen()) g_ramHist.clear();
    if (!AnyGpuReading() && !dashboard::IsOpen()) {
        gpumon::Stop();
        g_gpu = gpumon::Reading();
        g_gpuTempWarned = false;
        g_gpuHist.clear();
        g_vramHist.clear();
    }
    if (!AnyDiskReading() && !dashboard::IsOpen()) {
        diskmon::Stop();
        g_disk = diskmon::Reading();
        g_diskTempWarned = false;
        g_diskHist.clear();
    }
    if (!g_showNetSpeed && !dashboard::IsOpen()) {
        netmon::Stop();
        g_net = netmon::Reading();
        g_netHist.clear();
    }
    if (!AnyLaptopBatReading() && !dashboard::IsOpen()) {
        laptopbat::Stop();
        g_laptopBat = laptopbat::Reading();
        g_batHist.clear();
    }
    TickSystemReadings(true);
    SyncVitalsStrip();
    UpdateWidget();
    UpdateSystemTrayIcons();
    UpdatePlaceholder();
    UpdateStatusSnapshot();
}

// Battery strip place: 0 = next to clock, 1 = left end, 2 = before apps.
void SetBatPlace(bool farLeft, bool beforeApps) {
    g_farLeft = farLeft;
    g_beforeApps = beforeApps && !farLeft;
    SaveFarLeft(g_farLeft);
    SaveBeforeApps(g_beforeApps);
    ApplyStripOptions();
    SyncVitalsStrip();
    UpdateWidget();
}

// System readings strip place: 0 = next to clock, 1 = left end, 2 = before apps.
void SetVitPlace(bool farLeft, bool beforeApps) {
    g_vitalsFarLeft = farLeft;
    g_vitalsBeforeApps = beforeApps && !farLeft;
    SaveBoolSetting(L"VitalsFarLeft", g_vitalsFarLeft);
    SaveBoolSetting(L"VitalsBeforeApps", g_vitalsBeforeApps);
    ApplyStripOptions();
    SyncVitalsStrip();
    UpdateWidget();
}

void SetVitalsFirst(bool on) {
    g_vitalsFirst = on;
    SaveBoolSetting(L"VitalsFirst", on);
    UpdateWidget();
}

void SetBrandColors(bool on) {
    g_brandColors = on;
    SaveBrandColors(on);
    RedrawAll();
    UpdateWidget();
}

void SetSystemColors(bool on) {
    g_systemColors = on;
    SaveBoolSetting(L"SystemColors", on);
    UpdateSystemTrayIcons();
    UpdateWidget();
}

void SetSystemPollSeconds(DWORD seconds) {
    g_sysPollSeconds = seconds;
    SaveSystemPollSeconds(seconds);
    g_sysTicks = 0;
    TickSystemReadings(true);
}

void SetTempAlert(int celsius) {
    g_tempAlertC = celsius;
    SaveTempAlertCelsius(celsius);
    g_cpuTempWarned = false;
    g_gpuTempWarned = false;
    g_diskTempWarned = false;
    TickSystemReadings(true);
}

void SetTempPreset(sysmon::TempPreset preset) {
    g_tempPreset = preset;
    SaveTempPreset(preset);
    g_cpuTempWarned = false;
    g_gpuTempWarned = false;
    g_diskTempWarned = false;
    UpdateWidget();
    UpdateSystemTrayIcons();
    TickSystemReadings(true);
}

void SetChargeLimit(int limit) {
    g_chargeLimit = limit;
    DWORD v = (DWORD)limit;
    RegSetKeyValueW(HKEY_CURRENT_USER, kSettingsKey, L"ChargeLimitAlert", REG_DWORD, &v, sizeof(v));
    for (auto& [k, e] : g_entries) e.limitWarned = false;
}

void SetEveningReminderHour(int hour) {
    g_eveningReminderHour = evening_reminder::ClampReminderHour(hour);
    SaveEveningReminderHour(g_eveningReminderHour);
    if (g_eveningReminderHour != 0) CheckEveningReminder(true);
}

void SetPollSeconds(DWORD seconds) {
    g_pollIntervalMs = seconds * 1000;
    SavePollSeconds(seconds);
    SetEvent(g_refreshEvt);  // poll now, so the new interval starts right away
}

void SetPollLessFullscreen(bool on) {
    g_pollLessFullscreen = on;
    SavePollLessFullscreen(on);
    SetEvent(g_refreshEvt);
}

void SetOsdMode(osd_policy::OsdMode mode) {
    g_osdMode = mode;
    SaveOsdMode(mode);
    if (mode == osd_policy::OsdMode::Off) osd_overlay::Shutdown();
}

void SetOsdCorner(osd_policy::OsdCorner corner) {
    g_osdCorner = corner;
    SaveOsdCorner(corner);
}

void SetAlertSound(alerts::AlertSound mode) {
    g_alertSound = mode;
    SaveAlertSound(mode);
    if (mode == alerts::AlertSound::Off) FreeAlertSoundLib();
}

void SetQuietHours(quiet_hours::Mode mode) {
    g_quietHours = mode;
    SaveQuietHours(mode);
}

void SetAutoMicSwitch(bool on) {
    g_autoMicSwitch.store(on);
    SaveBoolSetting(L"AutoMicSwitch", on);
    SyncAutoMicSwitch(true);
}

void SetHeadsetMic(const std::wstring& id, const std::wstring& name) {
    g_headsetMicId = id;
    g_headsetMicName = name;
    SaveStringSetting(L"HeadsetMicId", id);
    SaveStringSetting(L"HeadsetMicName", name);
    SyncAutoMicSwitch(true);
}

void SetSecondaryMic(const std::wstring& id, const std::wstring& name) {
    g_secondaryMicId = id;
    g_secondaryMicName = name;
    SaveStringSetting(L"SecondaryMicId", id);
    SaveStringSetting(L"SecondaryMicName", name);
    SyncAutoMicSwitch(true);
}

void SetDefaultPlayback(const std::wstring& id, const std::wstring& name) {
    g_defaultPlaybackId = id;
    g_defaultPlaybackName = name;
    SaveStringSetting(L"DefaultPlaybackId", id);
    SaveStringSetting(L"DefaultPlaybackName", name);
    SyncPlaybackHotkey();
}

// Adds a device to the end of a switch list, or takes it out.
void ToggleCycleDevice(bool playback, const std::wstring& id) {
    auto& cycle = playback ? g_playbackCycle : g_micCycle;
    const auto it = std::find(cycle.begin(), cycle.end(), id);
    if (it != cycle.end()) cycle.erase(it);
    else if (cycle.size() < settings_port::kMaxAudioCycle) cycle.push_back(id);
    SaveStringList(playback ? L"PlaybackCycleDevices" : L"MicCycleDevices", cycle);
    if (!playback) SyncMicHotkey();
}

void SetSwitchHotkey(bool playback, int code) {
    (playback ? g_playbackHotkey : g_micHotkey) = audio_shortcuts::Normalize(code);
    SaveIntSetting(playback ? L"PlaybackHotkey" : L"MicHotkey", playback ? g_playbackHotkey : g_micHotkey);
    if (playback) SyncPlaybackHotkey();
    else SyncMicHotkey();
}

// Records a new shortcut. Both shortcuts are released meanwhile, so pressing one in the dialog only records it.
void PromptSwitchHotkey(bool playback) {
    if (g_settingsDialogOpen) return;
    g_settingsDialogOpen = true;
    const wchar_t* title = playback ? T(L"Playback shortcut") : T(L"Microphone shortcut");
    const int current = playback ? g_playbackHotkey : g_micHotkey;
    const int other = playback ? g_micHotkey : g_playbackHotkey;
    SuspendSwitchHotkeys();
    int code = 0;
    const bool picked = PromptHotkey(DialogOwner(), title, current, code);
    const bool clash = picked && code == other;
    if (picked && !clash) {
        (playback ? g_playbackHotkey : g_micHotkey) = code;
        SaveIntSetting(playback ? L"PlaybackHotkey" : L"MicHotkey", code);
    }
    const bool playbackOk = SyncPlaybackHotkey();
    const bool micOk = SyncMicHotkey();
    if (clash) {
        MessageBoxW(DialogOwner(), T(L"You already use this shortcut for the other switch. Choose another one."), title,
                    MB_OK | MB_ICONWARNING | MB_SETFOREGROUND);
    } else if (picked && !(playback ? playbackOk : micOk)) {
        MessageBoxW(DialogOwner(), T(L"This shortcut is already used by another program. Choose another one."), title,
                    MB_OK | MB_ICONWARNING | MB_SETFOREGROUND);
    }
    g_settingsDialogOpen = false;
}

// "Not set", or how many devices a switch list holds.
std::wstring CycleLabel(const std::vector<std::wstring>& cycle) {
    if (cycle.empty()) return T(L"Not set");
    return TF(L"{count} selected", { { L"count", std::to_wstring(cycle.size()) } });
}

// "Ctrl + Alt + H", with key names in the keyboard layout's language.
std::wstring PlaybackHotkeyLabel(int code) {
    if (!code) return T(L"Off");
    const unsigned mods = audio_shortcuts::Mods(code);
    const unsigned vk = audio_shortcuts::Vk(code);
    std::wstring label;
    if (mods & audio_shortcuts::kModCtrl) label += L"Ctrl + ";
    if (mods & audio_shortcuts::kModAlt) label += L"Alt + ";
    if (mods & audio_shortcuts::kModShift) label += L"Shift + ";
    if (mods & audio_shortcuts::kModWin) label += L"Win + ";
    UINT scan = MapVirtualKeyW(vk, MAPVK_VK_TO_VSC);
    switch (vk) {  // keys on the extended part of the keyboard, named wrongly without the extended bit
        case VK_INSERT: case VK_DELETE: case VK_HOME: case VK_END: case VK_PRIOR: case VK_NEXT:
        case VK_LEFT: case VK_RIGHT: case VK_UP: case VK_DOWN: case VK_DIVIDE: case VK_NUMLOCK:
            scan |= 0x100;
            break;
    }
    wchar_t name[64] = {};
    if (scan && GetKeyNameTextW(static_cast<LONG>(scan << 16), name, ARRAYSIZE(name)) > 0) label += name;
    else label += L"0x" + std::to_wstring(vk);
    return label;
}

int ActiveTaskbarPreset() {
    if (g_wantWidget && !g_twoRows && !g_stacked && !g_ringStyle && !g_showPercentSign &&
        !g_brandColors && !g_systemColors && !AnyReading()) {
        return 0;
    }
    if (g_wantWidget && g_twoRows && g_showPercentSign && g_brandColors && g_systemColors &&
        g_showCpu && g_showRam && g_showGpu && g_showGpuTemp && g_showVram &&
        g_osdMode != osd_policy::OsdMode::Off && g_pollLessFullscreen.load()) {
        return 2;
    }
    if (g_wantWidget && g_twoRows && g_showPercentSign && g_brandColors && g_systemColors &&
        g_showCpu && g_showRam && !g_showGpu && !g_showGpuTemp && !g_showVram) {
        return 1;
    }
    return -1;
}

void ApplyTaskbarPreset(int preset) {
    if (preset < 0 || preset > 2) return;
    settings_port::ParsedSettings parsed;
    auto& v = parsed.values;
    auto& has = parsed.has;

    has.taskbarWidget = true;        v.taskbarWidget = true;
    has.customVectorIcons = true;    v.customVectorIcons = true;
    has.stackedLayout = true;        v.stackedLayout = false;
    has.ringStyle = true;            v.ringStyle = false;
    has.hoverCard = true;            v.hoverCard = true;
    has.hoverCardChart = true;       v.hoverCardChart = true;
    has.widgetBackground = true;     v.widgetBackground = false;
    has.connectionIcons = true;      v.connectionIcons = false;
    has.twoRowsLayout = true;
    has.showPercentSign = true;
    has.brandColors = true;
    has.systemColors = true;
    has.animateCharging = true;
    has.showCpu = true;
    has.showRam = true;
    has.showGpu = true;
    has.showGpuTemp = true;
    has.showGpuClocks = true;
    has.showCpuWatts = true;
    has.showGpuWatts = true;
    has.showVram = true;
    has.showDiskTemp = true;
    has.showDiskUse = true;
    has.showNetwork = true;
    has.showLaptopBattery = true;
    has.showLaptopBatWatts = true;

    if (preset == 0) {  // Minimal
        v.twoRowsLayout = false;
        v.showPercentSign = false;
        v.brandColors = false;
        v.systemColors = false;
        v.animateCharging = false;
        has.showCpuTemp = true;
        v.showCpuTemp = false;
    } else if (preset == 1) {  // Compact
        v.twoRowsLayout = true;
        v.showPercentSign = true;
        v.brandColors = true;
        v.systemColors = true;
        v.animateCharging = false;
        v.showCpu = true;
        v.showRam = true;
        has.showCpuTemp = true;
        v.showCpuTemp = false;
    } else {  // Gamer (leaves showCpuTemp alone so applying never prompts for elevation)
        v.twoRowsLayout = true;
        v.showPercentSign = true;
        v.brandColors = true;
        v.systemColors = true;
        v.animateCharging = true;
        v.showCpu = true;
        v.showRam = true;
        v.showGpu = true;
        v.showGpuTemp = true;
        v.showVram = true;
        has.inGameAlerts = true;
        v.inGameAlerts = static_cast<int>(osd_policy::OsdMode::FullscreenOnly);
        has.pollLessFullscreen = true;
        v.pollLessFullscreen = true;
    }

    ApplyImportedSettings(parsed);
}

void SetTaskbarText(int mode) {
    g_taskbarText = settings_port::detail::ValidTaskbarText(mode) ? mode : 0;
    SaveIntSetting(L"TaskbarTextColor", g_taskbarText);
    RedrawAll();
    widget::SetLightTheme(TaskbarTextDark());
    vitals_strip::SetLightTheme(TaskbarTextDark());
    dashboard::RefreshSettings();
}

void SetUiTheme(fluent::ThemePreset preset) {
    g_uiTheme = preset;
    SaveUiTheme(preset);
    widget::SetCardTheme(static_cast<int>(preset));
    vitals_strip::SetCardTheme(static_cast<int>(preset));
    dashboard::RefreshTheme();
}

void SetLocalApiPipe(bool on) {
    g_localApiPipe = on;
    SaveLocalApiPipe(on);
    if (on) {
        RefreshLiveApiSnapshot();
        live_api_pipe::StartServer();
    } else {
        live_api_pipe::Stop();
    }
}

void ToggleHidden(const std::wstring& key) {
    if (!g_hidden.erase(key)) g_hidden.insert(key);
    SaveHidden();
    auto it = g_entries.find(key);
    if (it != g_entries.end()) ApplyEntry(it->second);
    UpdatePlaceholder();
    UpdateWidget();
}

void SyncKeepAwake() {
    std::set<std::wstring> containers;
    if (!g_demo)
        for (const auto& key : g_keepAwake) {
            std::wstring container = speaker_keepalive::ContainerFromKey(key);
            if (!container.empty()) containers.insert(std::move(container));
        }
    speaker_keepalive::SetTargets(containers);
}

void ToggleKeepAwake(const std::wstring& key) {
    if (!speaker_keepalive::Eligible(key)) return;
    if (!g_keepAwake.erase(key)) g_keepAwake.insert(key);
    SaveKeepAwake();
    SyncKeepAwake();
}

void RenameDevice(const std::wstring& key) {
    auto it = g_entries.find(key);
    if (it == g_entries.end()) return;
    const std::wstring originalName = it->second.st.name;
    std::wstring chosen;
    if (!PromptDeviceName(g_hwnd, DisplayName(it->second), chosen)) return;
    if (chosen == originalName) g_aliases.erase(key);
    else if (g_aliases.count(key) || g_aliases.size() < aliases::kMaxAliases) g_aliases[key] = chosen;
    else return;  // bounded registry value; don't silently drop other users' names
    SaveAliases();
    // The modal editor pumps the message queue, so polling may remove the entry.
    // Resolve the iterator again rather than dereferencing a potentially stale one.
    it = g_entries.find(key);
    if (it != g_entries.end()) ApplyEntry(it->second);
    UpdateWidget();
    if (dashboard::IsOpen()) PushDashboardDevices();
}

void ResetDeviceName(const std::wstring& key) {
    if (!g_aliases.erase(key)) return;
    SaveAliases();
    auto it = g_entries.find(key);
    if (it != g_entries.end()) ApplyEntry(it->second);
    UpdateWidget();
    if (dashboard::IsOpen()) PushDashboardDevices();
}

void SetAlertOverride(const std::wstring& key, int threshold) {
    if (threshold == alerts::kUseDefault) g_alertOverrides.erase(key);
    else if (alerts::ValidOverride(threshold)) g_alertOverrides[key] = threshold;
    else return;
    SaveAlertThresholds();
    g_alertLatches.erase(key);
    auto it = g_entries.find(key);
    if (it != g_entries.end()) it->second.lowWarned = false;
    SetEvent(g_refreshEvt);  // reconsider with a fresh reading; never alert from stale data
}

void IgnoreDevice(const std::wstring& key) {
    auto it = g_entries.find(key);
    if (it == g_entries.end()) return;
    const std::uint16_t vid = it->second.st.vid;
    const std::uint16_t pid = it->second.st.pid;
    if (!vid || !pid) return;
    const std::wstring name = DisplayName(it->second);
    const std::wstring vidPid = ignore_devices::FormatPair(vid, pid);
    const std::wstring prompt = TF(
        L"Ignore {name} ({id})?\n\n"
        L"The device will be hidden from Taskbar Vitals until you unignore it in Devices & History -> Manage & Order -> Ignored devices.",
        { { L"name", name }, { L"id", vidPid } });
    if (MessageBoxW(DialogOwner(), prompt.c_str(), kAppName, MB_YESNO | MB_ICONQUESTION | MB_SETFOREGROUND) != IDYES)
        return;
    SaveIgnoreDevicesRaw(ignore_devices::Add(LoadIgnoreDevicesRaw(), vid, pid));
    for (auto ei = g_entries.begin(); ei != g_entries.end();) {
        if (ei->second.st.vid == vid && ei->second.st.pid == pid) {
            if (ei->second.added) TrayDelete(ei->second.uid);
            if (ei->second.icon) DestroyIcon(ei->second.icon);
            ei = g_entries.erase(ei);
        } else {
            ++ei;
        }
    }
    Reconcile();
    UpdatePlaceholder();
    UpdateWidget();
    RefreshLiveApiSnapshot();
    if (dashboard::IsOpen()) PushDashboardDevices();
    dashboard::RefreshSettings();
    SetEvent(g_refreshEvt);
}

void UnignoreDevice(std::uint16_t vid, std::uint16_t pid) {
    SaveIgnoreDevicesRaw(ignore_devices::Remove(LoadIgnoreDevicesRaw(), vid, pid));
    dashboard::RefreshSettings();
    SetEvent(g_refreshEvt);
}

// Swaps a shown device with its neighbour (dir -1 = left, +1 = right) and remembers the new order.
void MoveEntry(const std::wstring& key, int dir) {
    std::vector<TrayEntry*> list = OrderedEntries(true);
    auto pos = std::find_if(list.begin(), list.end(), [&](const TrayEntry* e) { return e->st.key == key; });
    if (pos == list.end()) return;
    ptrdiff_t i = pos - list.begin(), j = i + dir;
    if (j < 0 || j >= (ptrdiff_t)list.size()) return;
    std::swap(list[i], list[j]);
    std::vector<std::wstring> order;
    for (auto* e : list) order.push_back(e->st.key);
    for (auto& k : g_order)  // keep the places of devices that are not shown right now
        if (std::find(order.begin(), order.end(), k) == order.end()) order.push_back(k);
    g_order = order;
    SaveOrder();
    UpdateWidget();
}

void MoveSystemItem(int item, int dir) {
    if (dir == 0) return;
    auto visible = [](int id) { return id != 6 || g_hasLaptopBat; };
    auto pos = std::find(g_systemOrder.begin(), g_systemOrder.end(), item);
    if (pos == g_systemOrder.end() || !visible(item)) return;
    ptrdiff_t i = pos - g_systemOrder.begin(), j = i + dir;
    while (j >= 0 && j < (ptrdiff_t)g_systemOrder.size() && !visible(g_systemOrder[j])) j += dir;
    if (j < 0 || j >= (ptrdiff_t)g_systemOrder.size()) return;
    std::swap(g_systemOrder[i], g_systemOrder[j]);
    SaveSystemOrder();
    UpdateWidget();
}

// Shared indexed command lookup lists backing both Quick Flyout and Control Center Settings subpages.
struct MenuModel {
    std::vector<std::wstring> keys;  // device index -> device key; command id ID_DEVICE_FIRST + index * DEV_STRIDE + command
    std::vector<i18n::Language> languages;
    std::vector<widget::MonitorOption> monitors;
    std::vector<ignore_devices::VidPid> ignored;
    std::vector<mic_switch::CaptureDevice> mics;
    std::vector<mic_switch::CaptureDevice> playbacks;
};

std::wstring FormatDurationLabel(DWORD seconds) {
    return seconds < 60 ? TF(L"{seconds} s", { { L"seconds", std::to_wstring(seconds) } })
                        : TF(L"{minutes} min", { { L"minutes", std::to_wstring(seconds / 60) } });
}

std::wstring EveningReminderLabel(int hour) {
    const int clamped = evening_reminder::ClampReminderHour(hour);
    return clamped == 0 ? std::wstring(T(L"Off")) : (std::to_wstring(clamped) + L":00");
}

const wchar_t* AlertSoundLabelKey(alerts::AlertSound mode) {
    return mode == alerts::AlertSound::SystemDefault ? L"Windows default" : L"Off";
}

const osd_policy::OsdMode kOsdMenuModes[] = {
    osd_policy::OsdMode::Off,
    osd_policy::OsdMode::FullscreenOnly,
    osd_policy::OsdMode::FullscreenGame,
    osd_policy::OsdMode::Always,
};

const wchar_t* OsdModeLabelKey(osd_policy::OsdMode mode) {
    switch (mode) {
        case osd_policy::OsdMode::FullscreenOnly: return L"Only in full screen";
        case osd_policy::OsdMode::FullscreenGame: return L"Full screen (game monitor)";
        case osd_policy::OsdMode::Always:         return L"Always";
        case osd_policy::OsdMode::Off:
        default:                                  return L"Off";
    }
}

const wchar_t* OsdCornerLabelKey(osd_policy::OsdCorner corner) {
    switch (corner) {
        case osd_policy::OsdCorner::TopLeft:     return L"Top left";
        case osd_policy::OsdCorner::BottomRight: return L"Bottom right";
        case osd_policy::OsdCorner::BottomLeft:  return L"Bottom left";
        case osd_policy::OsdCorner::TopRight:
        default:                                 return L"Top right";
    }
}

std::wstring TempPresetLabel(sysmon::TempPreset preset) {
    const sysmon::TempThresholds t = sysmon::ThresholdsFor(preset);
    const wchar_t* key = L"Standard ({elevated} / {high} °C)";
    switch (preset) {
        case sysmon::TempPreset::Laptop: key = L"Laptop ({elevated} / {high} °C)"; break;
        case sysmon::TempPreset::Strict: key = L"Strict ({elevated} / {high} °C)"; break;
        case sysmon::TempPreset::Standard:
        default: break;
    }
    return TF(key, { { L"elevated", std::to_wstring(t.elevated) }, { L"high", std::to_wstring(t.high) } });
}

std::wstring TempAlertMatchLabel() {
    return TF(L"Match colour preset ({temp} °C)",
              { { L"temp", std::to_wstring(sysmon::ThresholdsFor(g_tempPreset).high) } });
}

std::wstring TempAlertLabel() {
    if (g_tempAlertC == sysmon::kTempAlertMatchPreset) return TempAlertMatchLabel();
    if (g_tempAlertC > 0) return std::to_wstring(g_tempAlertC) + L" °C";
    return T(L"Off");
}

std::wstring StripPlaceLabel(bool farLeft, bool beforeApps) {
    if (farLeft) return T(L"Left end of the taskbar");
    if (beforeApps) return T(L"Just before the taskbar apps");
    return T(L"Next to the clock");
}

// Runs a command chosen from a menu or the settings panel (list-position ids are resolved against `model`).
void RunCommand(UINT cmd, const MenuModel& model) {
    const auto& keys = model.keys;
    const auto& languages = model.languages;
    const auto& monitors = model.monitors;
    switch (cmd) {
        case ID_REFRESH: SetEvent(g_refreshEvt); TickSystemReadings(true); break;
        case ID_AUTOSTART: SetAutostart(!AutostartEnabled()); break;
        case ID_HIDE_LAST_KNOWN: SetHideLastKnown(!g_hideLastKnown); break;
        case ID_KEEP_MOUSE_LAST_KNOWN: SetKeepMouseLastKnown(!g_keepMouseLastKnown); break;
        case ID_TRAY_WHEN_EMPTY: SetTrayWhenEmpty(!g_trayWhenEmpty); break;
        case ID_SHOW_DISCONNECTED: SetShowDisconnectedDevices(!g_showDisconnectedDevices); break;
        case ID_DIM_SLEEPING: SetDimSleeping(!g_dimSleeping); break;
        case ID_RECORD_HISTORY: g_recordHistory = !g_recordHistory; SaveRecordHistory(g_recordHistory); UpdateWidget(); break;
        case ID_LIMIT_OFF: SetChargeLimit(0); break;
        case ID_EVENING_REMINDER_OFF: SetEveningReminderHour(0); break;
        case ID_DASHBOARD: OpenControlCenter(-1); break;
        case ID_SYSTEM_DASHBOARD: OpenControlCenter(dashboard::kTabVitals); break;
        case ID_OPEN_FLYOUT: OpenControlCenter(dashboard::kTabSettings); break;
        case ID_CHARGED_ALERT: g_chargedAlert = !g_chargedAlert; SaveBoolSetting(L"ChargedAlert", g_chargedAlert); break;
        case ID_TIERED_ALERTS: g_tieredAlerts = !g_tieredAlerts; SaveBoolSetting(L"TieredAlerts", g_tieredAlerts); break;
        case ID_SHORT_RUNTIME_ALERT: g_shortRuntimeAlert = !g_shortRuntimeAlert; SaveBoolSetting(L"ShortRuntimeAlert", g_shortRuntimeAlert); break;
        case ID_TRACK_SINCE: SetTrackSince(!g_trackSince); break;
        case ID_TRACK_AWAKE: SetTrackAwake(!g_trackAwake); break;
        case ID_TRACK_EMPTY: SetTrackEmpty(!g_trackEmpty); break;
        case ID_HOVER_CARD:
        case ID_HOVER_CHART:
            if (cmd == ID_HOVER_CARD) { g_hoverCard = !g_hoverCard; SaveBoolSetting(L"HoverCard", g_hoverCard); }
            else { g_hoverChart = !g_hoverChart; SaveBoolSetting(L"HoverCardChart", g_hoverChart); }
            ApplyStripOptions();
            UpdateWidget();
            break;
        case ID_ANIMATE_CHARGING:
            g_animateCharging = !g_animateCharging;
            SaveBoolSetting(L"AnimateCharging", g_animateCharging);
            widget::SetAnimateCharging(g_animateCharging);
            break;
        case ID_TRAY_DEVICE_ICONS:
            g_trayDeviceIcons = !g_trayDeviceIcons;
            SaveBoolSetting(L"TrayDeviceIcons", g_trayDeviceIcons);
            for (auto& [k, e] : g_entries) ApplyEntry(e);
            break;
        case ID_RUNTIME_WIDGET: g_runtimeWidget = !g_runtimeWidget; SaveRuntimeWidget(g_runtimeWidget); UpdateWidget(); break;
        case ID_TEMP_ALERT_OFF: SetTempAlert(0); break;
        case ID_TEMP_ALERT_MATCH: SetTempAlert(sysmon::kTempAlertMatchPreset); break;
        case ID_WIDGET_BACKGROUND: SetWidgetBackground(!g_widgetBackground); break;
        case ID_MONITOR_ALL: SetWidgetMonitor(L"all"); break;
        case ID_LANG_AUTO: SetLanguage(L""); break;
        case ID_LANG_ADD: i18n::OpenUserFolder(); break;
        case ID_MONITOR_MAIN: SetWidgetMonitor(L"main"); break;
        case ID_BRAND_COLORS: SetBrandColors(!g_brandColors); break;
        case ID_SYSTEM_COLORS: SetSystemColors(!g_systemColors); break;
        case ID_STACKED: SetStacked(!g_stacked); break;
        case ID_TWO_ROWS: SetTwoRows(!g_twoRows); break;
        case ID_CUSTOM_ICONS: SetCustomIcons(!g_customIcons); break;
        case ID_PERCENT_SIGN: SetShowPercentSign(!g_showPercentSign); break;
        case ID_RING_STYLE: SetRingStyle(!g_ringStyle); break;
        case ID_CONNECTION_ICONS: SetConnectionIcons(!g_connectionIcons); break;
        case ID_MAKE_ROOM: SetMakeRoom(!g_makeRoom); break;
        case ID_PLACE_AUTO: SetWidgetPlace(widget::VerticalPlace::Auto); break;
        case ID_PLACE_TOP: SetWidgetPlace(widget::VerticalPlace::Top); break;
        case ID_PLACE_TRAY: SetWidgetPlace(widget::VerticalPlace::AboveTray); break;
        case ID_PLACE_BOTTOM: SetWidgetPlace(widget::VerticalPlace::Bottom); break;
        case ID_BAT_LEFT:   SetBatPlace(true, false); break;
        case ID_BAT_BEFORE: SetBatPlace(false, true); break;
        case ID_BAT_CLOCK:  SetBatPlace(false, false); break;
        case ID_VIT_LEFT:   SetVitPlace(true, false); break;
        case ID_VIT_BEFORE: SetVitPlace(false, true); break;
        case ID_VIT_CLOCK:  SetVitPlace(false, false); break;
        case ID_BATTERIES_FIRST: SetVitalsFirst(false); break;
        case ID_VITALS_FIRST: SetVitalsFirst(true); break;
        case ID_SHOW_CPU: SetShowReading(g_showCpu, L"ShowCpu", !g_showCpu); break;
        case ID_SHOW_RAM: SetShowReading(g_showRam, L"ShowRam", !g_showRam); break;
        case ID_SHOW_GPU: SetShowReading(g_showGpu, L"ShowGpu", !g_showGpu); break;
        case ID_SHOW_GPU_TEMP: SetShowReading(g_showGpuTemp, L"ShowGpuTemp", !g_showGpuTemp); break;
        case ID_SHOW_GPU_CLOCKS: SetShowReading(g_showGpuClocks, L"ShowGpuClocks", !g_showGpuClocks); break;
        case ID_SHOW_CPU_W: SetShowReading(g_showCpuW, L"ShowCpuWatts", !g_showCpuW); break;
        case ID_SHOW_CPU_TEMP: SetShowCpuTemp(!g_showCpuTemp); break;
        case ID_REMOVE_TEMP: RemoveCpuTempHelper(); break;
        case ID_SHOW_GPU_W: SetShowReading(g_showGpuW, L"ShowGpuWatts", !g_showGpuW); break;
        case ID_SHOW_VRAM: SetShowReading(g_showVram, L"ShowVram", !g_showVram); break;
        case ID_SHOW_DISK_TEMP: SetShowReading(g_showDiskTemp, L"ShowDiskTemp", !g_showDiskTemp); break;
        case ID_SHOW_DISK_USE: SetShowReading(g_showDiskUse, L"ShowDiskUse", !g_showDiskUse); break;
        case ID_SHOW_NET_SPEED: SetShowReading(g_showNetSpeed, L"ShowNetSpeed", !g_showNetSpeed); break;
        case ID_SHOW_LAPTOP_BAT: SetShowReading(g_showLaptopBat, L"ShowLaptopBat", !g_showLaptopBat); break;
        case ID_SHOW_LAPTOP_BAT_W: SetShowReading(g_showLaptopBatW, L"ShowLaptopBatWatts", !g_showLaptopBatW); break;
        case ID_RUN_SPEED_TEST: StartNetSpeedTest(); break;
        case ID_CLEAN_RAM: StartRamClean(); break;
        case ID_CLEAN_RAM_HEAVY:
            g_cleanRamHeavy = !g_cleanRamHeavy;
            SaveBoolSetting(L"CleanRamHeavy", g_cleanRamHeavy);
            break;
        case ID_AUTO_MIC_SWITCH: SetAutoMicSwitch(!g_autoMicSwitch.load()); break;
        case ID_HEADSET_MIC_CLEAR: SetHeadsetMic(L"", L""); break;
        case ID_SECONDARY_MIC_CLEAR: SetSecondaryMic(L"", L""); break;
        case ID_DEFAULT_PLAYBACK_CLEAR: SetDefaultPlayback(L"", L""); break;
        case ID_PLAYBACK_HOTKEY_OFF: SetSwitchHotkey(true, 0); break;
        case ID_PLAYBACK_HOTKEY_SET: PromptSwitchHotkey(true); break;
        case ID_MIC_HOTKEY_OFF: SetSwitchHotkey(false, 0); break;
        case ID_MIC_HOTKEY_SET: PromptSwitchHotkey(false); break;
        case ID_SWITCH_NOTIFY:
            g_switchNotify = !g_switchNotify;
            SaveBoolSetting(L"SwitchNotify", g_switchNotify);
            break;
        case ID_MODE_WIDGET:
        case ID_MODE_MYFINDER:
            if (g_myFinder != (cmd == ID_MODE_MYFINDER)) {
                g_myFinder = (cmd == ID_MODE_MYFINDER);
                SaveBoolSetting(L"MyFinderWidget", g_myFinder);
                widget::SetMyFinder(g_myFinder);
                widget::Destroy();
                vitals_strip::Destroy();
                g_useWidget = false;
            }
            SetMode(true);
            break;
        case ID_MODE_TRAY: SetMode(false); break;
        case ID_SUPPORT: ShellExecuteW(nullptr, L"open", L"https://buymeacoffee.com/symnistaken", nullptr, nullptr, SW_SHOWNORMAL); break;
        case ID_REPORT: report::Show(g_inst, g_hwnd); break;
        case ID_UPDATE: updates::Activate(g_hwnd); break;
        case ID_AUTO_UPDATE: updates::ToggleAutomatic(); break;
        case ID_EXPORT_SETTINGS: ExportSettings(); break;
        case ID_IMPORT_SETTINGS: ImportSettings(); break;
        case ID_POLL_LESS_FULLSCREEN: SetPollLessFullscreen(!g_pollLessFullscreen.load()); break;
        case ID_LOCAL_API_PIPE: SetLocalApiPipe(!g_localApiPipe); break;
        case ID_UI_THEME_GLASS_DARK: SetUiTheme(fluent::ThemePreset::GlassDark); break;
        case ID_TASKBAR_TEXT_AUTO: SetTaskbarText(0); break;
        case ID_TASKBAR_TEXT_WHITE: SetTaskbarText(1); break;
        case ID_TASKBAR_TEXT_BLACK: SetTaskbarText(2); break;
        case ID_UI_THEME_FLUENT_DARK: SetUiTheme(fluent::ThemePreset::FluentDark); break;
        case ID_UI_THEME_FLUENT_LIGHT: SetUiTheme(fluent::ThemePreset::FluentLight); break;
        case ID_UI_THEME_FLUENT_SYSTEM: SetUiTheme(fluent::ThemePreset::FluentSystem); break;
        case ID_TEST_ALERT: TestAlertAndSound(); break;
        case ID_RESET_SETTINGS: ResetSettingsToDefaults(); break;
        case ID_PRESET_MINIMAL: ApplyTaskbarPreset(0); break;
        case ID_PRESET_COMPACT: ApplyTaskbarPreset(1); break;
        case ID_PRESET_GAMER: ApplyTaskbarPreset(2); break;
        case ID_QUIET_HOURS_OFF: SetQuietHours(quiet_hours::Mode::Off); break;
        case ID_QUIET_HOURS_22_08: SetQuietHours(quiet_hours::Mode::Night22To08); break;
        case ID_QUIET_HOURS_23_07: SetQuietHours(quiet_hours::Mode::Night23To07); break;
        case ID_QUIET_HOURS_00_08: SetQuietHours(quiet_hours::Mode::Night00To08); break;
        case ID_QUIET_HOURS_FULLSCREEN: SetQuietHours(quiet_hours::Mode::FullscreenOnly); break;
        case ID_EXIT: DestroyWindow(g_hwnd); break;
        default: {
            int sysItem = -1, sysDir = 0;
            if (command_routing::DecodeSystemMoveCommand(cmd, kSystemItemCount, sysItem, sysDir)) {
                MoveSystemItem(sysItem, sysDir);
                break;
            }
            command_routing::DecodedDeviceCmd devCmd;
            if (command_routing::DecodeDeviceCommand(cmd, keys.size(), devCmd)) {
                const std::wstring& key = keys[devCmd.deviceIndex];
                switch (devCmd.subCmd) {
                    case DEV_TOGGLE: ToggleHidden(key); break;
                    case DEV_LEFT:   MoveEntry(key, -1); break;
                    case DEV_RIGHT:  MoveEntry(key, +1); break;
                    case DEV_RENAME: RenameDevice(key); break;
                    case DEV_RESET_NAME: ResetDeviceName(key); break;
                    case DEV_ALERT_DEFAULT: SetAlertOverride(key, alerts::kUseDefault); break;
                    case DEV_ALERT_OFF: SetAlertOverride(key, alerts::kDisabled); break;
                    case DEV_HISTORY:
                    case DEV_DASHBOARD:
                        OpenControlCenter(dashboard::kTabDevices);
                        dashboard::SelectDevice(key);
                        break;
                    case DEV_IGNORE: IgnoreDevice(key); break;
                    case DEV_KEEP_AWAKE: ToggleKeepAwake(key); break;
                    case DEV_ALERT_FIRST:
                        if (devCmd.alertSlot >= 0 && devCmd.alertSlot < alerts::kThresholdCount)
                            SetAlertOverride(key, alerts::kThresholds[devCmd.alertSlot]);
                        break;
                    default: break;
                }
                break;
            }
            const auto indexed = command_routing::DecodeIndexedCommand(
                cmd, ARRAYSIZE(POSITION_OFFSETS), alerts::kChargeLimitCount, evening_reminder::kHourCount,
                ARRAYSIZE(kOsdMenuModes), ARRAYSIZE(TEMP_PRESETS), ARRAYSIZE(sysmon::kTempAlertOptions),
                ARRAYSIZE(POLL_SECONDS), ARRAYSIZE(SYS_POLL_SECONDS), languages.size(), monitors.size(),
                model.ignored.size(), model.mics.size(), model.playbacks.size());
            switch (indexed.kind) {
                case command_routing::IndexedRangeKind::TaskbarOffsetPreset:
                    SetTaskbarOffset(POSITION_OFFSETS[indexed.index]);
                    break;
                case command_routing::IndexedRangeKind::TaskbarOffsetCustom: {
                    int px = 0;
                    if (PromptTaskbarOffset(g_hwnd, LoadTaskbarOffset(), px)) SetTaskbarOffset(px);
                    break;
                }
                case command_routing::IndexedRangeKind::ChargeLimit:
                    SetChargeLimit(alerts::kChargeLimits[indexed.index]);
                    break;
                case command_routing::IndexedRangeKind::EveningReminder:
                    SetEveningReminderHour(evening_reminder::kHours[indexed.index]);
                    break;
                case command_routing::IndexedRangeKind::AlertSound:
                    SetAlertSound(alerts::ClampAlertSound(static_cast<int>(indexed.index)));
                    break;
                case command_routing::IndexedRangeKind::OsdMode:
                    SetOsdMode(kOsdMenuModes[indexed.index]);
                    break;
                case command_routing::IndexedRangeKind::OsdCorner:
                    SetOsdCorner(osd_policy::ClampOsdCorner(static_cast<int>(indexed.index)));
                    break;
                case command_routing::IndexedRangeKind::TempPreset:
                    SetTempPreset(TEMP_PRESETS[indexed.index]);
                    break;
                case command_routing::IndexedRangeKind::TempAlert:
                    SetTempAlert(sysmon::kTempAlertOptions[indexed.index]);
                    break;
                case command_routing::IndexedRangeKind::PollBattery:
                    SetPollSeconds(POLL_SECONDS[indexed.index]);
                    break;
                case command_routing::IndexedRangeKind::PollSystem:
                    SetSystemPollSeconds(SYS_POLL_SECONDS[indexed.index]);
                    break;
                case command_routing::IndexedRangeKind::Language:
                    SetLanguage(languages[indexed.index].code);
                    break;
                case command_routing::IndexedRangeKind::Monitor:
                    SetWidgetMonitor(monitors[indexed.index].id);
                    break;
                case command_routing::IndexedRangeKind::Unignore: {
                    const auto& vp = model.ignored[indexed.index];
                    UnignoreDevice(vp.vid, vp.pid);
                    break;
                }
                case command_routing::IndexedRangeKind::HeadsetMic: {
                    const auto& m = model.mics[indexed.index];
                    SetHeadsetMic(m.id, m.name);
                    break;
                }
                case command_routing::IndexedRangeKind::SecondaryMic: {
                    const auto& m = model.mics[indexed.index];
                    SetSecondaryMic(m.id, m.name);
                    break;
                }
                case command_routing::IndexedRangeKind::DefaultPlayback: {
                    const auto& p = model.playbacks[indexed.index];
                    SetDefaultPlayback(p.id, p.name);
                    break;
                }
                case command_routing::IndexedRangeKind::PlaybackCycle:
                    ToggleCycleDevice(true, model.playbacks[indexed.index].id);
                    break;
                case command_routing::IndexedRangeKind::MicCycle:
                    ToggleCycleDevice(false, model.mics[indexed.index].id);
                    break;
                case command_routing::IndexedRangeKind::None:
                default:
                    break;
            }
            break;
        }
    }
    if (cmd != 0 && cmd != ID_EXIT) {
        if (dashboard::IsOpen() && (cmd == ID_REFRESH || cmd == ID_RESET_SETTINGS || cmd >= ID_DEVICE_FIRST))
            PushDashboardDevices();
        dashboard::RefreshSettings();
    }
}

// ---- Fluent settings model, subpages, Quick Flyout, mini menu, and Control Center Hub --------

MenuModel g_panelModel;

std::wstring CurrentLanguageLabel(const std::vector<i18n::Language>& languages) {
    if (!i18n::Choice().empty()) {
        for (const auto& l : languages)
            if (_wcsicmp(l.code.c_str(), i18n::Choice().c_str()) == 0) return l.name;
    }
    return T(L"Automatic (Windows language)");
}

std::wstring CurrentMonitorLabel(const std::vector<widget::MonitorOption>& monitors) {
    if (g_widgetMonitor == L"main") return T(L"Main monitor only");
    if (g_widgetMonitor == L"all") return T(L"All monitors");
    std::vector<std::wstring> ids;
    for (const auto& mo : monitors) ids.push_back(mo.id);
    int idx = widget::FindMonitor(ids, g_widgetMonitor);
    if (idx >= 0) return TF(L"{monitor} only", { { L"monitor", monitors[idx].label } });
    return T(L"Chosen monitor (not connected, shown on main)");
}

std::wstring CurrentOffsetLabel() {
    int current = LoadTaskbarOffset();
    if (current == 0) return T(L"Next to the notification area");
    return TF(L"{px} px from the notification area", { { L"px", std::to_wstring(current) } });
}

std::wstring CurrentVerticalLabel() {
    switch (g_verticalPlace) {
        case widget::VerticalPlace::Top: return T(L"Top of the taskbar");
        case widget::VerticalPlace::AboveTray: return T(L"Above the notification area");
        case widget::VerticalPlace::Bottom:
            return T(L"Bottom of the taskbar (moves the taskbar icons up, Windows 11)");
        default: return T(L"Automatic (keeps clear of app icons)");
    }
}

std::wstring TaskbarTextLabel(int mode) {
    switch (mode) {
        case 1:  return T(L"White");
        case 2:  return T(L"Black");
        default: return T(L"Automatic (follows Windows)");
    }
}

std::wstring CurrentUiThemeLabel(fluent::ThemePreset preset) {
    switch (preset) {
        case fluent::ThemePreset::FluentDark:   return T(L"Fluent Acrylic (Dark)");
        case fluent::ThemePreset::FluentLight:  return T(L"Fluent Acrylic (Light)");
        case fluent::ThemePreset::FluentSystem: return T(L"Fluent Acrylic (System)");
        case fluent::ThemePreset::GlassDark:
        default:                                return T(L"Glass Dark");
    }
}

std::wstring QuietHoursLabel(quiet_hours::Mode mode) {
    switch (mode) {
        case quiet_hours::Mode::Night22To08:    return L"22:00 \u2013 08:00";
        case quiet_hours::Mode::Night23To07:    return L"23:00 \u2013 07:00";
        case quiet_hours::Mode::Night00To08:    return L"00:00 \u2013 08:00";
        case quiet_hours::Mode::FullscreenOnly: return T(L"During full-screen apps");
        case quiet_hours::Mode::Off:
        default:                                return T(L"Off");
    }
}

std::wstring CurrentTaskbarPresetLabel() {
    switch (ActiveTaskbarPreset()) {
        case 0:  return T(L"Minimal");
        case 1:  return T(L"Compact");
        case 2:  return T(L"Gamer");
        default: return T(L"Custom");
    }
}

void PanelBuild(panel::Model& out) {
    g_panelModel = MenuModel{};
    i18n::Init();
    g_panelModel.languages = i18n::Available();
    if (g_panelModel.languages.size() > 64) g_panelModel.languages.resize(64);
    g_panelModel.monitors = widget::OtherMonitors();
    if (g_panelModel.monitors.size() > 31) g_panelModel.monitors.resize(31);
    g_panelModel.mics = mic_switch::ListCaptureDevices();
    if (g_panelModel.mics.size() > 32) g_panelModel.mics.resize(32);
    g_panelModel.playbacks = mic_switch::ListPlaybackDevices();
    if (g_panelModel.playbacks.size() > 32) g_panelModel.playbacks.resize(32);

    auto addHeader = [](std::vector<panel::Row>& list, const std::wstring& title, int group = 0) {
        panel::Row r;
        r.kind = panel::RowKind::SectionHeader;
        r.label = title;
        r.group = group;
        list.push_back(std::move(r));
    };
    auto addToggle = [](std::vector<panel::Row>& list, UINT id, const std::wstring& label, bool on,
                        bool grayed = false, bool indented = false, bool newCard = false, int group = 0,
                        const std::wstring& sublabel = L"") {
        panel::Row r;
        r.kind = panel::RowKind::Toggle;
        r.id = id;
        r.label = label;
        r.sublabel = sublabel;
        r.on = on;
        r.grayed = grayed;
        r.indented = indented;
        r.newCard = newCard;
        r.group = group;
        list.push_back(std::move(r));
    };
    auto addChoice = [](std::vector<panel::Row>& list, UINT popupId, const std::wstring& label,
                        const std::wstring& value, bool grayed = false, bool newCard = false, int group = 0,
                        const std::wstring& sublabel = L"") {
        panel::Row r;
        r.kind = panel::RowKind::Choice;
        r.id = popupId;
        r.label = label;
        r.sublabel = sublabel;
        r.value = value;
        r.grayed = grayed;
        r.newCard = newCard;
        r.group = group;
        list.push_back(std::move(r));
    };
    auto addAction = [](std::vector<panel::Row>& list, UINT id, const std::wstring& label,
                        bool grayed = false, bool indented = false, bool newCard = false,
                        const std::wstring& value = L"", int group = 0) {
        panel::Row r;
        r.kind = panel::RowKind::Action;
        r.id = id;
        r.label = label;
        r.value = value;
        r.grayed = grayed;
        r.indented = indented;
        r.newCard = newCard;
        r.group = group;
        list.push_back(std::move(r));
    };

    // ---- Tab 1: Batteries (group 0: Devices & Visibility, group 1: Alerts, group 2: Tracking & Polling) ----
    auto& bat = out.tabs[(int)panel::Tab::Batteries];
    addHeader(bat, T(L"Devices"), 0);
    std::vector<TrayEntry*> all = OrderedEntries(false), shown = OrderedEntries(true);
    if (all.empty()) {
        addAction(bat, 0, T(L"No devices with battery info found"), true, false, true, L"", 0);
    } else {
        for (TrayEntry* e : all) {
            const std::wstring& k = e->st.key;
            UINT base = ID_DEVICE_FIRST + (UINT)g_panelModel.keys.size() * DEV_STRIDE;
            g_panelModel.keys.push_back(k);
            auto pos = std::find(shown.begin(), shown.end(), e);
            panel::Row r;
            r.kind = panel::RowKind::DeviceCard;
            r.newCard = true;
            r.group = 0;
            r.label = DisplayName(*e);
            r.sublabel = StatusText(*e) + L"  ·  " + T(e->st.via);
            r.glyph = widget::DeviceGlyph(e->st.kind, e->st.via == L"Bluetooth");
            if (g_customIcons) r.vectorIcon = vector_icons::ForDevice(e->st.kind, e->st.via == L"Bluetooth");
            Accent ac = AccentFor(e->st);
            if (ac != Accent::None) {
                r.hasAccent = true;
                r.accentColor = AccentColorRef(ac, g_lightTaskbar);
            }
            r.on = !IsHidden(k);
            r.dim = IsHidden(k) || !e->st.connected || (e->st.asleep && g_dimSleeping);
            r.canUp = pos != shown.end() && pos != shown.begin();
            r.canDown = pos != shown.end() && pos + 1 != shown.end();
            r.id = base + DEV_TOGGLE;
            r.id2 = base + DEV_MORE_POPUP;
            r.upId = base + DEV_LEFT;
            r.downId = base + DEV_RIGHT;
            const bool offline = !e->st.connected;
            r.batteryPct = offline ? -1 : (e->st.percent >= 0 ? e->st.percent : e->lastPct);
            r.charging = !offline && !e->st.asleep && e->st.charging;
            r.low = !offline && !r.charging && r.batteryPct >= 0 && r.batteryPct <= LOW_BATTERY;
            bat.push_back(std::move(r));
        }
    }
    if (!g_unsupported.empty()) {
        addChoice(bat, ID_POPUP_UNSUPPORTED,
                  TF(L"No battery info ({count})", { { L"count", std::to_wstring(g_unsupported.size()) } }),
                  T(L"View"), false, true, 0);
    }
    g_panelModel.ignored = ignore_devices::Parse(LoadIgnoreDevicesRaw());
    if (g_panelModel.ignored.size() > 64) g_panelModel.ignored.resize(64);
    addChoice(bat, ID_POPUP_IGNORED, T(L"Ignored devices..."),
              g_panelModel.ignored.empty() ? std::wstring(T(L"None"))
                                           : std::to_wstring(g_panelModel.ignored.size()),
              g_panelModel.ignored.empty(), true, 0);

    addHeader(bat, T(L"Visibility"), 0);
    addToggle(bat, ID_DIM_SLEEPING, T(L"Dim sleeping devices"), g_dimSleeping, false, false, true, 0);
    addToggle(bat, ID_HIDE_LAST_KNOWN, T(L"Hide last known / asleep devices"), g_hideLastKnown, false, false, false, 0);
    addToggle(bat, ID_KEEP_MOUSE_LAST_KNOWN, T(L"Keep last known battery for mice"), g_keepMouseLastKnown,
              !g_hideLastKnown, false, false, 0);
    addToggle(bat, ID_SHOW_DISCONNECTED, T(L"Show disconnected devices"), g_showDisconnectedDevices, false, false, false, 0);
    addToggle(bat, ID_TRAY_WHEN_EMPTY, T(L"Move to tray when no devices"), g_trayWhenEmpty, !g_wantWidget, false, false, 0);

    addHeader(bat, T(L"Battery alerts"), 1);
    addChoice(bat, ID_POPUP_CHARGE_LIMIT, T(L"Notify when charged to (saves the battery)"),
              g_chargeLimit ? std::to_wstring(g_chargeLimit) + L"%" : std::wstring(T(L"Off")),
              false, true, 1);
    addChoice(bat, ID_POPUP_EVENING_REMINDER, T(L"Evening charge reminder"),
              EveningReminderLabel(g_eveningReminderHour), !g_recordHistory, false, 1,
              !g_recordHistory ? T(L"Requires 'Record battery history' in Tracking & Polling") : L"");
    addToggle(bat, ID_CHARGED_ALERT, T(L"Notify when fully charged"), g_chargedAlert, false, false, false, 1);
    addToggle(bat, ID_TIERED_ALERTS, T(L"Warn again at 10% and 5%"), g_tieredAlerts, false, false, false, 1);
    addToggle(bat, ID_SHORT_RUNTIME_ALERT, T(L"Warn when a battery won't last the day"), g_shortRuntimeAlert,
              !g_recordHistory, false, false, 1,
              !g_recordHistory ? T(L"Requires 'Record battery history' in Tracking & Polling") : L"");
    addHeader(bat, T(L"Sound & In-Game"), 1);
    addChoice(bat, ID_POPUP_ALERT_SOUND, T(L"Alert sound"), T(AlertSoundLabelKey(g_alertSound)), false, true, 1);
    addChoice(bat, ID_POPUP_QUIET_HOURS, T(L"Quiet hours"), QuietHoursLabel(g_quietHours), false, false, 1,
              T(L"Silence alert sounds and desktop notifications while active"));
    addChoice(bat, ID_POPUP_OSD_MODE, T(L"In-game alerts"), T(OsdModeLabelKey(g_osdMode)), false, false, 1);
    addChoice(bat, ID_POPUP_OSD_CORNER, T(L"In-game alert corner"), T(OsdCornerLabelKey(g_osdCorner)), false, false, 1);
    addAction(bat, ID_TEST_ALERT, T(L"Test in-game alert & sound"), false, false, false, T(L"Preview"), 1);

    addHeader(bat, T(L"History & Tracking"), 2);
    addToggle(bat, ID_RECORD_HISTORY, T(L"Record battery history"), g_recordHistory, false, false, true, 2);
    std::wstring trackVal = (g_trackSince || g_trackAwake || g_trackEmpty) ? T(L"On") : T(L"Off");
    addChoice(bat, ID_POPUP_TRACKING, T(L"Battery tracking"), trackVal, false, false, 2);
    addHeader(bat, T(L"Polling"), 2);
    addChoice(bat, ID_POPUP_POLL_BATTERY, T(L"Check battery every"),
              FormatDurationLabel((DWORD)(g_pollIntervalMs / 1000)), false, true, 2);
    addToggle(bat, ID_POLL_LESS_FULLSCREEN, T(L"Poll less during full-screen games"),
              g_pollLessFullscreen.load(), false, false, false, 2);

    // ---- Tab 2: System ----
    auto& sys = out.tabs[(int)panel::Tab::System];
    addHeader(sys, T(L"System"));
    std::vector<int> visibleSys;
    for (int id : g_systemOrder) {
        if (id == 6 && !g_hasLaptopBat) continue;
        visibleSys.push_back(id);
    }
    for (size_t idx = 0; idx < visibleSys.size(); ++idx) {
        int item = visibleSys[idx];
        bool canUp = idx > 0, canDown = idx + 1 < visibleSys.size();
        UINT upId = ID_SYS_MOVE_FIRST + (UINT)item * 2;
        UINT downId = ID_SYS_MOVE_FIRST + (UINT)item * 2 + 1;
        Accent ac = SystemAccentFor(item);
        panel::Row hdr;
        hdr.kind = panel::RowKind::SystemHeader;
        hdr.newCard = true;
        hdr.canUp = canUp;
        hdr.canDown = canDown;
        hdr.upId = upId;
        hdr.downId = downId;
        if (ac != Accent::None) {
            hdr.hasAccent = true;
            hdr.accentColor = AccentColorRef(ac, g_lightTaskbar);
        }

        if (item == 0) {
            hdr.glyph = 0xE950;
            if (g_customIcons) hdr.vectorIcon = vector_icons::VectorIcon::Cpu;
            hdr.label = T(L"CPU");
            hdr.hasSwitch = false;
            std::vector<std::wstring> parts;
            if (g_showCpu && g_sys.cpu >= 0) parts.push_back(std::to_wstring(g_sys.cpu) + L"%");
            if (g_showCpuTemp && g_cpuTemp.tempC >= 0) parts.push_back(std::to_wstring(g_cpuTemp.tempC) + L" °C");
            if (g_showCpuW && g_sys.cpuWatts >= 0) parts.push_back(std::to_wstring(g_sys.cpuWatts) + L" W");
            bool anyCpu = g_showCpu || g_showCpuTemp || g_showCpuW;
            hdr.value = !anyCpu ? T(L"Off") : (parts.empty() ? L"..." : JoinParts(parts, L" · "));
            hdr.dim = !anyCpu;
            if (g_showCpuTemp && g_cpuTemp.tempC < 0) hdr.sublabel = CpuTempStatusText();
            sys.push_back(std::move(hdr));
            addToggle(sys, ID_SHOW_CPU, T(L"Show CPU usage"), g_showCpu, false, true);
            addToggle(sys, ID_SHOW_CPU_TEMP, T(L"Show CPU temperature"), g_showCpuTemp, false, true);
            if (cputemp::HelperInstalled())
                addAction(sys, ID_REMOVE_TEMP, T(L"Remove the CPU temperature helper..."), false, true);
            addToggle(sys, ID_SHOW_CPU_W, T(L"Show CPU power (watts)"), g_showCpuW, false, true);
        } else if (item == 1) {
            hdr.glyph = 0xE964;
            if (g_customIcons) hdr.vectorIcon = vector_icons::VectorIcon::Ram;
            hdr.label = T(L"RAM usage");
            hdr.hasSwitch = true;
            hdr.on = g_showRam;
            hdr.id = ID_SHOW_RAM;
            hdr.value = !g_showRam ? T(L"Off")
                      : (g_sys.ram >= 0 ? FormatGbPair(g_sys.ram, g_sys.ramUsedGb, g_sys.ramTotalGb) : L"...");
            hdr.dim = !g_showRam;
            sys.push_back(std::move(hdr));
            addToggle(sys, ID_CLEAN_RAM_HEAVY, T(L"Clean RAM: also clear the standby and modified lists"),
                      g_cleanRamHeavy, false, true, false, 0, T(L"Can freeze the PC for up to a minute"));
        } else if (item == 2) {
            hdr.glyph = 0xE7F4;
            if (g_customIcons) hdr.vectorIcon = vector_icons::VectorIcon::Gpu;
            hdr.label = L"GPU";
            hdr.hasSwitch = false;
            hdr.sublabel = g_gpu.available ? g_gpu.name : std::wstring();
            std::vector<std::wstring> parts;
            if (g_gpu.available) {
                if (g_showGpu && g_gpu.use >= 0) parts.push_back(std::to_wstring(g_gpu.use) + L"%");
                if (g_showGpuTemp && g_gpu.tempC >= 0) parts.push_back(std::to_wstring(g_gpu.tempC) + L" °C");
                if (g_showGpuW && g_gpu.watts >= 0) parts.push_back(std::to_wstring(g_gpu.watts) + L" W");
                if (g_showGpuClocks) {
                    std::wstring clkStr = gpumon::FormatClocksMhz(g_gpu.gpuClockMhz, g_gpu.vramClockMhz);
                    if (!clkStr.empty()) parts.push_back(clkStr);
                }
            }
            bool anyGpu = g_showGpu || g_showGpuTemp || g_showGpuClocks || g_showGpuW;
            hdr.value = !anyGpu ? T(L"Off") : (parts.empty() ? L"..." : JoinParts(parts, L" · "));
            hdr.dim = !anyGpu;
            sys.push_back(std::move(hdr));
            addToggle(sys, ID_SHOW_GPU, T(L"Show GPU usage"), g_showGpu, false, true);
            addToggle(sys, ID_SHOW_GPU_TEMP, T(L"Show GPU temperature"), g_showGpuTemp, false, true);
            addToggle(sys, ID_SHOW_GPU_CLOCKS, T(L"Show GPU clocks (MHz)"), g_showGpuClocks, false, true);
            addToggle(sys, ID_SHOW_GPU_W, T(L"Show GPU power (watts)"), g_showGpuW, false, true);
        } else if (item == 3) {
            hdr.glyph = 0xE964;
            if (g_customIcons) hdr.vectorIcon = vector_icons::VectorIcon::Vram;
            hdr.label = T(L"GPU memory");
            hdr.hasSwitch = true;
            hdr.on = g_showVram;
            hdr.id = ID_SHOW_VRAM;
            hdr.sublabel = g_gpu.available ? g_gpu.name : std::wstring();
            hdr.value = !g_showVram ? T(L"Off")
                      : (g_gpu.available && g_gpu.vram >= 0 ? FormatGbPair(g_gpu.vram, g_gpu.vramUsedGb, g_gpu.vramTotalGb)
                                                            : L"...");
            hdr.dim = !g_showVram;
            sys.push_back(std::move(hdr));
        } else if (item == 4) {
            hdr.glyph = 0xEDA2;
            if (g_customIcons) hdr.vectorIcon = vector_icons::VectorIcon::Disk;
            hdr.label = T(L"Storage");
            hdr.hasSwitch = false;
            hdr.sublabel = g_disk.available ? g_disk.name : std::wstring();
            std::vector<std::wstring> parts;
            if (g_disk.available) {
                if (g_showDiskUse && g_disk.usePct >= 0) parts.push_back(std::to_wstring(g_disk.usePct) + L"%");
                if (g_showDiskTemp && g_disk.tempC >= 0) parts.push_back(std::to_wstring(g_disk.tempC) + L" °C");
                if ((g_showDiskUse || g_showDiskTemp) && g_disk.totalGb > 0.0)
                    parts.push_back(diskmon::FormatCapacityGb(g_disk.freeGb));
            }
            bool anyDisk = AnyDiskReading();
            hdr.value = !anyDisk ? T(L"Off") : (parts.empty() ? L"..." : JoinParts(parts, L" · "));
            hdr.dim = !anyDisk;
            sys.push_back(std::move(hdr));
            addToggle(sys, ID_SHOW_DISK_TEMP, T(L"Show storage temperature"), g_showDiskTemp, false, true);
            addToggle(sys, ID_SHOW_DISK_USE, T(L"Show storage usage"), g_showDiskUse, false, true);
        } else if (item == 5) {
            hdr.glyph = 0xE839;
            if (g_customIcons) hdr.vectorIcon = vector_icons::VectorIcon::Network;
            hdr.label = T(L"Network");
            hdr.hasSwitch = true;
            hdr.on = g_showNetSpeed;
            hdr.id = ID_SHOW_NET_SPEED;
            hdr.value = !g_showNetSpeed ? T(L"Off")
                      : (g_net.available && g_net.downBytesPerSec >= 0.0
                             ? (L"\u2193 " + netmon::FormatRateCompact(g_net.downBytesPerSec) +
                                L" · \u2191 " + netmon::FormatRateCompact(g_net.upBytesPerSec))
                             : L"...");
            hdr.dim = !g_showNetSpeed;
            sys.push_back(std::move(hdr));
        } else if (item == 6) {
            hdr.glyph = 0xEBA0;
            if (g_customIcons) hdr.vectorIcon = vector_icons::VectorIcon::LaptopBattery;
            hdr.label = T(L"Laptop battery");
            hdr.hasSwitch = false;
            if (g_laptopBat.present) {
                std::wstring state = g_laptopBat.charging ? T(L"Charging")
                                   : g_laptopBat.acOnline ? T(L"Plugged in")
                                                          : T(L"On battery");
                if (!g_laptopBat.charging && g_laptopBat.remainingMinutes > 0)
                    state += L" · " + laptopbat::FormatRemaining(g_laptopBat.remainingMinutes);
                hdr.sublabel = state;
            }
            std::vector<std::wstring> parts;
            if (g_laptopBat.present) {
                if (g_showLaptopBat && g_laptopBat.percent >= 0) parts.push_back(std::to_wstring(g_laptopBat.percent) + L"%");
                if (g_showLaptopBatW && g_laptopBat.hasWatts) parts.push_back(laptopbat::FormatWattsDetailed(g_laptopBat.watts));
            }
            bool anyBat = AnyLaptopBatReading();
            hdr.value = !anyBat ? T(L"Off") : (parts.empty() ? L"..." : JoinParts(parts, L" · "));
            hdr.dim = !anyBat;
            sys.push_back(std::move(hdr));
            addToggle(sys, ID_SHOW_LAPTOP_BAT, T(L"Show laptop battery (%)"), g_showLaptopBat, false, true);
            addToggle(sys, ID_SHOW_LAPTOP_BAT_W, T(L"Show battery power (watts)"), g_showLaptopBatW, false, true);
        }
    }
    addHeader(sys, T(L"Options"));
    addChoice(sys, ID_POPUP_TEMP_COLORS, T(L"Temperature colours"), TempPresetLabel(g_tempPreset), false, true);
    addChoice(sys, ID_POPUP_TEMP_ALERT, T(L"High temperature alert"), TempAlertLabel());
    addChoice(sys, ID_POPUP_POLL_SYSTEM, T(L"Check system every"), FormatDurationLabel(g_sysPollSeconds));

    // ---- Tab 3: Appearance ----
    auto& app = out.tabs[(int)panel::Tab::Appearance];
    addHeader(app, T(L"Control Center"));
    addChoice(app, ID_POPUP_UI_THEME, T(L"Window theme"), CurrentUiThemeLabel(g_uiTheme), false, true);
    addHeader(app, T(L"Quick presets"));
    addChoice(app, ID_POPUP_TASKBAR_PRESET, T(L"Taskbar preset"), CurrentTaskbarPresetLabel(), false, true);
    addHeader(app, T(L"Display mode"));
    {
        panel::Row seg;
        seg.kind = panel::RowKind::Segmented;
        seg.newCard = true;
        seg.label = T(L"Show on the taskbar");
        seg.sublabel = T(L"Show as tray icons");
        seg.on = g_wantWidget;
        seg.id = ID_MODE_WIDGET;
        seg.id2 = ID_MODE_TRAY;
        app.push_back(std::move(seg));
    }
    if (g_myFinder || FindWindowW(L"MyFinderApp", nullptr))
        addToggle(app, ID_MODE_MYFINDER, T(L"Show on MyDockFinder (experimental)"), g_wantWidget && g_myFinder);
    addToggle(app, ID_TRAY_DEVICE_ICONS, T(L"Tray icons show the device type"), g_trayDeviceIcons, g_wantWidget);

    addHeader(app, T(L"Position on the taskbar"));
    addChoice(app, ID_POPUP_BAT_POS, T(L"Battery strip position"),
              StripPlaceLabel(g_farLeft, g_beforeApps), !g_wantWidget || g_myFinder, true);
    addChoice(app, ID_POPUP_VIT_POS, T(L"System strip position"),
              StripPlaceLabel(g_vitalsFarLeft, g_vitalsBeforeApps), !g_wantWidget || !AnyReading() || g_myFinder);
    addChoice(app, ID_POPUP_STRIP_ORDER, T(L"Strip order"),
              g_vitalsFirst ? T(L"System first") : T(L"Batteries first"),
              !g_wantWidget || SplitStrips() || !AnyReading());
    addChoice(app, ID_POPUP_TASKBAR_POS, T(L"Distance from notification area"), CurrentOffsetLabel(), !g_wantWidget);
    addToggle(app, ID_MAKE_ROOM, T(L"Make room for other taskbar widgets"), g_makeRoom, !g_wantWidget);
    if (widget::Vertical())
        addChoice(app, ID_POPUP_VERTICAL_POS, T(L"Position on a vertical taskbar"), CurrentVerticalLabel(),
                  !g_wantWidget);
    if (!g_panelModel.monitors.empty())
        addChoice(app, ID_POPUP_MONITORS, T(L"Show the widget on"), CurrentMonitorLabel(g_panelModel.monitors),
                  !g_wantWidget);

    addHeader(app, T(L"Layout & Icons"));
    addToggle(app, ID_CUSTOM_ICONS, T(L"Custom crisp vector icons"), g_customIcons, !g_wantWidget, false, true);
    addToggle(app, ID_TWO_ROWS, T(L"Compact 2-row layout"), g_twoRows, !g_wantWidget);
    addToggle(app, ID_STACKED, T(L"Icons above percentages (narrower)"), g_stacked, !g_wantWidget || g_twoRows);
    addToggle(app, ID_PERCENT_SIGN, T(L"Show percent sign (%)"), g_showPercentSign, !g_wantWidget);
    addToggle(app, ID_RING_STYLE, T(L"Ring style (icon inside a battery ring)"), g_ringStyle,
              !g_wantWidget || g_stacked || g_twoRows);
    addToggle(app, ID_ANIMATE_CHARGING, T(L"Animate charging devices"), g_animateCharging, !g_wantWidget);
    addToggle(app, ID_CONNECTION_ICONS, T(L"Mark devices on a 2.4 GHz receiver"), g_connectionIcons, !g_wantWidget);
    addToggle(app, ID_RUNTIME_WIDGET, T(L"Show estimated time instead of % (when available)"),
              g_runtimeWidget, !g_wantWidget || !g_recordHistory, false, false, 0,
              !g_recordHistory ? T(L"Requires 'Record battery history' in Settings -> Tracking & Polling") : L"");

    addHeader(app, T(L"Colors"));
    addToggle(app, ID_BRAND_COLORS, T(L"Brand colors (Razer green, Logitech blue, ...)"), g_brandColors, false, false, true);
    addToggle(app, ID_SYSTEM_COLORS, T(L"System colors (CPU blue, RAM purple, GPU green, ...)"), g_systemColors);
    addToggle(app, ID_WIDGET_BACKGROUND, T(L"Background behind taskbar text (for transparent taskbars)"),
              g_widgetBackground, !g_wantWidget);
    addChoice(app, ID_POPUP_TASKBAR_TEXT, T(L"Taskbar text color"), TaskbarTextLabel(g_taskbarText), false, false, 0,
              T(L"Pick White or Black if the text is hard to read on a restyled or transparent taskbar"));

    addHeader(app, T(L"Hover card"));
    addToggle(app, ID_HOVER_CARD, T(L"Show a card when the mouse rests on a device"), g_hoverCard, !g_wantWidget, false, true);
    addToggle(app, ID_HOVER_CHART, T(L"Show live charts in the card"), g_hoverChart, !g_wantWidget || !g_hoverCard);

    // ---- Tab 4: General ----
    auto& gen = out.tabs[(int)panel::Tab::General];
    addHeader(gen, T(L"Startup & Language"));
    addChoice(gen, ID_POPUP_LANG, T(L"Language"), CurrentLanguageLabel(g_panelModel.languages), false, true);
    addToggle(gen, ID_AUTOSTART, T(L"Start with Windows"), AutostartEnabled());

    addHeader(gen, T(L"Headset microphone"));
    addToggle(gen, ID_AUTO_MIC_SWITCH, T(L"Auto-switch microphone with headset"), g_autoMicSwitch.load(), false, false, true, 0,
              T(L"When the headset turns on, Windows switches the microphone to it, and back to the secondary microphone (such as a webcam or desk mic) when it turns off"));
    const std::wstring headsetMicLabel = g_headsetMicId.empty()
        ? std::wstring(T(L"Not set"))
        : mic_switch::DisplayNameForId(g_panelModel.mics, g_headsetMicId, g_headsetMicName);
    const std::wstring secondaryMicLabel = g_secondaryMicId.empty()
        ? std::wstring(T(L"Not set"))
        : mic_switch::DisplayNameForId(g_panelModel.mics, g_secondaryMicId, g_secondaryMicName);
    addChoice(gen, ID_POPUP_HEADSET_MIC, T(L"Headset microphone"), headsetMicLabel, !g_autoMicSwitch.load(), false, 0,
              T(L"Used when your headset is turned on and connected"));
    addChoice(gen, ID_POPUP_SECONDARY_MIC, T(L"Secondary microphone"), secondaryMicLabel, !g_autoMicSwitch.load(), false,
              0, T(L"Used when your headset is turned off or disconnected"));
    addChoice(gen, ID_POPUP_MIC_CYCLE, T(L"Microphones to switch between"), CycleLabel(g_micCycle), false, true);
    std::wstring micHotkeySub;
    if (g_micCycle.empty()) micHotkeySub = T(L"Select microphones first");
    else if (g_micCycle.size() > 1) micHotkeySub = T(L"Each press moves to the next connected device");
    addChoice(gen, ID_POPUP_MIC_HOTKEY, T(L"Microphone shortcut"), PlaybackHotkeyLabel(g_micHotkey), g_micCycle.empty(),
              false, 0, micHotkeySub);

    addHeader(gen, T(L"Default playback"));
    const std::wstring defaultPlaybackLabel = g_defaultPlaybackId.empty()
        ? std::wstring(T(L"Not set"))
        : mic_switch::DisplayNameForId(g_panelModel.playbacks, g_defaultPlaybackId, g_defaultPlaybackName);
    addChoice(gen, ID_POPUP_DEFAULT_PLAYBACK, T(L"Default playback device"), defaultPlaybackLabel, false, true);
    addChoice(gen, ID_POPUP_PLAYBACK_CYCLE, T(L"Other playback devices"), CycleLabel(g_playbackCycle),
              g_defaultPlaybackId.empty());
    std::wstring hotkeySub;
    if (g_defaultPlaybackId.empty()) hotkeySub = T(L"Select a default playback device first");
    else if (!g_playbackCycle.empty()) hotkeySub = T(L"Each press moves to the next connected device");
    addChoice(gen, ID_POPUP_PLAYBACK_HOTKEY, T(L"Playback shortcut"), PlaybackHotkeyLabel(g_playbackHotkey),
              g_defaultPlaybackId.empty(), false, 0, hotkeySub);
    addToggle(gen, ID_SWITCH_NOTIFY, T(L"Show the new device when switching"), g_switchNotify, false, false, true, 0,
              T(L"Shows the name of the new playback device or microphone in a corner of the screen"));

    addHeader(gen, T(L"Advanced & Backup"));
    addToggle(gen, ID_LOCAL_API_PIPE, T(L"Local JSON pipe (\\\\.\\pipe\\TaskbarVitals)"), g_localApiPipe, false, false, true);
    addAction(gen, ID_EXPORT_SETTINGS, T(L"Export settings..."));
    addAction(gen, ID_IMPORT_SETTINGS, T(L"Import settings..."));
    addAction(gen, ID_RESET_SETTINGS, T(L"Reset settings to defaults..."));

    addHeader(gen, T(L"Updates & Support"));
    addToggle(gen, ID_AUTO_UPDATE, T(L"Automatically check for updates"), updates::AutomaticEnabled(),
              !updates::Supported(), false, true);
    addAction(gen, ID_UPDATE, updates::MenuLabel(), updates::Busy());
    addAction(gen, ID_REPORT, T(L"Request support for a device..."));
    addAction(gen, ID_SUPPORT, T(L"Support the project..."));

    // ---- Footer ----
    out.footer.push_back({ T(L"Refresh now"), 0xE72C, ID_REFRESH });
    out.footer.push_back({ T(L"Exit"), 0xE711, ID_EXIT });
}

constexpr UINT kSubDevAlertsBit = 0x80000000u;
constexpr UINT kInputTagRename = 1;
constexpr UINT kInputTagOffset = 2;

bool PanelBuildSubpage(UINT popupId, panel::SubpageModel& out) {
    out = panel::SubpageModel{};
    if (!popupId) return false;

    auto addOpt = [&](panel::OptionKind kind, const std::wstring& label, UINT cmd, bool checked = false,
                      bool grayed = false, bool destructive = false, const std::wstring& sub = L"",
                      wchar_t glyph = 0, UINT subPopupId = 0) {
        panel::OptionItem it;
        it.kind = kind;
        it.label = label;
        it.sublabel = sub;
        it.glyph = glyph;
        it.checked = checked;
        it.grayed = grayed;
        it.destructive = destructive;
        it.cmd = cmd;
        it.subPopupId = subPopupId;
        out.items.push_back(std::move(it));
    };

    const bool wantDevAlerts = (popupId & kSubDevAlertsBit) != 0;
    const UINT rawId = popupId & ~kSubDevAlertsBit;

    if (rawId >= ID_DEVICE_FIRST && rawId < ID_DEVICE_FIRST + g_panelModel.keys.size() * DEV_STRIDE) {
        const UINT rel = rawId - ID_DEVICE_FIRST;
        if ((rel % DEV_STRIDE) != DEV_MORE_POPUP) return false;
        const size_t idx = rel / DEV_STRIDE;
        if (idx >= g_panelModel.keys.size()) return false;
        const std::wstring& key = g_panelModel.keys[idx];
        auto it = g_entries.find(key);
        if (it == g_entries.end()) return false;
        const TrayEntry& e = it->second;
        const UINT base = ID_DEVICE_FIRST + static_cast<UINT>(idx) * DEV_STRIDE;
        const int selectedThreshold = alerts::OverrideFor(g_alertOverrides, key);

        if (wantDevAlerts) {
            out.title = T(L"Battery alerts");
            out.subtitle = DisplayName(e);
            addOpt(panel::OptionKind::Radio, T(L"Use default (15%)"), base + DEV_ALERT_DEFAULT,
                   selectedThreshold == alerts::kUseDefault);
            addOpt(panel::OptionKind::Radio, T(L"Disable notifications"), base + DEV_ALERT_OFF,
                   selectedThreshold == alerts::kDisabled);
            addOpt(panel::OptionKind::Separator, L"", 0);
            for (int i = 0; i < alerts::kThresholdCount; ++i) {
                const int level = alerts::kThresholds[i];
                addOpt(panel::OptionKind::Radio, std::to_wstring(level) + L"%",
                       base + DEV_ALERT_FIRST + static_cast<UINT>(i), selectedThreshold == level);
            }
            return true;
        }

        out.title = DisplayName(e);
        out.subtitle = StatusText(e);
        out.input.present = true;
        out.input.label = T(L"Device display name:");
        out.input.initial = DisplayName(e);
        out.input.submitLabel = T(L"Save");
        out.input.resetLabel = T(L"Reset to original name");
        out.input.resetCmd = base + DEV_RESET_NAME;
        out.input.resetEnabled = (g_aliases.count(key) != 0);
        out.input.maxChars = static_cast<int>(aliases::kMaxNameLength);
        out.input.submitTag = kInputTagRename;

        if (!e.st.via.empty()) {
            addOpt(panel::OptionKind::Info, TF(L"Connection: {connection}", { { L"connection", T(e.st.via) } }), 0);
        }
        std::wstring alertSub = T(L"Use default (15%)");
        if (selectedThreshold == alerts::kDisabled) alertSub = T(L"Disable notifications");
        else if (selectedThreshold > 0) alertSub = std::to_wstring(selectedThreshold) + L"%";
        addOpt(panel::OptionKind::Action, T(L"Battery alerts"), 0, false, false, false, alertSub, 0xEA8F,
               rawId | kSubDevAlertsBit);
        addOpt(panel::OptionKind::Action, T(L"Open device details & history"), base + DEV_DASHBOARD, false, false,
               false, L"", 0xE81C);
        if (speaker_keepalive::Eligible(key)) {
            addOpt(panel::OptionKind::Toggle, T(L"Keep speaker awake"), base + DEV_KEEP_AWAKE,
                   g_keepAwake.count(key) != 0, false, false,
                   T(L"Plays an inaudible sound so the speaker does not beep while idle"));
        }
        addOpt(panel::OptionKind::Separator, L"", 0);
        addOpt(panel::OptionKind::Action, T(L"Ignore this device..."), base + DEV_IGNORE, false,
               !(e.st.vid && e.st.pid), true, L"", 0xE711);
        return true;
    }

    if (wantDevAlerts) return false;

    switch (rawId) {
        case ID_POPUP_CHARGE_LIMIT:
            out.title = T(L"Notify when charged to (saves the battery)");
            addOpt(panel::OptionKind::Radio, T(L"Off"), ID_LIMIT_OFF, g_chargeLimit == 0);
            addOpt(panel::OptionKind::Separator, L"", 0);
            for (UINT i = 0; i < static_cast<UINT>(alerts::kChargeLimitCount); ++i) {
                addOpt(panel::OptionKind::Radio, std::to_wstring(alerts::kChargeLimits[i]) + L"%",
                       ID_LIMIT_FIRST + i, g_chargeLimit == alerts::kChargeLimits[i]);
            }
            return true;

        case ID_POPUP_EVENING_REMINDER:
            out.title = T(L"Evening charge reminder");
            addOpt(panel::OptionKind::Radio, T(L"Off"), ID_EVENING_REMINDER_OFF, g_eveningReminderHour == 0);
            addOpt(panel::OptionKind::Separator, L"", 0);
            for (UINT i = 0; i < static_cast<UINT>(evening_reminder::kHourCount); ++i) {
                const int h = evening_reminder::kHours[i];
                addOpt(panel::OptionKind::Radio, EveningReminderLabel(h), ID_EVENING_REMINDER_FIRST + i,
                       g_eveningReminderHour == h);
            }
            return true;

        case ID_POPUP_ALERT_SOUND: {
            out.title = T(L"Alert sound");
            const alerts::AlertSound modes[] = { alerts::AlertSound::Off, alerts::AlertSound::SystemDefault };
            for (UINT i = 0; i < ARRAYSIZE(modes); ++i) {
                addOpt(panel::OptionKind::Radio, T(AlertSoundLabelKey(modes[i])), ID_ALERT_SOUND_FIRST + i,
                       g_alertSound == modes[i]);
            }
            return true;
        }

        case ID_POPUP_OSD_MODE:
            out.title = T(L"In-game alerts");
            for (UINT i = 0; i < ARRAYSIZE(kOsdMenuModes); ++i) {
                addOpt(panel::OptionKind::Radio, T(OsdModeLabelKey(kOsdMenuModes[i])), ID_OSD_MODE_FIRST + i,
                       g_osdMode == kOsdMenuModes[i]);
            }
            return true;

        case ID_POPUP_OSD_CORNER: {
            out.title = T(L"In-game alert corner");
            const osd_policy::OsdCorner corners[] = {
                osd_policy::OsdCorner::TopRight, osd_policy::OsdCorner::TopLeft,
                osd_policy::OsdCorner::BottomRight, osd_policy::OsdCorner::BottomLeft,
            };
            for (UINT i = 0; i < ARRAYSIZE(corners); ++i) {
                addOpt(panel::OptionKind::Radio, T(OsdCornerLabelKey(corners[i])), ID_OSD_CORNER_FIRST + i,
                       g_osdCorner == corners[i]);
            }
            return true;
        }

        case ID_POPUP_TRACKING:
            out.title = T(L"Battery tracking");
            addOpt(panel::OptionKind::Toggle, T(L"Time since charge"), ID_TRACK_SINCE, g_trackSince);
            addOpt(panel::OptionKind::Toggle, T(L"Awake time (rough)"), ID_TRACK_AWAKE, g_trackAwake);
            addOpt(panel::OptionKind::Toggle, T(L"Estimated time to empty"), ID_TRACK_EMPTY, g_trackEmpty,
                   !g_recordHistory);
            return true;

        case ID_POPUP_UNSUPPORTED:
            out.title = TF(L"No battery info ({count})", { { L"count", std::to_wstring(g_unsupported.size()) } });
            for (const auto& n : g_unsupported) addOpt(panel::OptionKind::Info, n, 0);
            addOpt(panel::OptionKind::Separator, L"", 0);
            addOpt(panel::OptionKind::Action, T(L"Request support for a device..."), ID_REPORT, false, false, false, L"", 0xE897);
            return true;

        case ID_POPUP_POLL_BATTERY:
            out.title = T(L"Check battery every");
            for (UINT i = 0; i < ARRAYSIZE(POLL_SECONDS); ++i) {
                const DWORD s = POLL_SECONDS[i];
                addOpt(panel::OptionKind::Radio, FormatDurationLabel(s), ID_POLL_FIRST + i,
                       s * 1000 == g_pollIntervalMs);
            }
            return true;

        case ID_POPUP_IGNORED:
            out.title = T(L"Ignored devices...");
            g_panelModel.ignored = ignore_devices::Parse(LoadIgnoreDevicesRaw());
            if (g_panelModel.ignored.size() > 64) g_panelModel.ignored.resize(64);
            if (g_panelModel.ignored.empty()) {
                addOpt(panel::OptionKind::Info, T(L"None"), 0);
            } else {
                for (size_t i = 0; i < g_panelModel.ignored.size(); ++i) {
                    const std::wstring id = ignore_devices::FormatPair(g_panelModel.ignored[i].vid, g_panelModel.ignored[i].pid);
                    addOpt(panel::OptionKind::Action, TF(L"Unignore {id}", { { L"id", id } }),
                           ID_UNIGNORE_FIRST + static_cast<UINT>(i));
                }
            }
            return true;

        case ID_POPUP_TEMP_COLORS:
            out.title = T(L"Temperature colours");
            for (UINT i = 0; i < ARRAYSIZE(TEMP_PRESETS); ++i) {
                addOpt(panel::OptionKind::Radio, TempPresetLabel(TEMP_PRESETS[i]), ID_TEMP_PRESET_FIRST + i,
                       g_tempPreset == TEMP_PRESETS[i]);
            }
            return true;

        case ID_POPUP_TEMP_ALERT:
            out.title = T(L"High temperature alert");
            addOpt(panel::OptionKind::Radio, T(L"Off"), ID_TEMP_ALERT_OFF, g_tempAlertC == 0);
            addOpt(panel::OptionKind::Radio, TempAlertMatchLabel(), ID_TEMP_ALERT_MATCH,
                   g_tempAlertC == sysmon::kTempAlertMatchPreset);
            addOpt(panel::OptionKind::Separator, L"", 0);
            for (UINT i = 0; i < ARRAYSIZE(sysmon::kTempAlertOptions); ++i) {
                addOpt(panel::OptionKind::Radio, std::to_wstring(sysmon::kTempAlertOptions[i]) + L" °C",
                       ID_TEMP_ALERT_FIRST + i, g_tempAlertC == sysmon::kTempAlertOptions[i]);
            }
            return true;

        case ID_POPUP_POLL_SYSTEM:
            out.title = T(L"Check system every");
            for (UINT i = 0; i < ARRAYSIZE(SYS_POLL_SECONDS); ++i) {
                const DWORD s = SYS_POLL_SECONDS[i];
                addOpt(panel::OptionKind::Radio, FormatDurationLabel(s), ID_SYS_POLL_FIRST + i,
                       s == g_sysPollSeconds);
            }
            return true;

        case ID_POPUP_BAT_POS: {
            out.title = T(L"Battery strip position");
            const bool en = g_wantWidget && !g_myFinder;
            addOpt(panel::OptionKind::Radio, T(L"Left end of the taskbar"), ID_BAT_LEFT, g_farLeft, !en);
            addOpt(panel::OptionKind::Radio, T(L"Just before the taskbar apps"), ID_BAT_BEFORE,
                   !g_farLeft && g_beforeApps, !en);
            addOpt(panel::OptionKind::Radio, T(L"Next to the clock"), ID_BAT_CLOCK,
                   !g_farLeft && !g_beforeApps, !en);
            return true;
        }

        case ID_POPUP_VIT_POS: {
            out.title = T(L"System strip position");
            const bool en = g_wantWidget && AnyReading() && !g_myFinder;
            addOpt(panel::OptionKind::Radio, T(L"Left end of the taskbar"), ID_VIT_LEFT, g_vitalsFarLeft, !en);
            addOpt(panel::OptionKind::Radio, T(L"Just before the taskbar apps"), ID_VIT_BEFORE,
                   !g_vitalsFarLeft && g_vitalsBeforeApps, !en);
            addOpt(panel::OptionKind::Radio, T(L"Next to the clock"), ID_VIT_CLOCK,
                   !g_vitalsFarLeft && !g_vitalsBeforeApps, !en);
            return true;
        }

        case ID_POPUP_STRIP_ORDER: {
            out.title = T(L"Strip order");
            const bool en = g_wantWidget && !SplitStrips() && AnyReading();
            addOpt(panel::OptionKind::Radio, T(L"Batteries first"), ID_BATTERIES_FIRST, !g_vitalsFirst, !en);
            addOpt(panel::OptionKind::Radio, T(L"System first"), ID_VITALS_FIRST, g_vitalsFirst, !en);
            return true;
        }

        case ID_POPUP_TASKBAR_POS: {
            out.title = T(L"Distance from notification area");
            const int current = LoadTaskbarOffset();
            if (g_wantWidget) {
                out.input.present = true;
                out.input.label = T(L"Custom offset (px)");
                out.input.initial = std::to_wstring(current);
                out.input.submitLabel = T(L"Apply");
                out.input.maxChars = 6;
                out.input.submitTag = kInputTagOffset;
            }
            for (UINT i = 0; i < ARRAYSIZE(POSITION_OFFSETS); ++i) {
                const int px = POSITION_OFFSETS[i];
                const std::wstring label = px
                    ? TF(L"{px} px from the notification area", { { L"px", std::to_wstring(px) } })
                    : T(L"Next to the notification area");
                addOpt(panel::OptionKind::Radio, label, ID_POSITION_FIRST + i, px == current, !g_wantWidget);
            }
            return true;
        }

        case ID_POPUP_VERTICAL_POS:
            out.title = T(L"Position on a vertical taskbar");
            addOpt(panel::OptionKind::Radio, T(L"Automatic (keeps clear of app icons)"), ID_PLACE_AUTO,
                   g_verticalPlace == widget::VerticalPlace::Auto);
            addOpt(panel::OptionKind::Radio, T(L"Top of the taskbar"), ID_PLACE_TOP,
                   g_verticalPlace == widget::VerticalPlace::Top);
            addOpt(panel::OptionKind::Radio, T(L"Above the notification area"), ID_PLACE_TRAY,
                   g_verticalPlace == widget::VerticalPlace::AboveTray);
            addOpt(panel::OptionKind::Radio, T(L"Bottom of the taskbar (moves the taskbar icons up, Windows 11)"),
                   ID_PLACE_BOTTOM, g_verticalPlace == widget::VerticalPlace::Bottom);
            return true;

        case ID_POPUP_MONITORS: {
            out.title = T(L"Show the widget on");
            g_panelModel.monitors = widget::OtherMonitors();
            if (g_panelModel.monitors.size() > 31) g_panelModel.monitors.resize(31);
            const bool en = g_wantWidget;
            bool found = (g_widgetMonitor == L"all" || g_widgetMonitor == L"main");
            std::vector<std::wstring> ids;
            for (const auto& mo : g_panelModel.monitors) ids.push_back(mo.id);
            const int chosen = found ? -1 : widget::FindMonitor(ids, g_widgetMonitor);
            addOpt(panel::OptionKind::Radio, T(L"All monitors"), ID_MONITOR_ALL, g_widgetMonitor == L"all", !en);
            addOpt(panel::OptionKind::Radio, T(L"Main monitor only"), ID_MONITOR_MAIN, g_widgetMonitor == L"main", !en);
            for (UINT i = 0; i < g_panelModel.monitors.size(); ++i) {
                if (static_cast<int>(i) == chosen) found = true;
                addOpt(panel::OptionKind::Radio,
                       TF(L"{monitor} only", { { L"monitor", g_panelModel.monitors[i].label } }),
                       ID_MONITOR_FIRST + i, static_cast<int>(i) == chosen, !en);
            }
            if (!found) {
                addOpt(panel::OptionKind::Radio, T(L"Chosen monitor (not connected, shown on main)"), 0, true, true);
            }
            return true;
        }

        case ID_POPUP_LANG:
            out.title = T(L"Language");
            i18n::Init();
            g_panelModel.languages = i18n::Available();
            if (g_panelModel.languages.size() > 64) g_panelModel.languages.resize(64);
            addOpt(panel::OptionKind::Radio, T(L"Automatic (Windows language)"), ID_LANG_AUTO, i18n::Choice().empty());
            addOpt(panel::OptionKind::Separator, L"", 0);
            for (UINT i = 0; i < g_panelModel.languages.size(); ++i) {
                const bool sel = !i18n::Choice().empty() &&
                                 _wcsicmp(g_panelModel.languages[i].code.c_str(), i18n::Choice().c_str()) == 0;
                addOpt(panel::OptionKind::Radio, g_panelModel.languages[i].name, ID_LANG_FIRST + i, sel);
            }
            addOpt(panel::OptionKind::Separator, L"", 0);
            addOpt(panel::OptionKind::Action, T(L"Add your own language..."), ID_LANG_ADD, false, false, false, L"",
                   0xE774);
            return true;

        case ID_POPUP_TASKBAR_TEXT:
            out.title = T(L"Taskbar text color");
            addOpt(panel::OptionKind::Radio, T(L"Automatic (follows Windows)"), ID_TASKBAR_TEXT_AUTO, g_taskbarText == 0);
            addOpt(panel::OptionKind::Radio, T(L"White"), ID_TASKBAR_TEXT_WHITE, g_taskbarText == 1);
            addOpt(panel::OptionKind::Radio, T(L"Black"), ID_TASKBAR_TEXT_BLACK, g_taskbarText == 2);
            return true;

        case ID_POPUP_UI_THEME:
            out.title = T(L"Window theme");
            addOpt(panel::OptionKind::Radio, T(L"Glass Dark"), ID_UI_THEME_GLASS_DARK,
                   g_uiTheme == fluent::ThemePreset::GlassDark, false, false, T(L"Deep obsidian frosted glass"));
            addOpt(panel::OptionKind::Radio, T(L"Fluent Acrylic (Dark)"), ID_UI_THEME_FLUENT_DARK,
                   g_uiTheme == fluent::ThemePreset::FluentDark, false, false,
                   T(L"Classic neutral Windows 11 translucent dark"));
            addOpt(panel::OptionKind::Radio, T(L"Fluent Acrylic (Light)"), ID_UI_THEME_FLUENT_LIGHT,
                   g_uiTheme == fluent::ThemePreset::FluentLight, false, false,
                   T(L"Classic neutral Windows 11 translucent light"));
            addOpt(panel::OptionKind::Radio, T(L"Fluent Acrylic (System)"), ID_UI_THEME_FLUENT_SYSTEM,
                   g_uiTheme == fluent::ThemePreset::FluentSystem, false, false,
                   T(L"Follows Windows dark or light mode"));
            return true;

        case ID_POPUP_TASKBAR_PRESET: {
            out.title = T(L"Taskbar preset");
            const int cur = ActiveTaskbarPreset();
            addOpt(panel::OptionKind::Radio, T(L"Minimal"), ID_PRESET_MINIMAL, cur == 0, false, false,
                   T(L"Battery icons only, clean single-row strip"));
            addOpt(panel::OptionKind::Radio, T(L"Compact"), ID_PRESET_COMPACT, cur == 1, false, false,
                   T(L"2-row layout with CPU, RAM, and colors"));
            addOpt(panel::OptionKind::Radio, T(L"Gamer"), ID_PRESET_GAMER, cur == 2, false, false,
                   T(L"2-row layout with CPU, RAM, GPU, temps, and in-game alerts"));
            return true;
        }

        case ID_POPUP_QUIET_HOURS:
            out.title = T(L"Quiet hours");
            out.subtitle = T(L"Silence alert sounds and desktop notifications while active");
            addOpt(panel::OptionKind::Radio, T(L"Off"), ID_QUIET_HOURS_OFF,
                   g_quietHours == quiet_hours::Mode::Off);
            addOpt(panel::OptionKind::Separator, L"", 0);
            addOpt(panel::OptionKind::Radio, L"22:00 \u2013 08:00", ID_QUIET_HOURS_22_08,
                   g_quietHours == quiet_hours::Mode::Night22To08);
            addOpt(panel::OptionKind::Radio, L"23:00 \u2013 07:00", ID_QUIET_HOURS_23_07,
                   g_quietHours == quiet_hours::Mode::Night23To07);
            addOpt(panel::OptionKind::Radio, L"00:00 \u2013 08:00", ID_QUIET_HOURS_00_08,
                   g_quietHours == quiet_hours::Mode::Night00To08);
            addOpt(panel::OptionKind::Radio, T(L"During full-screen apps"), ID_QUIET_HOURS_FULLSCREEN,
                   g_quietHours == quiet_hours::Mode::FullscreenOnly);
            return true;

        case ID_POPUP_HEADSET_MIC:
        case ID_POPUP_SECONDARY_MIC: {
            const bool isHeadset = (popupId == ID_POPUP_HEADSET_MIC);
            out.title = isHeadset ? T(L"Headset microphone") : T(L"Secondary microphone");
            out.subtitle = isHeadset
                ? T(L"Used when your headset is turned on and connected")
                : T(L"Used when your headset is turned off or disconnected");
            g_panelModel.mics = mic_switch::ListCaptureDevices();
            if (g_panelModel.mics.size() > 32) g_panelModel.mics.resize(32);
            const std::wstring& curId = isHeadset ? g_headsetMicId : g_secondaryMicId;
            const std::wstring& curName = isHeadset ? g_headsetMicName : g_secondaryMicName;
            const UINT clearId = isHeadset ? ID_HEADSET_MIC_CLEAR : ID_SECONDARY_MIC_CLEAR;
            const UINT baseId = isHeadset ? ID_HEADSET_MIC_FIRST : ID_SECONDARY_MIC_FIRST;
            addOpt(panel::OptionKind::Radio, T(L"Not set"), clearId, curId.empty());
            if (!g_panelModel.mics.empty()) addOpt(panel::OptionKind::Separator, L"", 0);
            bool found = curId.empty();
            for (UINT i = 0; i < g_panelModel.mics.size(); ++i) {
                const auto& m = g_panelModel.mics[i];
                const bool sel = (m.id == curId);
                if (sel) found = true;
                addOpt(panel::OptionKind::Radio, m.name, baseId + i, sel, false, false,
                       m.active ? L"" : T(L"Currently disconnected"));
            }
            if (!found) {
                addOpt(panel::OptionKind::Radio,
                       curName.empty() ? curId : curName,
                       0, true, true, false, T(L"Currently disconnected"));
            }
            return true;
        }

        case ID_POPUP_DEFAULT_PLAYBACK: {
            out.title = T(L"Default playback device");
            out.subtitle = T(L"Preferred audio output switched to when pressing the shortcut");
            g_panelModel.playbacks = mic_switch::ListPlaybackDevices();
            if (g_panelModel.playbacks.size() > 32) g_panelModel.playbacks.resize(32);
            addOpt(panel::OptionKind::Radio, T(L"Not set"), ID_DEFAULT_PLAYBACK_CLEAR, g_defaultPlaybackId.empty());
            if (!g_panelModel.playbacks.empty()) addOpt(panel::OptionKind::Separator, L"", 0);
            bool found = g_defaultPlaybackId.empty();
            for (UINT i = 0; i < g_panelModel.playbacks.size(); ++i) {
                const auto& p = g_panelModel.playbacks[i];
                const bool sel = (p.id == g_defaultPlaybackId);
                if (sel) found = true;
                addOpt(panel::OptionKind::Radio, p.name, ID_DEFAULT_PLAYBACK_FIRST + i, sel, false, false,
                       p.active ? L"" : T(L"Currently disconnected"));
            }
            if (!found) {
                addOpt(panel::OptionKind::Radio,
                       g_defaultPlaybackName.empty() ? g_defaultPlaybackId : g_defaultPlaybackName,
                       0, true, true, false, T(L"Currently disconnected"));
            }
            return true;
        }

        case ID_POPUP_PLAYBACK_CYCLE:
        case ID_POPUP_MIC_CYCLE: {
            const bool playback = (popupId == ID_POPUP_PLAYBACK_CYCLE);
            out.title = playback ? T(L"Other playback devices") : T(L"Microphones to switch between");
            out.subtitle = playback
                ? T(L"The shortcut moves from the default playback device through the ones you turn on here, skipping disconnected ones")
                : T(L"The shortcut moves through the microphones you turn on here, skipping disconnected ones");
            auto& devices = playback ? g_panelModel.playbacks : g_panelModel.mics;
            devices = playback ? mic_switch::ListPlaybackDevices() : mic_switch::ListCaptureDevices();
            if (devices.size() > 32) devices.resize(32);
            const size_t listed = devices.size();
            const auto& cycle = playback ? g_playbackCycle : g_micCycle;
            // Devices Windows no longer lists stay here, so they can still be turned off.
            for (const auto& id : cycle) {
                if (devices.size() >= 32) break;
                if (std::none_of(devices.begin(), devices.end(), [&](const auto& d) { return d.id == id; }))
                    devices.push_back({ id, T(L"Device no longer available"), false });
            }
            const UINT base = playback ? ID_PLAYBACK_CYCLE_FIRST : ID_MIC_CYCLE_FIRST;
            for (UINT i = 0; i < devices.size(); ++i) {
                const auto& d = devices[i];
                if (playback && d.id == g_defaultPlaybackId) continue;
                const bool on = std::find(cycle.begin(), cycle.end(), d.id) != cycle.end();
                addOpt(panel::OptionKind::Toggle, d.name, base + i, on, false, false,
                       (d.active || i >= listed) ? L"" : T(L"Currently disconnected"));
            }
            return true;
        }

        case ID_POPUP_PLAYBACK_HOTKEY:
        case ID_POPUP_MIC_HOTKEY: {
            const bool playback = (popupId == ID_POPUP_PLAYBACK_HOTKEY);
            const int code = playback ? g_playbackHotkey : g_micHotkey;
            out.title = playback ? T(L"Playback shortcut") : T(L"Microphone shortcut");
            out.subtitle = playback ? T(L"Global keyboard shortcut that switches the audio output")
                                    : T(L"Global keyboard shortcut that switches the microphone");
            addOpt(panel::OptionKind::Radio, T(L"Off"), playback ? ID_PLAYBACK_HOTKEY_OFF : ID_MIC_HOTKEY_OFF, code == 0);
            if (code) addOpt(panel::OptionKind::Radio, PlaybackHotkeyLabel(code), 0, true);
            addOpt(panel::OptionKind::Separator, L"", 0);
            addOpt(panel::OptionKind::Action, T(L"Set shortcut..."), playback ? ID_PLAYBACK_HOTKEY_SET : ID_MIC_HOTKEY_SET,
                   false, false, false, L"", 0xE765);
            return true;
        }

        default:
            return false;
    }
}

bool PanelSubmitInput(UINT popupId, UINT submitTag, const std::wstring& value, std::wstring& errorOut) {
    errorOut.clear();
    if (submitTag == kInputTagRename) {
        if (popupId < ID_DEVICE_FIRST || popupId >= ID_DEVICE_FIRST + g_panelModel.keys.size() * DEV_STRIDE)
            return false;
        const UINT rel = popupId - ID_DEVICE_FIRST;
        if ((rel % DEV_STRIDE) != DEV_MORE_POPUP) return false;
        const size_t idx = rel / DEV_STRIDE;
        if (idx >= g_panelModel.keys.size()) return false;
        const std::wstring key = g_panelModel.keys[idx];
        auto it = g_entries.find(key);
        if (it == g_entries.end()) return false;
        const std::wstring chosen = aliases::Trim(value);
        if (!aliases::ValidName(chosen)) {
            errorOut = T(L"Enter a name (1-64 characters).");
            return false;
        }
        const std::wstring originalName = it->second.st.name;
        if (chosen == originalName) g_aliases.erase(key);
        else if (g_aliases.count(key) || g_aliases.size() < aliases::kMaxAliases) g_aliases[key] = chosen;
        else {
            errorOut = T(L"Enter a name (1-64 characters).");
            return false;
        }
        SaveAliases();
        it = g_entries.find(key);
        if (it != g_entries.end()) ApplyEntry(it->second);
        UpdateWidget();
        if (dashboard::IsOpen()) PushDashboardDevices();
        dashboard::RefreshSettings();
        return true;
    }
    if (submitTag == kInputTagOffset) {
        int px = 0;
        if (!ParseOffsetText(value, px)) {
            errorOut = TF(L"Enter a whole number from {min} to {max}.",
                          { { L"min", std::to_wstring(kMinTaskbarOffset) },
                            { L"max", std::to_wstring(kMaxTaskbarOffset) } });
            return false;
        }
        SetTaskbarOffset(px);
        dashboard::RefreshSettings();
        return true;
    }
    return false;
}

void PanelRun(UINT cmd) { RunCommand(cmd, g_panelModel); }

bool PanelLight() { return g_lightTaskbar; }

fluent::ThemePreset PanelUiTheme() { return g_uiTheme; }

void HubBuildPreview(dashboard::PreviewState& out) { out = BuildPreviewState(); }

void HubRefreshNow() {
    SetEvent(g_refreshEvt);
    TickSystemReadings(true);
    PushDashboardDevices();
    dashboard::UpdateVitals(BuildDashboardVitals());
}

void OpenControlCenter(int tab) {
    quick_menu::Close();
    dashboard::Show(g_hwnd, tab);
    PushDashboardDevices();
    TickSystemReadings(true);
    dashboard::UpdateVitals(BuildDashboardVitals());
}

void OpenQuickMenu() {
    POINT pt{};
    GetCursorPos(&pt);
    const auto st = netmon::GetSpeedTest();
    const bool running = (st.state == netmon::TestState::Running);
    std::vector<quick_menu::Item> items;
    items.push_back({ T(L"Open Control Center"), L"", 0xE8A7, vector_icons::VectorIcon::None, ID_DASHBOARD, false, false, false });
    items.push_back({ L"", L"", 0, vector_icons::VectorIcon::None, 0, true, false, false });
    items.push_back({ T(L"Refresh now"), L"", 0xE72C, vector_icons::VectorIcon::None, ID_REFRESH, false, false, false });
    items.push_back({ T(L"Run speed test"), running ? T(L"Testing...") : L"", 0xEC4A, vector_icons::VectorIcon::None,
                      ID_RUN_SPEED_TEST, false, running, false });
    const bool cleaning = ram_purge::Running();
    items.push_back({ T(L"Clean RAM"), cleaning ? T(L"Cleaning...") : L"", 0xE964, vector_icons::VectorIcon::None,
                      ID_CLEAN_RAM, false, cleaning, false });
    items.push_back({ L"", L"", 0, vector_icons::VectorIcon::None, 0, true, false, false });
    items.push_back({ T(L"Exit"), L"", 0xE711, vector_icons::VectorIcon::None, ID_EXIT, false, false, true });
    quick_menu::Show(g_inst, pt, g_lightTaskbar, items, PanelRun, g_uiTheme);
}

void ShowMenu() { OpenQuickMenu(); }

void OpenSettings() { OpenControlCenter(-1); }

void InitHubHost() {
    dashboard::HubHost host;
    host.buildSettings = PanelBuild;
    host.buildSubpage = PanelBuildSubpage;
    host.runCommand = PanelRun;
    host.submitInput = PanelSubmitInput;
    host.buildPreview = HubBuildPreview;
    host.speedTest = StartNetSpeedTest;
    host.cleanRam = StartRamClean;
    host.refreshNow = HubRefreshNow;
    host.light = PanelLight;
    host.uiTheme = PanelUiTheme;
    dashboard::SetHost(host);
}

}  // namespace app
