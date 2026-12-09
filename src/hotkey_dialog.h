#pragma once
#include <windows.h>

// Native, modal Win32 dialog that records a keyboard shortcut with the system hotkey control.
// title is the window caption; current and result are audio_shortcuts packed codes. Returns false if the user cancels.
bool PromptHotkey(HWND owner, const wchar_t* title, int current, int& result);
