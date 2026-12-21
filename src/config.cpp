#include "config.h"

#include <shlobj.h>
#include <algorithm>
#include <cwctype>
#include <fstream>
#include <sstream>
#include <vector>

namespace {

std::wstring Trim(const std::wstring& s) {
    size_t start = 0;
    while (start < s.size() && std::iswspace(s[start])) ++start;
    size_t end = s.size();
    while (end > start && std::iswspace(s[end - 1])) --end;
    return s.substr(start, end - start);
}

std::wstring ToUpper(std::wstring s) {
    for (auto& ch : s) ch = static_cast<wchar_t>(std::towupper(ch));
    return s;
}

std::wstring Utf8ToWide(const std::string& str) {
    if (str.empty()) return L"";
    int len = MultiByteToWideChar(CP_UTF8, 0, str.data(), static_cast<int>(str.size()), nullptr, 0);
    if (len <= 0) return L"";
    std::wstring res(len, L'\0');
    MultiByteToWideChar(CP_UTF8, 0, str.data(), static_cast<int>(str.size()), res.data(), len);
    return res;
}

std::string WideToUtf8(const std::wstring& str) {
    if (str.empty()) return "";
    int len = WideCharToMultiByte(CP_UTF8, 0, str.data(), static_cast<int>(str.size()), nullptr, 0, nullptr, nullptr);
    if (len <= 0) return "";
    std::string res(len, '\0');
    WideCharToMultiByte(CP_UTF8, 0, str.data(), static_cast<int>(str.size()), res.data(), len, nullptr, nullptr);
    return res;
}

UINT ParseKeyName(const std::wstring& token) {
    std::wstring upper = ToUpper(Trim(token));
    if (upper.size() == 1) {
        wchar_t c = upper[0];
        if ((c >= L'A' && c <= L'Z') || (c >= L'0' && c <= L'9')) {
            return static_cast<UINT>(c);
        }
    }
    if (upper == L"SPACE") return VK_SPACE;
    if (upper == L"PAUSE" || upper == L"BREAK") return VK_PAUSE;
    if (upper == L"TAB") return VK_TAB;
    if (upper == L"ENTER" || upper == L"RETURN") return VK_RETURN;
    if (upper == L"ESC" || upper == L"ESCAPE") return VK_ESCAPE;
    if (upper == L"INSERT" || upper == L"INS") return VK_INSERT;
    if (upper == L"DELETE" || upper == L"DEL") return VK_DELETE;
    if (upper == L"HOME") return VK_HOME;
    if (upper == L"END") return VK_END;
    if (upper == L"TILDE" || upper == L"BACKQUOTE" || upper == L"`") return VK_OEM_3;
    if (upper.size() >= 2 && upper[0] == L'F') {
        try {
            int num = std::stoi(upper.substr(1));
            if (num >= 1 && num <= 24) return static_cast<UINT>(VK_F1 + (num - 1));
        } catch (...) {}
    }
    return 0;
}

} // namespace

std::wstring GetExeDirectory() {
    wchar_t buf[MAX_PATH] = {};
    DWORD len = GetModuleFileNameW(nullptr, buf, MAX_PATH);
    std::wstring path(buf, len);
    size_t pos = path.find_last_of(L"\\/");
    return (pos == std::wstring::npos) ? L"." : path.substr(0, pos);
}

std::wstring GetConfigDirectory() {
    wchar_t appData[MAX_PATH] = {};
    if (SUCCEEDED(SHGetFolderPathW(nullptr, CSIDL_APPDATA, nullptr, 0, appData)) && appData[0] != L'\0') {
        std::wstring dir = std::wstring(appData) + L"\\KeyFlip";
        CreateDirectoryW(dir.c_str(), nullptr);
        return dir;
    }
    return GetExeDirectory();
}

std::wstring GetConfigPath() {
    return GetConfigDirectory() + L"\\config.ini";
}

