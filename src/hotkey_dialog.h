#pragma once
#include <windows.h>

// Native, modal Win32 dialog that records a keyboard shortcut with the system hotkey control.
// current and result are audio_shortcuts packed codes. Returns false if the user cancels.
bool PromptHotkey(HWND owner, int current, int& result);
