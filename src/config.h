#pragma once

#include <windows.h>
#include <string>

struct AppConfig {
    UINT modifiers = MOD_CONTROL | MOD_ALT;
    UINT vk = VK_SPACE;
    std::wstring hotkeyText = L"Ctrl+Alt+Space";
    bool switchLayout = true;
};

std::wstring GetExeDirectory();
std::wstring GetConfigDirectory();
std::wstring GetConfigPath();
AppConfig LoadOrCreateConfig();
bool SaveConfig(const AppConfig& cfg);
bool DeleteConfigDirectory();
bool ParseHotkeyString(const std::wstring& text, UINT& outModifiers, UINT& outVk);
std::wstring FormatHotkeyString(UINT modifiers, UINT vk);
std::wstring VkToKeyName(UINT vk);

// Windows autostart (HKCU\Software\Microsoft\Windows\CurrentVersion\Run)
bool IsAutostartEnabled();
bool SetAutostartEnabled(bool enable);
