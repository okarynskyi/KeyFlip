#include "clipboard.h"

#include <cstring>
#include <vector>

namespace {

bool OpenClipboardWithRetry() {
    for (int i = 0; i < 12; ++i) {
        if (OpenClipboard(nullptr)) return true;
        Sleep(10);
    }
    return false;
}

bool ReadClipboardUnicode(std::wstring& outText) {
    outText.clear();
    if (!IsClipboardFormatAvailable(CF_UNICODETEXT)) return false;
    if (!OpenClipboardWithRetry()) return false;

    bool ok = false;
    HANDLE hData = GetClipboardData(CF_UNICODETEXT);
    if (hData) {
        const wchar_t* ptr = static_cast<const wchar_t*>(GlobalLock(hData));
        if (ptr) {
            outText = ptr;
            GlobalUnlock(hData);
            ok = true;
        }
    }
    CloseClipboard();
    return ok;
}

bool WriteClipboardUnicode(const std::wstring& text) {
    if (!OpenClipboardWithRetry()) return false;
    EmptyClipboard();

    size_t bytes = (text.size() + 1) * sizeof(wchar_t);
    HGLOBAL hMem = GlobalAlloc(GMEM_MOVEABLE, bytes);
    if (!hMem) {
        CloseClipboard();
        return false;
    }

    void* ptr = GlobalLock(hMem);
    if (ptr) {
        std::memcpy(ptr, text.c_str(), bytes);
        GlobalUnlock(hMem);
        SetClipboardData(CF_UNICODETEXT, hMem);
    } else {
        GlobalFree(hMem);
    }

    CloseClipboard();
    return true;
}

INPUT MakeKeyInput(WORD vk, bool keyUp) {
    INPUT in = {};
    in.type = INPUT_KEYBOARD;
    in.ki.wVk = vk;
    in.ki.wScan = static_cast<WORD>(MapVirtualKeyW(vk, MAPVK_VK_TO_VSC));
    in.ki.dwFlags = keyUp ? KEYEVENTF_KEYUP : 0;
    return in;
}

void SendCtrlKey(WORD vk) {
    INPUT inputs[4] = {
        MakeKeyInput(VK_CONTROL, false),
        MakeKeyInput(vk, false),
        MakeKeyInput(vk, true),
        MakeKeyInput(VK_CONTROL, true)
    };
    SendInput(4, inputs, sizeof(INPUT));
}

void ReleaseAllModifiersSynthetically(UINT hotkeyVk) {
    std::vector<INPUT> ups;
    auto pushIfDown = [&](WORD vk) {
        if (GetAsyncKeyState(vk) & 0x8000) {
            ups.push_back(MakeKeyInput(vk, true));
        }
    };

    pushIfDown(static_cast<WORD>(hotkeyVk));
    pushIfDown(VK_LMENU);
    pushIfDown(VK_RMENU);
    pushIfDown(VK_LSHIFT);
    pushIfDown(VK_RSHIFT);
    pushIfDown(VK_LWIN);
    pushIfDown(VK_RWIN);
    pushIfDown(VK_LCONTROL);
    pushIfDown(VK_RCONTROL);

    if (!ups.empty()) {
        SendInput(static_cast<UINT>(ups.size()), ups.data(), sizeof(INPUT));
        Sleep(15);
    }
}

} // namespace

void WaitForModifiersRelease(UINT hotkeyModifiers, UINT hotkeyVk) {
    // Wait up to 280 ms for the user to lift fingers off hotkey keys
    for (int i = 0; i < 28; ++i) {
        bool stillDown = (GetAsyncKeyState(static_cast<int>(hotkeyVk)) & 0x8000) != 0;
        if (hotkeyModifiers & MOD_ALT) {
            stillDown |= (GetAsyncKeyState(VK_MENU) & 0x8000) != 0;
        }
        if (hotkeyModifiers & MOD_SHIFT) {
            stillDown |= (GetAsyncKeyState(VK_SHIFT) & 0x8000) != 0;
        }
        if (hotkeyModifiers & MOD_WIN) {
            stillDown |= ((GetAsyncKeyState(VK_LWIN) & 0x8000) != 0) ||
                         ((GetAsyncKeyState(VK_RWIN) & 0x8000) != 0);
        }
        if (hotkeyModifiers & MOD_CONTROL) {
            stillDown |= (GetAsyncKeyState(VK_CONTROL) & 0x8000) != 0;
        }
        if (!stillDown) break;
        Sleep(10);
    }

    // Ensure no modifier remains logically pressed before Ctrl+C / Ctrl+V
    ReleaseAllModifiersSynthetically(hotkeyVk);
}

bool CaptureSelectedText(std::wstring& outText, std::wstring& outSavedClipboard, bool& outHadClipboardText) {
    outText.clear();
    outHadClipboardText = ReadClipboardUnicode(outSavedClipboard);

    DWORD seqBefore = GetClipboardSequenceNumber();
    SendCtrlKey('C');

    // Poll clipboard sequence number for up to 220 ms
    bool changed = false;
    for (int i = 0; i < 22; ++i) {
        Sleep(10);
        if (GetClipboardSequenceNumber() != seqBefore) {
            changed = true;
            break;
        }
    }

    if (!changed) {
        return false;
    }

    return ReadClipboardUnicode(outText) && !outText.empty();
}

void PasteTextAndRestoreClipboard(const std::wstring& text, const std::wstring& savedClipboard, bool hadClipboardText) {
    if (!WriteClipboardUnicode(text)) return;
    Sleep(20);

    SendCtrlKey('V');

    // Give the target application time to consume clipboard data before restoring
    Sleep(140);
    if (hadClipboardText) {
        WriteClipboardUnicode(savedClipboard);
    }
}
