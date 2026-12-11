## What's New in Taskbar Vitals v2.3.1

A setting for taskbars whose text is drawn in a different color than Windows reports.

### New
- **Taskbar text color:** pick **Automatic**, **White** or **Black** in Settings → Appearance → Colors. Transparent taskbars and taskbar mods (such as TranslucentTB or Windhawk) can show white text while Windows still uses a light taskbar, so the widget, the system readings and the tray icons were drawn in black and were hard to read. Choose **White** there. Menus and windows still follow Windows.

### Verification & SmartScreen Note
- Official releases are unsigned open-source builds; if Windows Defender SmartScreen appears on first run, pick **More info → Run anyway** and compare your download against `SHA256SUMS.txt`.
- Installed auto-updates verify `SHA256SUMS.txt.sig` offline against the maintainer's ECDSA P-256 key (`src/update_public_key.h`).
