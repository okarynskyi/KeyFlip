#include <windows.h>
#include <shellapi.h>

#include "clipboard.h"
#include "config.h"
#include "hotkey_dialog.h"
#include "layout.h"
#include "tray.h"

namespace {

constexpr int HOTKEY_ID = 1;
constexpr const wchar_t* WINDOW_CLASS_NAME = L"KeyFlipHiddenWindowClass";

AppConfig g_config;
bool g_paused = false;
bool g_busy = false;
UINT g_taskbarCreatedMsg = 0;

bool RegisterConfiguredHotkey(HWND hwnd) {
    UnregisterHotKey(hwnd, HOTKEY_ID);
    if (!RegisterHotKey(hwnd, HOTKEY_ID, g_config.modifiers | MOD_NOREPEAT, g_config.vk)) {
        std::wstring msg =
            L"Не вдалося зареєструвати комбінацію клавіш: " + g_config.hotkeyText +
            L"\n\nМожливо, вона вже зайнята Windows або іншою програмою.\n"
            L"Змініть значення hotkey у файлі config.ini та оберіть «Перезавантажити config.ini» у треї.";
        MessageBoxW(nullptr, msg.c_str(), L"KeyFlip", MB_OK | MB_ICONWARNING);
        return false;
    }
    return true;
}

void HandleFlipHotkey() {
    if (g_paused || g_busy) return;
    g_busy = true;

    HWND fgHwnd = GetForegroundWindow();
    if (fgHwnd) {
        DWORD tid = GetWindowThreadProcessId(fgHwnd, nullptr);
        HKL activeHkl = GetKeyboardLayout(tid);

        WaitForModifiersRelease(g_config.modifiers, g_config.vk);

        std::wstring selectedText;
        std::wstring savedClipboard;
        bool hadClipboardText = false;

        if (CaptureSelectedText(selectedText, savedClipboard, hadClipboardText)) {
            ConversionResult result = ConvertTextSmart(selectedText, activeHkl, fgHwnd);
            if (result.changed) {
                PasteTextAndRestoreClipboard(result.convertedText, savedClipboard, hadClipboardText);
            }
            if (g_config.switchLayout && result.targetHkl != nullptr) {
                SwitchWindowLayout(fgHwnd, result.targetHkl);
            }
        }
    }

    g_busy = false;
}

LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    if (msg == g_taskbarCreatedMsg && g_taskbarCreatedMsg != 0) {
        InitTrayIcon(hwnd, g_paused, g_config.hotkeyText.c_str());
        return 0;
    }

