<div align="center">

# windows-companion

**A modular, local-first productivity & cross-device bridge for Windows — built with C++17 & Qt 6.**

[![Platform](https://img.shields.io/badge/Platform-Windows%2010%2F11-0078D4?style=flat-square&logo=windows)](https://github.com/DoonMad/windows-companion)
[![C++](https://img.shields.io/badge/C%2B%2B-17-00599C?style=flat-square&logo=cplusplus)](https://isocpp.org/)
[![Qt](https://img.shields.io/badge/Qt-6%20(Widgets%20%7C%20HttpServer%20%7C%20WebSockets)-41CD52?style=flat-square&logo=qt)](https://www.qt.io/)
[![Release](https://img.shields.io/badge/Version-v1.1.0-informational?style=flat-square)](https://github.com/DoonMad/windows-companion/releases/latest)

[Download Desktop](https://github.com/DoonMad/windows-companion/releases/latest) • [Android Companion](https://github.com/DoonMad/android-companion) • [Architecture](#-architecture) • [Roadmap](#-roadmap--future-enhancements)

</div>

---

## 📖 Overview

**windows-companion** is a lightweight, tray-first desktop utility suite designed for power users. It combines **AI-assisted macro automation**, **LAN file sharing**, and **real-time clipboard synchronization** with your mobile devices—all running locally without cloud lock-in.

### Core Principles
- **Modular Design:** Independent utilities loaded dynamically via `ModuleManager` and `resources/modules.json`.
- **Background-First Execution:** Lives discreetly in the Windows system tray with single-instance protection and optional launch-on-startup.
- **Local-First Communication:** File transfers and clipboard sync stay strictly on your local Wi-Fi network over HTTP & WebSockets.

---

## ✨ Features (v1.1.0)

### ⚡ Macro Manager & AI Automation
- **Multi-Step Macros:** Chain actions including `OpenAppAction`, `OpenURLAction`, `OpenFolderAction`, `OpenVSCodeFolderAction`, `RunCommandAction`, `TypeKeystrokeAction`, and non-blocking `DelayAction`.
- **✨ Gemini AI Macro Generation:** Describe a workflow in plain English and generate structured JSON macros automatically using `AIManager` (with `application/json` structured output and user-path resolution).
- **Global Hotkeys:** Bind any macro to system-wide keyboard shortcuts powered by `QHotkey`.
- **Persistent Storage:** Macros are automatically saved and restored from `%APPDATA%/DoonMadOrg/windows-companion/macros.json`.

### 🌐 Local File Share
- **Built-in LAN Server:** Spin up an embedded `QHttpServer` + `QWebSocketServer` over Wi-Fi with automatic physical-adapter IP detection (filtering out virtual adapters like Hyper-V, WSL, and VirtualBox).
- **6-Digit Pairing PIN & Token Auth:** Every server session generates a random 6-digit PIN (`/?token=...` or `X-Companion-Token` header) to protect `/files`, `/upload`, `/download`, `/clipboard`, and WebSocket connections on shared Wi-Fi.
- **QR Code Auto-Pairing:** Scan the generated QR code (`qrcodegen`) from any phone browser to connect and authenticate automatically.
- **Custom Shared Folder & Atomic Uploads:** Choose any local folder to share (persisted in settings, defaulting to `Downloads`) with safe filename sanitization and atomic `QSaveFile` writes.

### 📋 Clipboard Sync & History (PC ↔ Device)
- **Persistent SQLite Clipboard History:** Stores text and image clips locally (`clipboard_history.db`) with instant search, pinned snippets, thumbnails, and one-click recopy.
- **✨ AI Clipboard Actions:** Run Gemini-powered transformations (**Summarize**, **Fix Grammar**, **Format JSON/Code**, **Translate**, **Make Concise**) on any text clip in history.
- **Real-Time PC → Mobile Push:** Copies made on Windows are automatically broadcast over authenticated WebSockets to connected `android-companion` clients.
- **Mobile → PC Push, Notifications & Media Remote:** Send text via `/clipboard_push`, mirror Android notifications to Windows system tray toasts via `/notify`, and control PC media/volume from `/media` or the built-in web UI.
- **Connected Devices Panel:** View active WebSocket clients (name, IP, connection time) and disconnect devices directly from the desktop UI.

### ⚙️ System & Customization
- Single-instance enforcement (`QSharedMemory` + Win32 window focus)
- System tray background mode
- Windows startup registry toggle
- **DPAPI-Encrypted API Key Storage:** Gemini API keys are encrypted at rest on Windows using `CryptProtectData` (`SecureStorage`).
- Light / Dark theme support

---

## 🏗 Architecture

```mermaid
flowchart LR
    UI["MainWindow & Module Widgets\n(MacroManager | FileShare | ClipboardSync | Settings)"]
    AC["AppController\n(Tray, Clipboard Hook, Lifecycle)"]
    MM["MacroManager + ActionRegistry\n(JSON Persistence & Execution)"]
    HK["HotkeyManager\n(QHotkey Global Shortcuts)"]
    AI["AIManager\n(Gemini API Client)"]
    LS["LocalShareServer\n(QHttpServer + QWebSocketServer)"]
    FS["FileShareManager\n(/files, /upload, /download)"]
    CS["ClipboardSyncManager\n(/clipboard, /clipboard_push)"]
    PH["android-companion / Mobile Browser\n(Same Wi-Fi LAN)"]

    UI <--> AC
    AC --> MM
    AC --> HK
    AC --> LS
    MM --> AI
    HK --> MM
    LS --> FS
    LS --> CS
    LS <-->|HTTP & WebSocket| PH
```

### Directory Structure

```text
windows-companion/
├── lib/
│   ├── QHotkey/                 # Cross-platform global hotkey library
│   └── qrcodegen/               # QR code generator
├── resources/
│   ├── icons/                   # App & module icons
│   ├── styles/style.qss         # Global Qt stylesheet
│   └── modules.json             # Dynamic sidebar module registry
├── src/
│   ├── core/
│   │   ├── Actions/             # Action interface, ActionRegistry & concrete actions
│   │   ├── AI/                  # AIManager (Gemini structured JSON macro generator)
│   │   ├── AppController/       # Core orchestrator, system tray & clipboard listener
│   │   ├── HotkeyManager/       # Global hotkey registration & shortcut recorder
│   │   ├── LocalShareServer/    # Embedded HTTP/WebSocket server & web UI
│   │   └── Utils/               # App discovery helpers
│   ├── modules/
│   │   ├── MacroManager/        # Macro model, persistence, AI & action dialogs
│   │   ├── FileShare/           # LAN file upload/download handlers & UI
│   │   └── ClipboardSync/       # Clipboard sync manager & UI
│   └── ui/                      # Welcome & Settings views
├── CMakeLists.txt
├── main.cpp
├── mainwindow.cpp / .h / .ui
└── windows-companion.iss        # Inno Setup Windows installer script
```

---

## 🛠 Tech Stack

| Component | Technology |
| :--- | :--- |
| **Desktop App** | C++17, Qt 6 (`Widgets`, `Core`, `Network`, `HttpServer`, `WebSockets`, `Svg`), CMake |
| **Android Companion** | Kotlin, Android ([`DoonMad/android-companion`](https://github.com/DoonMad/android-companion)) |
| **Installer** | Inno Setup (`windows-companion.iss`) |

---

## 🚀 Getting Started

### Prerequisites
- **Qt 6** (with `Widgets`, `Network`, `HttpServer`, `WebSockets`, `Svg`)
- **CMake** 3.16+ and a C++17 compiler (MSVC or MinGW-w64)

### Build from Source

```powershell
git clone https://github.com/DoonMad/windows-companion.git
cd windows-companion

cmake -S . -B build -G Ninja -DCMAKE_PREFIX_PATH="C:\Qt\6.x.x\mingw_64"
cmake --build build
```

### Pre-built Releases
- **Windows Desktop:** [Download windows-companion (Latest Release)](https://github.com/DoonMad/windows-companion/releases/latest)
- **Android Companion:** [Download android-companion APK](https://github.com/DoonMad/android-companion/releases/latest)

---

## 🗺 Roadmap & Future Enhancements

### Phase 1 — Security, Reliability & Polish *(Completed)*
- [x] **LAN Pairing PIN / Session Token:** 6-digit PIN + QR-embedded token (`?token=` / `X-Companion-Token` / cookie) protecting HTTP endpoints and WebSocket connections.
- [x] **Custom Share Folder & Atomic Transfers:** Configurable shared directory via `FileShareWidget` with sanitized filenames and atomic `QSaveFile` writes.
- [x] **Encrypted API Key Storage:** Windows DPAPI (`CryptProtectData` / `CryptUnprotectData`) protection for the Gemini API key via `SecureStorage`.
- [x] **Unified Action Serialization:** `ActionRegistry` aliases so `MacroManager::loadMacros()` shares a single factory path with `AIManager`.

### Phase 2 — Rich Clipboard & Cross-Device Sync *(Completed)*
- [x] **Persistent Clipboard History:** Local SQLite database (`ClipboardHistoryStore`) storing text & image clips with search, pinned snippets, and click-to-recopy.
- [x] **AI Clipboard Actions:** One-click summarize, grammar fix, code/JSON formatting, translation, and concise rewrite via `AIManager::transformText`.
- [x] **Connected Devices Panel:** View connected `android-companion` / browser WebSocket clients and disconnect devices from `FileShareWidget`.
- [x] **Notification & Media Bridge:** Mirror mobile notifications to Windows tray toasts (`/notify`) and control PC media/volume (`/media` + web Media Remote).

### Phase 3 — Command Palette & Smart Macros *(Completed)*
- [x] **Quick Launcher (`Ctrl+Space` / `Alt+Space`):** Spotlight/Raycast-style floating bar (`QuickLauncher`) to run macros, search clipboard history, launch apps, or trigger one-off AI prompts.
- [x] **Live Macro Recorder:** Record real keystrokes, app switches, and delays directly into a macro (`MacroRecorder`).
- [x] **Conditional & Scriptable Actions:** Add `If App Running`, `Loop`, `Clipboard Variable`, and PowerShell/Python script actions (`RunScriptAction`) with `{{clipboard}}` variable expansion.

### Phase 4 — New Modular Windows Utilities *(Completed)*
- [x] **Window Manager / Snap Zones:** Custom window tiling layouts and hotkeys (`WindowManager`, `WindowToolsWidget`).
- [x] **Always-on-Top & Opacity Pin:** Shortcut and UI controls to pin any window above others (`Ctrl+Alt+T`) or adjust transparency (`Ctrl+Alt+[` / `Ctrl+Alt+]`).
- [x] **Text Expander / Snippets:** System-wide auto-expansion for shortcuts like `;email`, `;sig`, `;date`, or `;clip` (`TextExpanderManager`, `TextExpanderWidget`).
- [x] **Screen Color Picker & Quick OCR:** Eyedropper (`Ctrl+Shift+C`) + Windows native OCR (`Ctrl+Shift+O`) to copy colors or text directly from any screen region (`ScreenToolManager`, `ScreenToolsWidget`).

---

## ⚠️ Known Issues (v1.1.0)
- Phone → PC automatic background clipboard sync is restricted on modern Android/iOS versions; use **android-companion** or the web UI's **Push to PC** box.

---

## 👤 Author
- **kevingeorge** — Creator & Maintainer of `windows-companion`
