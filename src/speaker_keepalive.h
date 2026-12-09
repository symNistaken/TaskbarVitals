#pragma once
// Keeps chosen Bluetooth speakers awake by playing an inaudible signal to them.
//
// Some speakers (seen on the Mikado MD-W10 alarm-clock speaker) beep every 15-20 minutes while they are
// connected over Bluetooth but nothing plays. An open stream with a +/-1 LSB dither (about -90 dBFS) stops
// the beep: the speaker sees an audio stream, the user hears nothing. Pure digital silence was not tried
// and may be dropped by the Bluetooth codec, so the dither is kept.
//
// The dither stays below audio_activity's peak threshold, so it does not count as sound playing and the
// away and headset sleep rules keep working. An open render stream keeps Windows from idle sleep, so the
// stream is closed while nobody uses the PC.
//
// The decision helpers are plain C++ so they can be tested without Windows.
#include <set>
#include <string>

namespace speaker_keepalive {

// Close the stream after this long without keyboard or mouse input, so the PC can go to sleep.
// Same as refresh_policy::kAwayAfterMs.
constexpr unsigned long kPauseAfterIdleMs = 10UL * 60 * 1000;

// Peak of the dither: one 16-bit step. Must stay below audio_activity's 0.0001 "sound" threshold.
constexpr float kDitherPeak = 1.0f / 32768.0f;

// Only Bluetooth devices, whose key is "bt:{container GUID}", can be matched to an audio endpoint.
inline bool Eligible(const std::wstring& key) {
    return key.size() > 5 && key.compare(0, 4, L"bt:{") == 0 && key.back() == L'}';
}

// "bt:{8E74...}" -> "{8E74...}" in upper case, the form an endpoint's container ID is compared in; empty when
// the key is not eligible.
inline std::wstring ContainerFromKey(const std::wstring& key) {
    if (!Eligible(key)) return L"";
    std::wstring guid = key.substr(3);
    for (auto& ch : guid)
        if (ch >= L'a' && ch <= L'z') ch = static_cast<wchar_t>(ch - L'a' + L'A');
    return guid;
}

// PKEY_AudioEndpoint_FormFactor values of the endpoints that carry music. A Bluetooth speaker also has a
// Hands-Free endpoint (Headset = 5); a stream on it would open a call link, so it is never used.
inline bool IsMusicFormFactor(unsigned long formFactor) {
    constexpr unsigned long kSpeakers = 1, kHeadphones = 3;
    return formFactor == kSpeakers || formFactor == kHeadphones;
}

// Whether the streams should be open now.
inline bool ShouldRun(bool anyTarget, unsigned long inputIdleMs) {
    return anyTarget && inputIdleMs < kPauseAfterIdleMs;
}

// Windows only. Starts the worker thread once; later calls only replace the targets.
// containers: upper-case container GUIDs from ContainerFromKey. An empty set closes every stream.
void SetTargets(const std::set<std::wstring>& containers);
// Closes the streams and ends the worker thread.
void Shutdown();

}  // namespace speaker_keepalive
