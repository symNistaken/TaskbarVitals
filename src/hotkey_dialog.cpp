#include "hotkey_dialog.h"

#include <commctrl.h>

#include <algorithm>

#include "audio_shortcuts.h"
#include "i18n.h"

// Same shape as the taskbar offset dialog: one label, the system hotkey control, Save and Cancel.
namespace {
constexpr wchar_t kWindowClass[] = L"WirelessBatteryHotkeyDialog";

struct HotkeyState {
    int initial = 0;
    int result = 0;
    HWND control = nullptr;
    bool accepted = false;
};

HotkeyState* State(HWND hwnd) {
    return reinterpret_cast<HotkeyState*>(GetWindowLongPtrW(hwnd, GWLP_USERDATA));
}

void SetControlFont(HWND control) {
    if (control) SendMessageW(control, WM_SETFONT, (WPARAM)GetStockObject(DEFAULT_GUI_FONT), TRUE);
}

// The hotkey control's HOTKEYF_* flags and RegisterHotKey's MOD_* flags order Shift and Alt differently.
unsigned ModsFromControl(BYTE flags) {
    unsigned mods = 0;
    if (flags & HOTKEYF_SHIFT) mods |= audio_shortcuts::kModShift;
    if (flags & HOTKEYF_CONTROL) mods |= audio_shortcuts::kModCtrl;
    if (flags & HOTKEYF_ALT) mods |= audio_shortcuts::kModAlt;
    return mods;
}

BYTE ControlFromMods(unsigned mods) {
    BYTE flags = 0;
    if (mods & audio_shortcuts::kModShift) flags |= HOTKEYF_SHIFT;
    if (mods & audio_shortcuts::kModCtrl) flags |= HOTKEYF_CONTROL;
    if (mods & audio_shortcuts::kModAlt) flags |= HOTKEYF_ALT;
    return flags;
}

LRESULT CALLBACK HotkeyProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    if (msg == WM_NCCREATE) {
        auto* create = reinterpret_cast<CREATESTRUCTW*>(lp);
        SetWindowLongPtrW(hwnd, GWLP_USERDATA, (LONG_PTR)create->lpCreateParams);
        return TRUE;
    }
    HotkeyState* state = State(hwnd);
    if (!state) return DefWindowProcW(hwnd, msg, wp, lp);

    switch (msg) {
        case WM_CREATE: {
            HINSTANCE inst = GetModuleHandleW(nullptr);
            const int dpi = GetDpiForWindow(hwnd);
            auto scale = [dpi](int v) { return MulDiv(v, dpi, 96); };
            HWND label = CreateWindowExW(0, L"STATIC", T(L"Press the keys you want to use:"),
                                         WS_CHILD | WS_VISIBLE, scale(16), scale(18), scale(382), scale(22),
                                         hwnd, nullptr, inst, nullptr);
            state->control = CreateWindowExW(0, HOTKEY_CLASSW, L"", WS_CHILD | WS_VISIBLE | WS_TABSTOP | WS_BORDER,
                                             scale(16), scale(45), scale(382), scale(25),
                                             hwnd, (HMENU)(INT_PTR)100, inst, nullptr);
            HWND save = CreateWindowExW(0, L"BUTTON", T(L"Save"),
                                        WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_DEFPUSHBUTTON,
                                        scale(220), scale(85), scale(85), scale(29),
                                        hwnd, (HMENU)(INT_PTR)IDOK, inst, nullptr);
            HWND cancel = CreateWindowExW(0, L"BUTTON", T(L"Cancel"),
                                          WS_CHILD | WS_VISIBLE | WS_TABSTOP,
                                          scale(313), scale(85), scale(85), scale(29),
                                          hwnd, (HMENU)(INT_PTR)IDCANCEL, inst, nullptr);
            SetControlFont(label);
            SetControlFont(state->control);
            SetControlFont(save);
            SetControlFont(cancel);
            if (state->initial) {
                const unsigned vk = audio_shortcuts::Vk(state->initial);
                const BYTE flags = ControlFromMods(audio_shortcuts::Mods(state->initial));
                SendMessageW(state->control, HKM_SETHOTKEY, MAKEWORD(vk, flags), 0);
            }
            SetFocus(state->control);
            return 0;
        }
        case WM_COMMAND:
            if (LOWORD(wp) == IDOK) {
                const WORD key = LOWORD(SendMessageW(state->control, HKM_GETHOTKEY, 0, 0));
                const unsigned vk = LOBYTE(key);
                const unsigned mods = ModsFromControl(HIBYTE(key));
                if (!audio_shortcuts::IsValid(mods, vk)) {
                    wchar_t title[128] = {};
                    GetWindowTextW(hwnd, title, ARRAYSIZE(title));
                    MessageBoxW(hwnd, T(L"Use Ctrl or Alt with a key, or a function key."), title, MB_OK | MB_ICONINFORMATION);
                    SetFocus(state->control);
                    return 0;
                }
                state->result = audio_shortcuts::Pack(mods, vk);
                state->accepted = true;
                DestroyWindow(hwnd);
                return 0;
            }
            if (LOWORD(wp) == IDCANCEL) { DestroyWindow(hwnd); return 0; }
            break;
        case WM_CLOSE: DestroyWindow(hwnd); return 0;
    }
    return DefWindowProcW(hwnd, msg, wp, lp);
}
}  // namespace

