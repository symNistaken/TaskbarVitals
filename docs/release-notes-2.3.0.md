## What's New in Taskbar Vitals v2.3.0

Audio device switching with your own shortcuts, a fix for beeping Bluetooth speakers, and two headset fixes.

### New
- **Automatic microphone switching** (thanks to @CGhost1908): when your headset turns on, Windows switches the microphone to it, and back to a second microphone (such as a webcam or desk mic) when it turns off. Settings → General → Headset microphone.
- **Playback and microphone shortcuts:** record any key combination (Ctrl or Alt with a key, or a function key alone). The playback shortcut moves from your default playback device through the other devices you pick, skipping disconnected ones; the microphone shortcut does the same for microphones. Apps set to the Windows default device, such as Discord on "Default", follow along.
- **Show the new device when switching:** optional. Shows the name of the new playback device or microphone in a corner of the screen, like in-game alerts. Off by default.
- **Start with Windows by default:** the portable version now turns on "Start with Windows" the first time it runs, as Setup already did. Users who already have settings, or who unticked the box in Setup, keep their choice.
- **Keep speaker awake:** some Bluetooth speakers beep every few minutes while nothing plays. Turn this on in a speaker's device page and the app plays an inaudible sound to it, so it stays quiet. It pauses after 10 minutes without keyboard or mouse input, so the PC can still sleep.

### Fixes
- **Logitech G435:** the app no longer closes as soon as the headset's audio check starts.
- **Razer Barracuda X (2.4 GHz):** the headset can power itself off again. It is only asked for its battery while sound plays or it charges, so the checks no longer keep it awake and drain it.

### Verification & SmartScreen Note
- Official releases are unsigned open-source builds; if Windows Defender SmartScreen appears on first run, pick **More info → Run anyway** and compare your download against `SHA256SUMS.txt`.
- Installed auto-updates verify `SHA256SUMS.txt.sig` offline against the maintainer's ECDSA P-256 key (`src/update_public_key.h`).
