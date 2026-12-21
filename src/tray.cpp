#include "tray.h"

#include <shellapi.h>
#include <cstring>
#include <string>

namespace {

HICON g_activeIcon = nullptr;
HICON g_pausedIcon = nullptr;
bool g_trayAdded = false;

HICON CreateBadgeIcon(COLORREF bgColor, COLORREF textColor, const wchar_t* label) {
    constexpr int size = 32;

    HDC hdcScreen = GetDC(nullptr);
    HDC hdcMem = CreateCompatibleDC(hdcScreen);

    BITMAPINFO bmi = {};
    bmi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    bmi.bmiHeader.biWidth = size;
    bmi.bmiHeader.biHeight = -size; // top-down
    bmi.bmiHeader.biPlanes = 1;
    bmi.bmiHeader.biBitCount = 32;
    bmi.bmiHeader.biCompression = BI_RGB;

    void* bits = nullptr;
    HBITMAP hColorBmp = CreateDIBSection(hdcScreen, &bmi, DIB_RGB_COLORS, &bits, nullptr, 0);
    HBITMAP hOldBmp = static_cast<HBITMAP>(SelectObject(hdcMem, hColorBmp));

    // Draw rounded badge background
    RECT rc = {0, 0, size, size};
    HBRUSH hClear = CreateSolidBrush(RGB(0, 0, 0));
    FillRect(hdcMem, &rc, hClear);
    DeleteObject(hClear);

    HBRUSH hBg = CreateSolidBrush(bgColor);
    HPEN hPen = CreatePen(PS_SOLID, 1, bgColor);
    HGDIOBJ oldBrush = SelectObject(hdcMem, hBg);
    HGDIOBJ oldPen = SelectObject(hdcMem, hPen);
    RoundRect(hdcMem, 1, 1, size - 1, size - 1, 8, 8);
    SelectObject(hdcMem, oldBrush);
    SelectObject(hdcMem, oldPen);
    DeleteObject(hBg);
    DeleteObject(hPen);

    // Draw crisp label
    HFONT hFont = CreateFontW(
        18, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE,
        DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
        CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_SWISS, L"Segoe UI");
    HGDIOBJ oldFont = SelectObject(hdcMem, hFont);
    SetBkMode(hdcMem, TRANSPARENT);
    SetTextColor(hdcMem, textColor);
    DrawTextW(hdcMem, label, -1, &rc, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
    SelectObject(hdcMem, oldFont);
    DeleteObject(hFont);

    // Ensure full alpha for drawn pixels, transparent corners
    DWORD* px = static_cast<DWORD*>(bits);
    if (px) {
        for (int y = 0; y < size; ++y) {
            for (int x = 0; x < size; ++x) {
                DWORD& p = px[y * size + x];
                if ((p & 0x00FFFFFF) == 0) {
                    p = 0x00000000;
                } else {
                    p |= 0xFF000000;
                }
            }
        }
    }

    HBITMAP hMaskBmp = CreateBitmap(size, size, 1, 1, nullptr);

    ICONINFO ii = {};
    ii.fIcon = TRUE;
    ii.hbmColor = hColorBmp;
    ii.hbmMask = hMaskBmp;
    HICON hIcon = CreateIconIndirect(&ii);

    SelectObject(hdcMem, hOldBmp);
    DeleteObject(hColorBmp);
    DeleteObject(hMaskBmp);
    DeleteDC(hdcMem);
    ReleaseDC(nullptr, hdcScreen);

    return hIcon;
}

void EnsureIcons() {
    if (!g_activeIcon) {
        g_activeIcon = CreateBadgeIcon(RGB(14, 165, 233), RGB(255, 255, 255), L"KF");
    }
    if (!g_pausedIcon) {
        g_pausedIcon = CreateBadgeIcon(RGB(100, 116, 139), RGB(226, 232, 240), L"KF");
    }
}

void FillNotifyData(NOTIFYICONDATAW& nid, HWND hwnd, bool paused, const wchar_t* hotkeyText) {
    nid = {};
    nid.cbSize = sizeof(NOTIFYICONDATAW);
    nid.hWnd = hwnd;
    nid.uID = 1;
    nid.uFlags = NIF_MESSAGE | NIF_ICON | NIF_TIP;
    nid.uCallbackMessage = WM_TRAYICON;
    nid.hIcon = paused ? g_pausedIcon : g_activeIcon;

    std::wstring tip = paused
        ? (std::wstring(L"KeyFlip (Пауза) — ") + hotkeyText)
        : (std::wstring(L"KeyFlip — ") + hotkeyText);
    wcsncpy(nid.szTip, tip.c_str(), ARRAYSIZE(nid.szTip) - 1);
}

} // namespace

bool InitTrayIcon(HWND hwnd, bool paused, const wchar_t* hotkeyText) {
    EnsureIcons();
    NOTIFYICONDATAW nid;
    FillNotifyData(nid, hwnd, paused, hotkeyText);
    g_trayAdded = Shell_NotifyIconW(NIM_ADD, &nid) != FALSE;
    return g_trayAdded;
}

void UpdateTrayIcon(HWND hwnd, bool paused, const wchar_t* hotkeyText) {
    if (!g_trayAdded) return;
    EnsureIcons();
    NOTIFYICONDATAW nid;
    FillNotifyData(nid, hwnd, paused, hotkeyText);
    Shell_NotifyIconW(NIM_MODIFY, &nid);
}

void RemoveTrayIcon(HWND hwnd) {
    if (g_trayAdded) {
        NOTIFYICONDATAW nid = {};
        nid.cbSize = sizeof(NOTIFYICONDATAW);
        nid.hWnd = hwnd;
        nid.uID = 1;
        Shell_NotifyIconW(NIM_DELETE, &nid);
        g_trayAdded = false;
    }
    if (g_activeIcon) {
        DestroyIcon(g_activeIcon);
        g_activeIcon = nullptr;
    }
    if (g_pausedIcon) {
        DestroyIcon(g_pausedIcon);
        g_pausedIcon = nullptr;
    }
}

void ShowTrayContextMenu(HWND hwnd, bool paused, bool autostart, const wchar_t* hotkeyText) {
    HMENU hMenu = CreatePopupMenu();
    if (!hMenu) return;

    std::wstring header = std::wstring(L"KeyFlip  [") + hotkeyText + L"]";
    AppendMenuW(hMenu, MF_STRING | MF_DISABLED | MF_GRAYED, 0, header.c_str());
    AppendMenuW(hMenu, MF_SEPARATOR, 0, nullptr);
    AppendMenuW(hMenu, MF_STRING, ID_TRAY_CHANGE_HOTKEY, L"Змінити комбінацію клавіш...");
    AppendMenuW(hMenu, MF_STRING | (paused ? MF_CHECKED : MF_UNCHECKED),
                ID_TRAY_TOGGLE_PAUSE, L"Пауза");
    AppendMenuW(hMenu, MF_STRING | (autostart ? MF_CHECKED : MF_UNCHECKED),
                ID_TRAY_AUTOSTART, L"Автозапуск з Windows");
    AppendMenuW(hMenu, MF_SEPARATOR, 0, nullptr);
    AppendMenuW(hMenu, MF_STRING, ID_TRAY_OPEN_CONFIG, L"Відкрити config.ini");
    AppendMenuW(hMenu, MF_STRING, ID_TRAY_RELOAD_CONFIG, L"Перезавантажити config.ini");
    AppendMenuW(hMenu, MF_SEPARATOR, 0, nullptr);
    AppendMenuW(hMenu, MF_STRING, ID_TRAY_UNINSTALL, L"Видалити KeyFlip...");
    AppendMenuW(hMenu, MF_STRING, ID_TRAY_EXIT, L"Вихід");

    POINT pt;
    GetCursorPos(&pt);
    SetForegroundWindow(hwnd);
    TrackPopupMenu(hMenu, TPM_RIGHTBUTTON | TPM_BOTTOMALIGN, pt.x, pt.y, 0, hwnd, nullptr);
    PostMessageW(hwnd, WM_NULL, 0, 0);

    DestroyMenu(hMenu);
}
