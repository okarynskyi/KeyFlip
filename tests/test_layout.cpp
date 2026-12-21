#include <windows.h>
#include <io.h>
#include <fcntl.h>
#include <iostream>
#include <string>
#include <vector>

#include "../src/layout.h"

int wmain() {
    SetConsoleOutputCP(CP_UTF8);
    auto layouts = GetInstalledLayouts();

    auto toUtf8 = [](const std::wstring& ws) -> std::string {
        if (ws.empty()) return "";
        int n = WideCharToMultiByte(CP_UTF8, 0, ws.data(), static_cast<int>(ws.size()), nullptr, 0, nullptr, nullptr);
        std::string out(n, '\0');
        WideCharToMultiByte(CP_UTF8, 0, ws.data(), static_cast<int>(ws.size()), out.data(), n, nullptr, nullptr);
        return out;
    };

    std::cout << "Installed layouts: " << layouts.size() << "\n";
    for (size_t i = 0; i < layouts.size(); ++i) {
        std::cout << "  [" << i << "] " << toUtf8(GetLayoutShortName(layouts[i]))
                  << " (HKL=0x" << std::hex << reinterpret_cast<uintptr_t>(layouts[i]) << std::dec << ")\n";
    }

    if (layouts.size() >= 2) {
        std::wstring sample = L"Ghbdtn! Z rjlbk yf C++.";
        std::wstring sample2 = L"Ghbdsn? zr cgfhfdb!";
        auto r1 = ConvertTextSmart(sample2, layouts[0], nullptr);
        std::cout << "Test 1: '" << toUtf8(sample2) << "' -> '" << toUtf8(r1.convertedText)
                  << "' (" << toUtf8(GetLayoutShortName(r1.sourceHkl))
                  << " -> " << toUtf8(GetLayoutShortName(r1.targetHkl)) << ")\n";

        // Cycle back using the converted output
        auto r2 = ConvertTextSmart(r1.convertedText, r1.targetHkl, nullptr);
        std::cout << "Test 2 (cycle): '" << toUtf8(r1.convertedText) << "' -> '" << toUtf8(r2.convertedText)
                  << "' (" << toUtf8(GetLayoutShortName(r2.sourceHkl))
                  << " -> " << toUtf8(GetLayoutShortName(r2.targetHkl)) << ")\n";
    }
    return 0;
}