bool PromptHotkey(HWND owner, const wchar_t* title, int current, int& result) {
    INITCOMMONCONTROLSEX icc{ sizeof(icc), ICC_HOTKEY_CLASS };
    InitCommonControlsEx(&icc);
    HINSTANCE inst = GetModuleHandleW(nullptr);
    WNDCLASSEXW wc{ sizeof(wc) };
    wc.hInstance = inst;
    wc.lpfnWndProc = HotkeyProc;
    wc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
    wc.hbrBackground = (HBRUSH)(COLOR_BTNFACE + 1);
    wc.lpszClassName = kWindowClass;
    if (!RegisterClassExW(&wc) && GetLastError() != ERROR_CLASS_ALREADY_EXISTS) return false;

    const int dpi = owner ? GetDpiForWindow(owner) : 96;
    const int width = MulDiv(420, dpi, 96), height = MulDiv(157, dpi, 96);
    POINT p{};
    GetCursorPos(&p);
    HMONITOR monitor = MonitorFromPoint(p, MONITOR_DEFAULTTONEAREST);
    MONITORINFO mi{ sizeof(mi) };
    RECT area{};
    if (GetMonitorInfoW(monitor, &mi)) area = mi.rcWork;
    else SystemParametersInfoW(SPI_GETWORKAREA, 0, &area, 0);
    int x = std::max(area.left + ((area.right - area.left - width) / 2), area.left);
    int y = std::max(area.top + ((area.bottom - area.top - height) / 2), area.top);

    HotkeyState state;
    state.initial = current;
    HWND dialog = CreateWindowExW(WS_EX_DLGMODALFRAME | WS_EX_TOOLWINDOW, kWindowClass,
                                  title, WS_CAPTION | WS_SYSMENU | WS_POPUP,
                                  x, y, width, height, owner, nullptr, inst, &state);
    if (!dialog) return false;

    const bool ownerEnabled = owner && IsWindowEnabled(owner);
    if (ownerEnabled) EnableWindow(owner, FALSE);
    ShowWindow(dialog, SW_SHOW);
    UpdateWindow(dialog);
    SetForegroundWindow(dialog);
    MSG msg{};
    while (IsWindow(dialog)) {
        BOOL code = GetMessageW(&msg, nullptr, 0, 0);
        if (code <= 0) {
            if (code == 0) PostQuitMessage((int)msg.wParam);
            break;
        }
        if (!IsDialogMessageW(dialog, &msg)) {
            TranslateMessage(&msg);
            DispatchMessageW(&msg);
        }
    }
    if (IsWindow(dialog)) DestroyWindow(dialog);
    if (ownerEnabled) EnableWindow(owner, TRUE);
    if (state.accepted) result = state.result;
    return state.accepted;
}
