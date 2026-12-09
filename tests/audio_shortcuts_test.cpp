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

    // One device: always switch to it.
    assert(PickTarget(L"a", L"a", L"") == L"a");
    assert(PickTarget(L"x", L"a", L"") == L"a");
    // Two devices: from the default one to the second, from anything else back to the default one.
    assert(PickTarget(L"a", L"a", L"b") == L"b");
    assert(PickTarget(L"b", L"a", L"b") == L"a");
    assert(PickTarget(L"x", L"a", L"b") == L"a");
    assert(PickTarget(L"", L"a", L"b") == L"a");
    // The same device twice behaves like one.
    assert(PickTarget(L"a", L"a", L"a") == L"a");

    std::puts("audio_shortcuts_test OK");
    return 0;
}
