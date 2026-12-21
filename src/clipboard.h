#pragma once

#include <windows.h>
#include <string>

// Captures currently selected text via Ctrl+C without destroying the previous clipboard text.
// Returns true if new text was captured.
bool CaptureSelectedText(std::wstring& outText, std::wstring& outSavedClipboard, bool& outHadClipboardText);

// Pastes the given text via Ctrl+V and restores the previous clipboard content.
void PasteTextAndRestoreClipboard(const std::wstring& text, const std::wstring& savedClipboard, bool hadClipboardText);

// Waits briefly for hotkey modifier keys to be released before sending Ctrl+C/V.
void WaitForModifiersRelease(UINT hotkeyModifiers, UINT hotkeyVk);
