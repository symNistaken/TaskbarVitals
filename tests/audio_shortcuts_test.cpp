#include "../src/audio_shortcuts.h"

#include <cassert>
#include <cstdio>

using namespace audio_shortcuts;

int main() {
    const unsigned kF9 = 0x78;

    // Packing keeps modifiers and key apart.
    const int code = Pack(kModCtrl | kModAlt, 'K');
    assert(Mods(code) == (kModCtrl | kModAlt) && Vk(code) == 'K');

    // Usable shortcuts: a modifier other than Shift, or a function key alone.
    assert(IsValid(kModCtrl, 'K'));
    assert(IsValid(kModAlt, '1'));
    assert(IsValid(kModWin, 'K'));
    assert(IsValid(0, kF9));
    assert(IsValid(kModShift, kF9));
    assert(!IsValid(0, 'K'));          // plain letter would eat typing
    assert(!IsValid(kModShift, 'K'));  // capital K
    assert(!IsValid(kModCtrl, 0x11));  // Ctrl alone
    assert(!IsValid(kModCtrl, 0xA2));  // left Ctrl alone
    assert(!IsValid(kModCtrl, 0x5B));  // Windows key alone
    assert(!IsValid(kModCtrl, 0));

    // Version 2.2's five fixed shortcuts are read as the same combinations.
    assert(Normalize(1) == Pack(kModCtrl | kModAlt, 'H'));
    assert(Normalize(2) == Pack(kModCtrl | kModAlt, 'P'));
    assert(Normalize(3) == Pack(kModCtrl | kModAlt, kF9));
    assert(Normalize(4) == Pack(kModCtrl | kModShift, 'H'));
    assert(Normalize(5) == Pack(kModCtrl | kModShift, kF9));

    // Stored values: off, a packed code, or garbage that turns off.
    assert(Normalize(0) == 0);
    assert(Normalize(code) == code);
    assert(Normalize(Pack(0, 'K')) == 0);
    assert(Normalize(-7) == 0);
    assert(Normalize(0x12345) == 0);
    assert(IsStorable(0) && IsStorable(3) && IsStorable(code));
    assert(!IsStorable(Pack(kModShift, 'K')) && !IsStorable(-1));

    const std::set<std::wstring> all{ L"a", L"b", L"c" };
    // One device: switch to it, nothing to do when it already plays.
    assert(NextInCycle(L"x", { L"a" }, all) == L"a");
    assert(NextInCycle(L"a", { L"a" }, all).empty());
    // Two devices: back and forth, and from anything else to the first one.
    assert(NextInCycle(L"a", { L"a", L"b" }, all) == L"b");
    assert(NextInCycle(L"b", { L"a", L"b" }, all) == L"a");
    assert(NextInCycle(L"x", { L"a", L"b" }, all) == L"a");
    assert(NextInCycle(L"", { L"a", L"b" }, all) == L"a");
    // Three devices: in list order, wrapping around.
    assert(NextInCycle(L"a", { L"a", L"b", L"c" }, all) == L"b");
    assert(NextInCycle(L"b", { L"a", L"b", L"c" }, all) == L"c");
    assert(NextInCycle(L"c", { L"a", L"b", L"c" }, all) == L"a");
    // Disconnected devices are skipped.
    const std::set<std::wstring> noB{ L"a", L"c" };
    assert(NextInCycle(L"a", { L"a", L"b", L"c" }, noB) == L"c");
    assert(NextInCycle(L"c", { L"a", L"b", L"c" }, noB) == L"a");
    assert(NextInCycle(L"b", { L"a", L"b", L"c" }, noB) == L"c");
    assert(NextInCycle(L"a", { L"a", L"b" }, noB).empty());
    assert(NextInCycle(L"x", { L"a", L"b" }, {}).empty());
    assert(NextInCycle(L"x", {}, all).empty());
    // The same device twice behaves like once.
    assert(NextInCycle(L"a", { L"a", L"a" }, all).empty());

    std::puts("audio_shortcuts_test OK");
    return 0;
}
