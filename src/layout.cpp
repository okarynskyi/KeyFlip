#include "layout.h"

#include <cwctype>
#include <unordered_map>

namespace {

struct LastConversionState {
    std::wstring originalText;
    std::wstring lastOutput;
    HKL originalHkl = nullptr;
    size_t lastTargetIdx = 0;
    ULONGLONG timestampMs = 0;
    HWND hwnd = nullptr;
};

LastConversionState g_lastState;

int ScoreLayoutForText(const std::wstring& text, HKL hkl) {
    int score = 0;
    for (wchar_t ch : text) {
        if (ch == L' ' || ch == L'\t' || ch == L'\r' || ch == L'\n') continue;
        if (ch >= L'0' && ch <= L'9') continue;

        SHORT vkScan = VkKeyScanExW(ch, hkl);
        if (vkScan != -1) {
            // Give higher weight to alphabetic characters than shared punctuation
            if (std::iswalpha(ch)) {
                score += 3;
            } else {
                score += 1;
            }
        }
    }
    return score;
}

} // namespace

std::vector<HKL> GetInstalledLayouts() {
    int count = GetKeyboardLayoutList(0, nullptr);
    if (count <= 0) return {};
    std::vector<HKL> layouts(static_cast<size_t>(count));
    int actual = GetKeyboardLayoutList(count, layouts.data());
    if (actual < count) {
        layouts.resize(static_cast<size_t>(actual > 0 ? actual : 0));
    }
    return layouts;
}

std::wstring GetLayoutShortName(HKL hkl) {
    LANGID langId = LOWORD(reinterpret_cast<uintptr_t>(hkl));
    LCID lcid = MAKELCID(langId, SORT_DEFAULT);
    wchar_t buf[16] = {};
    if (GetLocaleInfoW(lcid, LOCALE_SISO639LANGNAME, buf, 16) > 0) {
        for (int i = 0; buf[i]; ++i) {
            buf[i] = static_cast<wchar_t>(std::towupper(buf[i]));
        }
        return std::wstring(buf);
    }
    return L"??";
}

std::wstring ConvertTextBetweenLayouts(const std::wstring& text, HKL sourceHkl, HKL targetHkl) {
    if (!sourceHkl || !targetHkl || sourceHkl == targetHkl) {
        return text;
    }

    std::wstring result;
    result.reserve(text.size());

    for (wchar_t ch : text) {
        if (ch == L' ' || ch == L'\t' || ch == L'\r' || ch == L'\n') {
            result.push_back(ch);
            continue;
        }

        SHORT vkScan = VkKeyScanExW(ch, sourceHkl);
        if (vkScan == -1) {
            result.push_back(ch);
            continue;
        }

        UINT vk = LOBYTE(vkScan);
        BYTE shiftState = HIBYTE(vkScan);

        BYTE keyState[256] = {};
        if (shiftState & 1) keyState[VK_SHIFT] = 0x80;
        if (shiftState & 2) keyState[VK_CONTROL] = 0x80;
        if (shiftState & 4) keyState[VK_MENU] = 0x80;

        UINT scanCode = MapVirtualKeyExW(vk, MAPVK_VK_TO_VSC, sourceHkl);
        wchar_t outBuf[8] = {};

        // Flag 0x4 (Win10 1607+) avoids mutating dead-key keyboard state.
        int written = ToUnicodeEx(vk, scanCode, keyState, outBuf, 8, 4, targetHkl);
        if (written > 0) {
            result.append(outBuf, static_cast<size_t>(written));
        } else {
            result.push_back(ch);
        }
    }

    return result;
}

ConversionResult ConvertTextSmart(const std::wstring& text, HKL activeHkl, HWND activeHwnd) {
    ConversionResult res;
    res.convertedText = text;

    std::vector<HKL> layouts = GetInstalledLayouts();
    if (layouts.size() < 2 || text.empty()) {
        return res;
    }

    ULONGLONG now = GetTickCount64();

    // Check if the user is cycling through layouts on the same text
    if (g_lastState.hwnd == activeHwnd &&
        (now - g_lastState.timestampMs) < 15000 &&
        text == g_lastState.lastOutput &&
        g_lastState.originalHkl != nullptr) {

        size_t nextIdx = (g_lastState.lastTargetIdx + 1) % layouts.size();
        HKL targetHkl = layouts[nextIdx];

        res.sourceHkl = g_lastState.originalHkl;
        res.targetHkl = targetHkl;
        res.convertedText = (targetHkl == g_lastState.originalHkl)
                                ? g_lastState.originalText
                                : ConvertTextBetweenLayouts(g_lastState.originalText, g_lastState.originalHkl, targetHkl);
        res.changed = (res.convertedText != text);

        g_lastState.lastOutput = res.convertedText;
        g_lastState.lastTargetIdx = nextIdx;
        g_lastState.timestampMs = now;
        return res;
    }

    // Fresh conversion: detect which installed layout best matches the input text
    size_t bestIdx = 0;
    int bestScore = -1;
    for (size_t i = 0; i < layouts.size(); ++i) {
        int score = ScoreLayoutForText(text, layouts[i]);
        if (score > bestScore || (score == bestScore && layouts[i] == activeHkl)) {
            bestScore = score;
            bestIdx = i;
        }
    }

    size_t targetIdx = (bestIdx + 1) % layouts.size();
    HKL sourceHkl = layouts[bestIdx];
    HKL targetHkl = layouts[targetIdx];

    res.sourceHkl = sourceHkl;
    res.targetHkl = targetHkl;
    res.convertedText = ConvertTextBetweenLayouts(text, sourceHkl, targetHkl);
    res.changed = (res.convertedText != text);

    g_lastState.originalText = text;
    g_lastState.lastOutput = res.convertedText;
    g_lastState.originalHkl = sourceHkl;
    g_lastState.lastTargetIdx = targetIdx;
    g_lastState.timestampMs = now;
    g_lastState.hwnd = activeHwnd;

    return res;
}

void SwitchWindowLayout(HWND fgHwnd, HKL targetHkl) {
    if (!fgHwnd || !targetHkl) return;

    DWORD tid = GetWindowThreadProcessId(fgHwnd, nullptr);
    GUITHREADINFO gti = {};
    gti.cbSize = sizeof(GUITHREADINFO);
    HWND targetWnd = fgHwnd;
    if (GetGUIThreadInfo(tid, &gti) && gti.hwndFocus != nullptr) {
        targetWnd = gti.hwndFocus;
    }

    PostMessageW(targetWnd, WM_INPUTLANGCHANGEREQUEST, 0, reinterpret_cast<LPARAM>(targetHkl));
    if (targetWnd != fgHwnd) {
        PostMessageW(fgHwnd, WM_INPUTLANGCHANGEREQUEST, 0, reinterpret_cast<LPARAM>(targetHkl));
    }
}
