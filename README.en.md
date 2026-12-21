<div align="center">
  <h1>KeyFlip</h1>
  <p><a href="README.md">🇺🇦 Українська</a> &nbsp;|&nbsp; 🇬🇧 English</p>
  <p><b>A lightweight, fast Windows 10/11 utility that converts selected text to the right keyboard layout and automatically switches your input language</b></p>

  <p>
    <a href="https://github.com/okarynskyi/KeyFlip/releases/latest/download/KeyFlip-Setup.exe">
      <img src="https://img.shields.io/badge/%E2%AC%87_Download_KeyFlip--Setup.exe-Windows_10%2F11_(x64)-0EA5E9?style=for-the-badge" alt="Download KeyFlip-Setup.exe" />
    </a>
  </p>

  <p>
    <img src="https://img.shields.io/badge/Platform-Windows%2010%2F11%2064--bit-0078D6?style=flat-square&logo=windows" alt="Windows 10/11 x64" />
    <img src="https://img.shields.io/badge/Offline-100%25%20Private-10B981?style=flat-square" alt="100% Offline" />
    <img src="https://img.shields.io/badge/License-MIT-22C55E?style=flat-square" alt="MIT License" />
  </p>

  <p>🎬 <a href="promo/KeyFlip_Promo_9x16.mp4"><b>Watch short video guide (37s, Ukrainian)</b></a></p>
</div>

---

## ✨ Features
* **Lightweight & unobtrusive** — runs quietly in the system tray, reacts instantly, and uses minimal resources.
* **Auto-detects all your Windows languages** — works with any number of installed keyboard layouts (2, 3, or more: English, Ukrainian, Polish, German, etc.).
* **Lossless cyclic switching** — if you have 3+ layouts, pressing the hotkey again cycles through the remaining languages cleanly without losing characters.
* **Preserves your clipboard** — your previously copied text is automatically restored after conversion.
* **Easy hotkey customization** — simply press your preferred key combination in the tray dialog.
* **100% offline & private** — no internet access, no telemetry, no keystroke logging.

---

## 🚀 Installation

1. Download **[KeyFlip-Setup.exe](https://github.com/okarynskyi/KeyFlip/releases/latest/download/KeyFlip-Setup.exe)** from the [Releases](https://github.com/okarynskyi/KeyFlip/releases) page.
2. Run the installer (no administrator rights required).
3. You can optionally enable automatic startup with Windows during installation.
4. Uninstall anytime via *Windows Settings → Apps* or directly from the tray menu (*"Видалити KeyFlip..."*).

---

## ⌨️ How to Use
1. Typed something in the wrong keyboard layout? Select the text (e.g., `Ctrl + A`).
2. Press the hotkey (default: **`Ctrl + Alt + Space`**).
3. The selected text is instantly converted to the right layout, and Windows automatically switches your input language.

### Changing the Hotkey & Tray Controls
Right-click the blue **KF** icon in the system tray:
* **Change hotkey** — press your desired key combination and click *Save*.
* **Pause** — temporarily pause KeyFlip (double-clicking the tray icon also toggles pause).
* **Start with Windows** — toggle automatic launch at startup.
* **Uninstall KeyFlip** — cleanly removes the app and its settings.

---

## 🛠️ Build from Source
Requires MinGW-w64 (`g++`, e.g. [w64devkit](https://github.com/skeeto/w64devkit)):
```powershell
.\build.ps1
```
To build the `KeyFlip-Setup.exe` installer, open `installer\KeyFlip.iss` in [Inno Setup 6](https://jrsoftware.org/isinfo.php).

---

## License
Distributed under the **[MIT License](LICENSE)**.