bool DeleteConfigDirectory() {
    std::wstring cfgPath = GetConfigPath();
    DeleteFileW(cfgPath.c_str());
    std::wstring dir = GetConfigDirectory();
    if (dir != GetExeDirectory()) {
        return RemoveDirectoryW(dir.c_str()) != FALSE;
    }
    return true;
}

bool ParseHotkeyString(const std::wstring& text, UINT& outModifiers, UINT& outVk) {
    UINT mods = 0;
    UINT vk = 0;

    std::wstringstream ss(text);
    std::wstring part;
    while (std::getline(ss, part, L'+')) {
        std::wstring token = ToUpper(Trim(part));
        if (token.empty()) continue;

        if (token == L"CTRL" || token == L"CONTROL") {
            mods |= MOD_CONTROL;
        } else if (token == L"ALT") {
            mods |= MOD_ALT;
        } else if (token == L"SHIFT") {
            mods |= MOD_SHIFT;
        } else if (token == L"WIN" || token == L"SUPER") {
            mods |= MOD_WIN;
        } else {
            UINT parsed = ParseKeyName(token);
            if (parsed == 0) return false;
            vk = parsed;
        }
    }

    if (vk == 0) return false;
    outModifiers = mods;
    outVk = vk;
    return true;
}

std::wstring VkToKeyName(UINT vk) {
    if ((vk >= 'A' && vk <= 'Z') || (vk >= '0' && vk <= '9')) {
        return std::wstring(1, static_cast<wchar_t>(vk));
    }
    if (vk >= VK_F1 && vk <= VK_F24) {
        return L"F" + std::to_wstring(vk - VK_F1 + 1);
    }
    switch (vk) {
    case VK_SPACE:  return L"Space";
    case VK_PAUSE:  return L"Pause";
    case VK_TAB:    return L"Tab";
    case VK_RETURN: return L"Enter";
    case VK_INSERT: return L"Insert";
    case VK_DELETE: return L"Delete";
    case VK_HOME:   return L"Home";
    case VK_END:    return L"End";
    case VK_OEM_3:  return L"Backquote";
    default:        return L"";
    }
}

std::wstring FormatHotkeyString(UINT modifiers, UINT vk) {
    std::wstring res;
    if (modifiers & MOD_CONTROL) res += L"Ctrl+";
    if (modifiers & MOD_ALT)     res += L"Alt+";
    if (modifiers & MOD_SHIFT)   res += L"Shift+";
    if (modifiers & MOD_WIN)     res += L"Win+";
    res += VkToKeyName(vk);
    return res;
}

