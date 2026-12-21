#pragma once

#include <windows.h>
#include <string>

// Opens a small native Windows dialog where the user simply presses the desired key combination.
// Returns true if the user clicked Save and a valid hotkey was recorded.
bool ShowHotkeyRecorderDialog(
    HWND ownerHwnd,
    UINT currentModifiers,
    UINT currentVk,
    const std::wstring& currentText,
    UINT& outModifiers,
    UINT& outVk,
    std::wstring& outText);
