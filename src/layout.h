#pragma once

#include <windows.h>
#include <string>
#include <vector>

struct ConversionResult {
    std::wstring convertedText;
    HKL sourceHkl = nullptr;
    HKL targetHkl = nullptr;
    bool changed = false;
};

// Returns all keyboard layouts currently installed in the Windows session.
std::vector<HKL> GetInstalledLayouts();

// Returns human-readable short language code (e.g. "EN", "UK", "RU").
std::wstring GetLayoutShortName(HKL hkl);

// Converts text from sourceHkl to targetHkl using Windows layout tables.
std::wstring ConvertTextBetweenLayouts(const std::wstring& text, HKL sourceHkl, HKL targetHkl);

// Smart cyclic conversion across all installed Windows layouts.
// Remembers the last conversion so repeated presses cycle cleanly without losing characters.
ConversionResult ConvertTextSmart(const std::wstring& text, HKL activeHkl, HWND activeHwnd);

// Switches keyboard layout for the target window.
void SwitchWindowLayout(HWND fgHwnd, HKL targetHkl);