bool SaveConfig(const AppConfig& cfg) {
    std::wstring path = GetConfigPath();
    std::wstring content =
        L"hotkey=" + cfg.hotkeyText + L"\r\n" +
        L"switch_layout=" + (cfg.switchLayout ? L"true" : L"false") + L"\r\n\r\n" +
        L"# ---------------------------------------------------------\r\n" +
        L"# Налаштування KeyFlip\r\n" +
        L"# ---------------------------------------------------------\r\n" +
        L"# Найзручніше змінювати гарячу клавішу через меню в треї:\r\n" +
        L"#   ПКМ по іконці KF -> «Змінити комбінацію клавіш...»\r\n" +
        L"#\r\n" +
        L"# Або вручну тут (формат: Модифікатори+Клавіша):\r\n" +
        L"#   Модифікатори: Ctrl, Alt, Shift, Win\r\n" +
        L"#   Приклади:     Ctrl+Alt+Space, Alt+Q, Ctrl+Shift+Space, Pause\r\n" +
        L"#\r\n" +
        L"# Примітка: Win+Space та Ctrl+Win+Space зарезервовані Windows.\r\n";

    std::string utf8 = WideToUtf8(content);
    HANDLE hOut = CreateFileW(path.c_str(), GENERIC_WRITE, 0, nullptr,
                              CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (hOut == INVALID_HANDLE_VALUE) return false;
    DWORD written = 0;
    BOOL ok = WriteFile(hOut, utf8.data(), static_cast<DWORD>(utf8.size()), &written, nullptr);
    CloseHandle(hOut);
    return ok != FALSE;
}

AppConfig LoadOrCreateConfig() {
    AppConfig cfg;
    std::wstring path = GetConfigPath();

    // Open using narrow/wide stream (MinGW supports std::ifstream with narrow path,
    // so we use Win32 CreateFileW to handle any Unicode path safely).
    HANDLE hFile = CreateFileW(path.c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr,
                               OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (hFile == INVALID_HANDLE_VALUE) {
        SaveConfig(cfg);
        return cfg;
    }

    DWORD fileSize = GetFileSize(hFile, nullptr);
    std::string raw;
    if (fileSize > 0 && fileSize < 1024 * 1024) {
        raw.resize(fileSize);
        DWORD readBytes = 0;
        ReadFile(hFile, raw.data(), fileSize, &readBytes, nullptr);
        raw.resize(readBytes);
    }
    CloseHandle(hFile);

    std::wstring content = Utf8ToWide(raw);
    std::wstringstream ss(content);
    std::wstring line;
    while (std::getline(ss, line)) {
        std::wstring trimmed = Trim(line);
        if (trimmed.empty() || trimmed[0] == L'#' || trimmed[0] == L';') continue;
        size_t eq = trimmed.find(L'=');
        if (eq == std::wstring::npos) continue;

        std::wstring key = ToUpper(Trim(trimmed.substr(0, eq)));
        std::wstring val = Trim(trimmed.substr(eq + 1));

        if (key == L"HOTKEY") {
            UINT mods = 0, vk = 0;
            if (ParseHotkeyString(val, mods, vk)) {
                cfg.modifiers = mods;
                cfg.vk = vk;
                cfg.hotkeyText = val;
            }
        } else if (key == L"SWITCH_LAYOUT") {
            std::wstring v = ToUpper(val);
            cfg.switchLayout = (v == L"TRUE" || v == L"1" || v == L"YES");
        }
    }

    return cfg;
}

bool IsAutostartEnabled() {
    HKEY hKey = nullptr;
    if (RegOpenKeyExW(HKEY_CURRENT_USER,
                      L"Software\\Microsoft\\Windows\\CurrentVersion\\Run",
                      0, KEY_READ, &hKey) != ERROR_SUCCESS) {
        return false;
    }
    DWORD type = 0;
    DWORD size = 0;
    LONG res = RegQueryValueExW(hKey, L"KeyFlip", nullptr, &type, nullptr, &size);
    RegCloseKey(hKey);
    return (res == ERROR_SUCCESS && type == REG_SZ && size > 0);
}

bool SetAutostartEnabled(bool enable) {
    HKEY hKey = nullptr;
    if (RegOpenKeyExW(HKEY_CURRENT_USER,
                      L"Software\\Microsoft\\Windows\\CurrentVersion\\Run",
                      0, KEY_WRITE, &hKey) != ERROR_SUCCESS) {
        return false;
    }

    LONG res = ERROR_SUCCESS;
    if (enable) {
        wchar_t exePath[MAX_PATH] = {};
        DWORD len = GetModuleFileNameW(nullptr, exePath, MAX_PATH);
        std::wstring value = L"\"" + std::wstring(exePath, len) + L"\"";
        res = RegSetValueExW(hKey, L"KeyFlip", 0, REG_SZ,
                             reinterpret_cast<const BYTE*>(value.c_str()),
                             static_cast<DWORD>((value.size() + 1) * sizeof(wchar_t)));
    } else {
        res = RegDeleteValueW(hKey, L"KeyFlip");
        if (res == ERROR_FILE_NOT_FOUND) res = ERROR_SUCCESS;
    }

    RegCloseKey(hKey);
    return res == ERROR_SUCCESS;
}
