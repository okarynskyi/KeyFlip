#pragma once

#include <windows.h>

constexpr UINT WM_TRAYICON = WM_APP + 1;

enum TrayMenuCommand : UINT {
    ID_TRAY_CHANGE_HOTKEY = 1000,
    ID_TRAY_TOGGLE_PAUSE  = 1001,
    ID_TRAY_OPEN_CONFIG   = 1002,
    ID_TRAY_RELOAD_CONFIG = 1003,
    ID_TRAY_AUTOSTART     = 1004,
    ID_TRAY_UNINSTALL     = 1005,
    ID_TRAY_EXIT          = 1006
};

bool InitTrayIcon(HWND hwnd, bool paused, const wchar_t* hotkeyText);
void UpdateTrayIcon(HWND hwnd, bool paused, const wchar_t* hotkeyText);
void RemoveTrayIcon(HWND hwnd);
void ShowTrayContextMenu(HWND hwnd, bool paused, bool autostart, const wchar_t* hotkeyText);
