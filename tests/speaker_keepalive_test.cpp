#include "../src/speaker_keepalive.h"

#include <cassert>
#include <cstdio>

using namespace speaker_keepalive;

int main() {
    // Only "bt:{GUID}" keys can be matched to an audio endpoint.
    assert(Eligible(L"bt:{8E7466AB-0BBA-54DB-A962-EE5BEF024322}"));
    assert(!Eligible(L"bt:BTHENUM\\DEV_001122334455"));
    assert(!Eligible(L"razer:mouse1"));
    assert(!Eligible(L"bt:{"));
    assert(!Eligible(L""));

    // The container is compared upper-case, as StringFromGUID2 writes it.
    assert(ContainerFromKey(L"bt:{8e7466ab-0bba-54db-a962-ee5bef024322}") == L"{8E7466AB-0BBA-54DB-A962-EE5BEF024322}");
    assert(ContainerFromKey(L"bt:{8E7466AB-0BBA-54DB-A962-EE5BEF024322}") == L"{8E7466AB-0BBA-54DB-A962-EE5BEF024322}");
    assert(ContainerFromKey(L"razer:mouse1").empty());

    // Music endpoints only: never the Hands-Free (Headset) one.
    assert(IsMusicFormFactor(1));   // Speakers
    assert(IsMusicFormFactor(3));   // Headphones
    assert(!IsMusicFormFactor(5));  // Headset (Hands-Free)
    assert(!IsMusicFormFactor(0xFFFFFFFFul));

    // Streams run only with a target and while someone uses the PC.
    assert(ShouldRun(true, 0));
    assert(ShouldRun(true, kPauseAfterIdleMs - 1));
    assert(!ShouldRun(true, kPauseAfterIdleMs));
    assert(!ShouldRun(false, 0));

    // The dither must not count as sound for audio_activity (peak > 0.0001).
    assert(kDitherPeak < 0.0001f);

    std::puts("speaker_keepalive_test OK");
    return 0;
}
