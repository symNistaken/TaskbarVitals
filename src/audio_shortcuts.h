#pragma once
// The playback-device shortcut: how a user-chosen key combination is stored, and which device a press
// switches to. Plain C++ so it can be tested without Windows.
#include <set>
#include <string>
#include <vector>

namespace audio_shortcuts {

// Modifier bits, the same values as RegisterHotKey's MOD_ALT, MOD_CONTROL, MOD_SHIFT and MOD_WIN.
constexpr unsigned kModAlt = 0x1, kModCtrl = 0x2, kModShift = 0x4, kModWin = 0x8;

// A shortcut is stored in one int, (modifiers << 8) | virtual-key; 0 = off. Version 2.2's settings stored
// 1..5 for five fixed shortcuts instead, which are still read.
inline int Pack(unsigned mods, unsigned vk) { return static_cast<int>(((mods & 0xFu) << 8) | (vk & 0xFFu)); }
inline unsigned Mods(int code) { return (static_cast<unsigned>(code) >> 8) & 0xFu; }
inline unsigned Vk(int code) { return static_cast<unsigned>(code) & 0xFFu; }

inline bool IsFunctionKey(unsigned vk) { return vk >= 0x70 && vk <= 0x87; }  // F1..F24

// A key that can be the main key of a shortcut: not a modifier on its own.
inline bool IsMainKey(unsigned vk) {
    if (vk == 0 || vk >= 0xFF) return false;
    if (vk >= 0x10 && vk <= 0x12) return false;  // Shift, Ctrl, Alt
    if (vk == 0x5B || vk == 0x5C) return false;  // Windows keys
    if (vk >= 0xA0 && vk <= 0xA5) return false;  // left/right Shift, Ctrl, Alt
    return true;
}

// Usable shortcut: a main key with Ctrl, Alt or Win, or a function key alone. Shift alone would steal
// ordinary typing (Shift+H is a capital H).
inline bool IsValid(unsigned mods, unsigned vk) {
    if (!IsMainKey(vk) || (mods & ~0xFu)) return false;
    return (mods & (kModCtrl | kModAlt | kModWin)) != 0 || IsFunctionKey(vk);
}

// The five shortcuts version 2.2 offered, as packed codes.
inline int FromLegacyPreset(int preset) {
    switch (preset) {
        case 1: return Pack(kModCtrl | kModAlt, 'H');
        case 2: return Pack(kModCtrl | kModAlt, 'P');
        case 3: return Pack(kModCtrl | kModAlt, 0x78);  // F9
        case 4: return Pack(kModCtrl | kModShift, 'H');
        case 5: return Pack(kModCtrl | kModShift, 0x78);
        default: return 0;
    }
}

// A stored or imported value as a packed code: legacy presets are converted, anything unusable is off (0).
inline int Normalize(int stored) {
    if (stored >= 1 && stored <= 5) return FromLegacyPreset(stored);
    if (stored > 0xFFF) return 0;
    return stored > 0 && IsValid(Mods(stored), Vk(stored)) ? stored : 0;
}

// Accepted on import: off, a legacy preset or a usable packed code.
inline bool IsStorable(int stored) { return stored == 0 || Normalize(stored) != 0; }

// Which device a shortcut press switches to: the next connected entry after the current device, wrapping
// around; from a device outside the list, the first connected entry. Empty when no other entry is connected.
// Endpoint IDs.
inline std::wstring NextInCycle(const std::wstring& current, const std::vector<std::wstring>& order,
                                const std::set<std::wstring>& connected) {
    const size_t n = order.size();
    size_t start = 0;
    for (size_t i = 0; i < n; ++i) {
        if (order[i] == current) {
            start = i + 1;
            break;
        }
    }
    for (size_t k = 0; k < n; ++k) {
        const std::wstring& cand = order[(start + k) % n];
        if (cand != current && connected.count(cand)) return cand;
    }
    return L"";
}

}  // namespace audio_shortcuts
