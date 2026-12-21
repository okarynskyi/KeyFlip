#include "hotkey_dialog.h"
#include "config.h"

#include <string>

namespace {

constexpr const wchar_t* DIALOG_CLASS = L"KeyFlipHotkeyDialogClass";
constexpr int IDC_BTN_SAVE   = 2001;
constexpr int IDC_BTN_CANCEL = 2002;
constexpr int IDC_STATIC_BOX = 2003;

struct DialogState {
    HWND hwnd = nullptr;
    HWND hwndBox = nullptr;
    HWND hwndSave = nullptr;
    HHOOK kbHook = nullptr;

    UINT recordedMods = 0;
    UINT recordedVk = 0;
    std::wstring recordedText;
    bool hasValidNew = false;

    bool accepted = false;
    bool done = false;
};

DialogState* g_dlg = nullptr;

bool IsModifierVk(UINT vk) {
    return vk == VK_CONTROL || vk == VK_LCONTROL || vk == VK_RCONTROL ||
           vk == VK_MENU || vk == VK_LMENU || vk == VK_RMENU ||
           vk == VK_SHIFT || vk == VK_LSHIFT || vk == VK_RSHIFT ||
           vk == VK_LWIN || vk == VK_RWIN;
}

UINT GetCurrentModifiers() {
    UINT mods = 0;
    if (GetAsyncKeyState(VK_CONTROL) & 0x8000) mods |= MOD_CONTROL;
    if (GetAsyncKeyState(VK_MENU) & 0x8000)    mods |= MOD_ALT;
    if (GetAsyncKeyState(VK_SHIFT) & 0x8000)   mods |= MOD_SHIFT;
    if ((GetAsyncKeyState(VK_LWIN) & 0x8000) || (GetAsyncKeyState(VK_RWIN) & 0x8000)) {
        mods |= MOD_WIN;
    }
    return mods;
}

std::wstring FormatModifiersPreview(UINT mods) {
    std::wstring s;
    if (mods & MOD_CONTROL) s += L"Ctrl+";
    if (mods & MOD_ALT)     s += L"Alt+";
    if (mods & MOD_SHIFT)   s += L"Shift+";
    if (mods & MOD_WIN)     s += L"Win+";
    if (!s.empty()) s += L"...";
    return s;
}

LRESULT CALLBACK RecorderKeyboardHook(int nCode, WPARAM wParam, LPARAM lParam) {
    if (nCode == HC_ACTION && g_dlg && g_dlg->hwnd && GetForegroundWindow() == g_dlg->hwnd) {
        const auto* kb = reinterpret_cast<const KBDLLHOOKSTRUCT*>(lParam);
        bool isKeyDown = (wParam == WM_KEYDOWN || wParam == WM_SYSKEYDOWN);
        bool isKeyUp   = (wParam == WM_KEYUP || wParam == WM_SYSKEYUP);
        UINT vk = kb->vkCode;

        if (isKeyDown) {
            UINT mods = GetCurrentModifiers();
            if (IsModifierVk(vk)) {
                // Include the modifier currently being pressed
                if (vk == VK_CONTROL || vk == VK_LCONTROL || vk == VK_RCONTROL) mods |= MOD_CONTROL;
                if (vk == VK_MENU || vk == VK_LMENU || vk == VK_RMENU)          mods |= MOD_ALT;
                if (vk == VK_SHIFT || vk == VK_LSHIFT || vk == VK_RSHIFT)       mods |= MOD_SHIFT;
                if (vk == VK_LWIN || vk == VK_RWIN)                             mods |= MOD_WIN;

                std::wstring preview = FormatModifiersPreview(mods);
                if (!preview.empty()) {
                    SetWindowTextW(g_dlg->hwndBox, preview.c_str());
                }
                return CallNextHookEx(g_dlg->kbHook, nCode, wParam, lParam);
            }

            // Plain Escape cancels the dialog
            if (vk == VK_ESCAPE && mods == 0) {
                PostMessageW(g_dlg->hwnd, WM_COMMAND, IDC_BTN_CANCEL, 0);
                return 1;
            }

            std::wstring keyName = VkToKeyName(vk);
            if (!keyName.empty()) {
                // Require at least one modifier for regular letter/digit/space keys
                bool isSpecialStandalone = (vk == VK_PAUSE || (vk >= VK_F1 && vk <= VK_F24) || vk == VK_INSERT);
                if (mods != 0 || isSpecialStandalone) {
                    g_dlg->recordedMods = mods;
                    g_dlg->recordedVk = vk;
                    g_dlg->recordedText = FormatHotkeyString(mods, vk);
                    g_dlg->hasValidNew = true;

                    SetWindowTextW(g_dlg->hwndBox, g_dlg->recordedText.c_str());
                    EnableWindow(g_dlg->hwndSave, TRUE);
                } else {
                    SetWindowTextW(g_dlg->hwndBox, L"Додайте Ctrl, Alt або Shift");
                }
            }
            // Swallow key so Alt/Space/Tab don't trigger buttons or system menu
            return 1;
        } else if (isKeyUp && IsModifierVk(vk)) {
            if (!g_dlg->hasValidNew && !g_dlg->recordedText.empty()) {
                SetWindowTextW(g_dlg->hwndBox, g_dlg->recordedText.c_str());
            }
        }
    }
    return CallNextHookEx(g_dlg ? g_dlg->kbHook : nullptr, nCode, wParam, lParam);
}

LRESULT CALLBACK DialogWndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    switch (msg) {
    case WM_COMMAND:
        if (LOWORD(wParam) == IDC_BTN_SAVE) {
            if (g_dlg && g_dlg->hasValidNew) {
                g_dlg->accepted = true;
                g_dlg->done = true;
                DestroyWindow(hwnd);
            }
            return 0;
        }
        if (LOWORD(wParam) == IDC_BTN_CANCEL) {
            if (g_dlg) {
                g_dlg->accepted = false;
                g_dlg->done = true;
            }
            DestroyWindow(hwnd);
            return 0;
        }
        break;

    case WM_CLOSE:
        if (g_dlg) {
            g_dlg->accepted = false;
            g_dlg->done = true;
        }
        DestroyWindow(hwnd);
        return 0;

    case WM_CTLCOLORSTATIC: {
        HDC hdc = reinterpret_cast<HDC>(wParam);
        HWND ctrl = reinterpret_cast<HWND>(lParam);
        if (g_dlg && ctrl == g_dlg->hwndBox) {
            SetTextColor(hdc, RGB(15, 23, 42));
            SetBkColor(hdc, RGB(241, 245, 249));
            static HBRUSH hBoxBrush = CreateSolidBrush(RGB(241, 245, 249));
            return reinterpret_cast<LRESULT>(hBoxBrush);
        }
        SetBkMode(hdc, TRANSPARENT);
        return reinterpret_cast<LRESULT>(GetSysColorBrush(COLOR_WINDOW));
    }
    }
    return DefWindowProcW(hwnd, msg, wParam, lParam);
}

} // namespace