    switch (msg) {
    case WM_HOTKEY:
        if (wParam == HOTKEY_ID) {
            HandleFlipHotkey();
        }
        return 0;

    case WM_TRAYICON:
        if (lParam == WM_RBUTTONUP || lParam == WM_CONTEXTMENU) {
            ShowTrayContextMenu(hwnd, g_paused, IsAutostartEnabled(), g_config.hotkeyText.c_str());
        } else if (lParam == WM_LBUTTONDBLCLK) {
            g_paused = !g_paused;
            UpdateTrayIcon(hwnd, g_paused, g_config.hotkeyText.c_str());
        }
        return 0;

    case WM_COMMAND:
        switch (LOWORD(wParam)) {
        case ID_TRAY_CHANGE_HOTKEY: {
            UnregisterHotKey(hwnd, HOTKEY_ID);
            UINT newMods = 0;
            UINT newVk = 0;
            std::wstring newText;
            if (ShowHotkeyRecorderDialog(hwnd, g_config.modifiers, g_config.vk, g_config.hotkeyText,
                                         newMods, newVk, newText)) {
                if (RegisterHotKey(hwnd, HOTKEY_ID, newMods | MOD_NOREPEAT, newVk)) {
                    g_config.modifiers = newMods;
                    g_config.vk = newVk;
                    g_config.hotkeyText = newText;
                    SaveConfig(g_config);
                    UpdateTrayIcon(hwnd, g_paused, g_config.hotkeyText.c_str());
                } else {
                    std::wstring msg =
                        L"Комбінація «" + newText + L"» вже зайнята Windows або іншою програмою.\n"
                        L"Залишено попередню комбінацію: " + g_config.hotkeyText;
                    MessageBoxW(hwnd, msg.c_str(), L"KeyFlip", MB_OK | MB_ICONWARNING);
                    RegisterConfiguredHotkey(hwnd);
                }
            } else {
                RegisterConfiguredHotkey(hwnd);
            }
            break;
        }

        case ID_TRAY_TOGGLE_PAUSE:
            g_paused = !g_paused;
            UpdateTrayIcon(hwnd, g_paused, g_config.hotkeyText.c_str());
            break;

        case ID_TRAY_AUTOSTART:
            SetAutostartEnabled(!IsAutostartEnabled());
            break;

        case ID_TRAY_OPEN_CONFIG: {
            std::wstring cfgPath = GetConfigPath();
            ShellExecuteW(nullptr, L"open", cfgPath.c_str(), nullptr, nullptr, SW_SHOWNORMAL);
            break;
        }

        case ID_TRAY_RELOAD_CONFIG:
            g_config = LoadOrCreateConfig();
            RegisterConfiguredHotkey(hwnd);
            UpdateTrayIcon(hwnd, g_paused, g_config.hotkeyText.c_str());
            break;

        case ID_TRAY_UNINSTALL: {
            // If installed via Inno Setup, launch the standard uninstaller
            std::wstring uninsExe = GetExeDirectory() + L"\\unins000.exe";
            if (GetFileAttributesW(uninsExe.c_str()) != INVALID_FILE_ATTRIBUTES) {
                ShellExecuteW(nullptr, L"open", uninsExe.c_str(), nullptr, nullptr, SW_SHOWNORMAL);
                DestroyWindow(hwnd);
                break;
            }

            int choice = MessageBoxW(
                hwnd,
                L"Видалити KeyFlip повністю?\n\n"
                L"Буде вимкнено автозапуск, очищено налаштування (%APPDATA%\\KeyFlip) та видалено файл KeyFlip.exe.",
                L"Видалення KeyFlip",
                MB_YESNO | MB_ICONQUESTION | MB_DEFBUTTON2);

            if (choice == IDYES) {
                SetAutostartEnabled(false);
                DeleteConfigDirectory();

                wchar_t exePath[MAX_PATH] = {};
                GetModuleFileNameW(nullptr, exePath, MAX_PATH);
                std::wstring cmd = L"/C ping 127.0.0.1 -n 2 > nul & del /F /Q \"" + std::wstring(exePath) + L"\"";
                ShellExecuteW(nullptr, L"open", L"cmd.exe", cmd.c_str(), nullptr, SW_HIDE);

                DestroyWindow(hwnd);
            }
            break;
        }

        case ID_TRAY_EXIT:
            DestroyWindow(hwnd);
            break;
        }
        return 0;

    case WM_DESTROY:
        UnregisterHotKey(hwnd, HOTKEY_ID);
        RemoveTrayIcon(hwnd);
        PostQuitMessage(0);
        return 0;
    }

    return DefWindowProcW(hwnd, msg, wParam, lParam);
}

} // namespace

int WINAPI wWinMain(HINSTANCE hInstance, HINSTANCE, PWSTR, int) {
    // Prevent running multiple instances simultaneously
    HANDLE hMutex = CreateMutexW(nullptr, TRUE, L"Local\\KeyFlip_SingleInstance_Mutex");
    if (!hMutex || GetLastError() == ERROR_ALREADY_EXISTS) {
        if (hMutex) CloseHandle(hMutex);
        return 0;
    }

    g_taskbarCreatedMsg = RegisterWindowMessageW(L"TaskbarCreated");
    g_config = LoadOrCreateConfig();

    WNDCLASSEXW wc = {};
    wc.cbSize = sizeof(WNDCLASSEXW);
    wc.lpfnWndProc = WndProc;
    wc.hInstance = hInstance;
    wc.lpszClassName = WINDOW_CLASS_NAME;

    if (!RegisterClassExW(&wc)) {
        CloseHandle(hMutex);
        return 1;
    }

    HWND hwnd = CreateWindowExW(
        0, WINDOW_CLASS_NAME, L"KeyFlip", 0,
        0, 0, 0, 0, nullptr, nullptr, hInstance, nullptr);

    if (!hwnd) {
        CloseHandle(hMutex);
        return 1;
    }

    InitTrayIcon(hwnd, g_paused, g_config.hotkeyText.c_str());
    RegisterConfiguredHotkey(hwnd);

    MSG msg;
    while (GetMessageW(&msg, nullptr, 0, 0) > 0) {
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }

    CloseHandle(hMutex);
    return static_cast<int>(msg.wParam);
}