bool ShowHotkeyRecorderDialog(
    HWND ownerHwnd,
    UINT currentModifiers,
    UINT currentVk,
    const std::wstring& currentText,
    UINT& outModifiers,
    UINT& outVk,
    std::wstring& outText) {

    if (g_dlg) return false; // already open

    HINSTANCE hInst = GetModuleHandleW(nullptr);

    static bool classRegistered = false;
    if (!classRegistered) {
        WNDCLASSEXW wc = {};
        wc.cbSize = sizeof(WNDCLASSEXW);
        wc.lpfnWndProc = DialogWndProc;
        wc.hInstance = hInst;
        wc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
        wc.hbrBackground = GetSysColorBrush(COLOR_WINDOW);
        wc.lpszClassName = DIALOG_CLASS;
        if (RegisterClassExW(&wc)) {
            classRegistered = true;
        }
    }

    constexpr int width = 390;
    constexpr int height = 195;
    int screenW = GetSystemMetrics(SM_CXSCREEN);
    int screenH = GetSystemMetrics(SM_CYSCREEN);
    int x = (screenW - width) / 2;
    int y = (screenH - height) / 2;

    DialogState state;
    state.recordedMods = currentModifiers;
    state.recordedVk = currentVk;
    state.recordedText = currentText;
    g_dlg = &state;

    HWND hwnd = CreateWindowExW(
        WS_EX_TOPMOST | WS_EX_DLGMODALFRAME,
        DIALOG_CLASS,
        L"KeyFlip — Змінити комбінацію клавіш",
        WS_POPUP | WS_CAPTION | WS_SYSMENU | WS_VISIBLE,
        x, y, width, height,
        ownerHwnd, nullptr, hInst, nullptr);

    if (!hwnd) {
        g_dlg = nullptr;
        return false;
    }
    state.hwnd = hwnd;

    HFONT hFontUi = CreateFontW(
        17, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
        DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
        CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_SWISS, L"Segoe UI");
    HFONT hFontBox = CreateFontW(
        22, 0, 0, 0, FW_SEMIBOLD, FALSE, FALSE, FALSE,
        DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
        CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_SWISS, L"Segoe UI");

    HWND hLabel = CreateWindowExW(
        0, L"STATIC",
        L"Натисніть бажану комбінацію клавіш на клавіатурі:",
        WS_CHILD | WS_VISIBLE,
        20, 16, 340, 24, hwnd, nullptr, hInst, nullptr);
    SendMessageW(hLabel, WM_SETFONT, reinterpret_cast<WPARAM>(hFontUi), TRUE);

    state.hwndBox = CreateWindowExW(
        WS_EX_CLIENTEDGE, L"STATIC",
        currentText.c_str(),
        WS_CHILD | WS_VISIBLE | SS_CENTER | SS_CENTERIMAGE,
        20, 48, 336, 46, hwnd,
        reinterpret_cast<HMENU>(static_cast<INT_PTR>(IDC_STATIC_BOX)), hInst, nullptr);
    SendMessageW(state.hwndBox, WM_SETFONT, reinterpret_cast<WPARAM>(hFontBox), TRUE);

    HWND hHint = CreateWindowExW(
        0, L"STATIC",
        L"Наприклад: Ctrl+Alt+Space, Alt+Q або Pause",
        WS_CHILD | WS_VISIBLE,
        20, 100, 336, 20, hwnd, nullptr, hInst, nullptr);
    SendMessageW(hHint, WM_SETFONT, reinterpret_cast<WPARAM>(hFontUi), TRUE);

    state.hwndSave = CreateWindowExW(
        0, L"BUTTON", L"Зберегти",
        WS_CHILD | WS_VISIBLE | WS_DISABLED | BS_DEFPUSHBUTTON,
        166, 126, 92, 30, hwnd,
        reinterpret_cast<HMENU>(static_cast<INT_PTR>(IDC_BTN_SAVE)), hInst, nullptr);
    SendMessageW(state.hwndSave, WM_SETFONT, reinterpret_cast<WPARAM>(hFontUi), TRUE);

    HWND hCancel = CreateWindowExW(
        0, L"BUTTON", L"Скасувати",
        WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
        264, 126, 92, 30, hwnd,
        reinterpret_cast<HMENU>(static_cast<INT_PTR>(IDC_BTN_CANCEL)), hInst, nullptr);
    SendMessageW(hCancel, WM_SETFONT, reinterpret_cast<WPARAM>(hFontUi), TRUE);

    SetForegroundWindow(hwnd);
    SetFocus(hwnd);

    state.kbHook = SetWindowsHookExW(WH_KEYBOARD_LL, RecorderKeyboardHook, hInst, 0);

    MSG msg;
    while (!state.done && GetMessageW(&msg, nullptr, 0, 0) > 0) {
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }

    if (state.kbHook) {
        UnhookWindowsHookEx(state.kbHook);
    }
    DeleteObject(hFontUi);
    DeleteObject(hFontBox);

    bool ok = state.accepted && state.hasValidNew;
    if (ok) {
        outModifiers = state.recordedMods;
        outVk = state.recordedVk;
        outText = state.recordedText;
    }

    g_dlg = nullptr;
    return ok;
}
