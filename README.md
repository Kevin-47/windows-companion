<div align="center">

# windows-companion

**A modular, local-first productivity, automation & cross-device bridge for Windows — built with C++17 & Qt 6.**

[![Platform](https://img.shields.io/badge/Platform-Windows%2010%2F11-0078D4?style=flat-square&logo=windows)](https://github.com/Kevin-47/windows-companion)
[![C++](https://img.shields.io/badge/C%2B%2B-17-00599C?style=flat-square&logo=cplusplus)](https://isocpp.org/)
[![Qt](https://img.shields.io/badge/Qt-6%20(Widgets%20%7C%20HttpServer%20%7C%20WebSockets%20%7C%20Sql)-41CD52?style=flat-square&logo=qt)](https://www.qt.io/)
[![Release](https://img.shields.io/badge/Version-v2.0.0-informational?style=flat-square)](https://github.com/Kevin-47/windows-companion/releases/latest)

[Download Desktop](https://github.com/Kevin-47/windows-companion/releases/latest) • [Android Companion](https://github.com/Kevin-47/android-companion) • [Architecture](#-architecture) • [Shortcuts](#-default-global-shortcuts) • [Roadmap](#-roadmap)

</div>

---

## 📖 Overview

**windows-companion** is a lightweight, tray-first desktop productivity suite for Windows power users. It combines **AI-assisted & live-recorded macro automation**, a **Spotlight-style Quick Launcher**, **LAN file sharing**, **real-time clipboard synchronization**, **window snap zones & Always-on-Top pinning**, **system-wide text expansion**, and **screen color picking + Windows native OCR** — all running locally with zero cloud lock-in.

### Core Principles
- **Modular Design:** Independent utilities loaded dynamically via `ModuleManager` and `resources/modules.json`.
- **Background-First Execution:** Lives discreetly in the Windows system tray with single-instance protection and optional launch-on-startup.
- **Local-First Communication:** File transfers and clipboard sync stay strictly on your local Wi-Fi network over HTTP & WebSockets.

---

## ✨ Features (v2.0.0)

### ⌘ Quick Launcher (Command Palette)
- **Instant Spotlight / Raycast Bar (`Ctrl+Space` / `Alt+Space`):** Floating command palette accessible from anywhere on Windows.
- **Unified Search & Execution:** Run saved macros, launch discovered desktop apps, search & recopy SQLite clipboard history, snap/pin windows, launch Screen Tools, or ask one-off Gemini AI prompts (`ai: <prompt>`) with an inline answer viewer.

### ⚡ Macro Manager, Live Recorder & AI Automation
- **Multi-Step & Nested Actions:** Chain `OpenAppAction`, `OpenURLAction`, `OpenFolderAction`, `OpenVSCodeFolderAction`, `RunCommandAction`, `TypeKeystrokeAction`, non-blocking `DelayAction`, `IfAppRunningAction` (process-check branching), `LoopAction` (nested repeat blocks), `ClipboardVariableAction` (`{{clipboard}}`, `{{date}}`, `{{time}}`, `{{datetime}}`), and `RunScriptAction` (PowerShell / Python with stdout-to-clipboard capture).
- **🔴 Live Macro Recorder:** Record real global keystrokes, foreground app switches, and pauses directly into a macro via `MacroRecorder`.
- **✨ Gemini AI Macro Generation:** Describe a workflow in plain English and generate structured JSON macros automatically using `AIManager`.
- **Global Hotkeys & Persistence:** Bind any macro to system-wide shortcuts via `QHotkey`; macros persist in `%APPDATA%/DoonMadOrg/windows-companion/macros.json`.

### 🌐 Local File Share
- **Built-in LAN Server:** Embedded `QHttpServer` + `QWebSocketServer` over Wi-Fi with automatic physical-adapter IP detection (filtering out Hyper-V, WSL, and VirtualBox).
- **6-Digit Pairing PIN & Token Auth:** Every session generates a 6-digit PIN (`?token=` / `X-Companion-Token` / cookie) protecting `/files`, `/upload`, `/download`, `/clipboard`, `/notify`, `/media`, and WebSockets.
- **QR Code Auto-Pairing & Atomic Uploads:** Scan the QR code (`qrcodegen`) from any phone browser to connect automatically, with custom shared folder selection and atomic `QSaveFile` writes.

### 📋 Clipboard Sync & History (PC ↔ Device)
- **Persistent SQLite History:** Stores text and image clips locally (`clipboard_history.db`) with instant search, pinned snippets, thumbnails, and one-click recopy.
- **✨ AI Clipboard Actions:** Run Gemini-powered transformations (**Summarize**, **Fix Grammar**, **Format JSON/Code**, **Translate**, **Make Concise**) on any text clip.
- **Real-Time PC ↔ Mobile Bridge:** Broadcasts Windows copies over authenticated WebSockets to [`android-companion`](https://github.com/Kevin-47/android-companion), mirrors mobile notifications to Windows tray toasts (`/notify`), and controls PC media/volume (`/media` + web Media Remote).
- **Connected Devices Panel:** View active WebSocket clients (name, IP, connection time) and disconnect devices directly from the UI.

### 🪟 Window Tools (Snap Zones, Always-on-Top & Opacity)
- **Snap Zones & Custom Tiling Layouts:** Built-in halves, quadrants, center focus, full work-area, and user-defined percentage zones with customizable global hotkeys (`WindowManager`).
- **Always-on-Top & Opacity Pin:** Pin/unpin any window above others (`Ctrl+Alt+T`) and adjust per-window transparency (`20%–100%`) via hotkeys (`Ctrl+Alt+[` / `Ctrl+Alt+]`) or the live open-windows panel.

### ⌨️ Text Expander & Snippets
- **System-Wide Auto-Expansion:** Type triggers like `;sig`, `;date`, `;time`, or `;clip` in any Windows app to automatically replace them with expanded text (`TextExpanderManager`).
- **Dynamic Variables:** Supports `{{clipboard}}`, `{{date}}`, `{{time}}`, and `{{datetime}}` inside snippets, persisted in `snippets.json`.

### 🎨 Screen Tools (Color Picker & Quick OCR)
- **Screen Color Picker (`Ctrl+Shift+C`):** Fullscreen virtual-desktop eyedropper with an `8×` zoomed pixel loupe, live HEX/RGB readout, one-click HEX copy, and color history.
- **Quick OCR (`Ctrl+Shift+O`):** Drag-select any screen region to extract text using **Windows native OCR** (`Windows.Media.Ocr.OcrEngine`) and copy it straight to your clipboard.

### ⚙️ System & Security
- Single-instance enforcement (`QSharedMemory` + Win32 window focus)
- System tray background mode & Windows startup registry toggle
- **DPAPI-Encrypted API Key Storage:** Gemini API keys encrypted at rest using `CryptProtectData` (`SecureStorage`)

---

## ⌨️ Default Global Shortcuts

| Feature | Default Shortcut | Customizable In |
| :--- | :--- | :--- |
| **Quick Launcher** | `Ctrl+Space` (or `Alt+Space`) | Settings |
| **Snap Left / Right / Top / Bottom** | `Ctrl+Alt+Arrow` | Window Tools |
| **Snap Center (70%) / Full Work Area** | `Ctrl+Alt+C` / `Ctrl+Alt+M` | Window Tools |
| **Toggle Always-on-Top** | `Ctrl+Alt+T` | Window Tools |
| **Window Opacity -10% / +10%** | `Ctrl+Alt+[` / `Ctrl+Alt+]` | Window Tools |
| **Screen Color Picker** | `Ctrl+Shift+C` | Screen Tools |
| **Quick OCR Region** | `Ctrl+Shift+O` | Screen Tools |

---

## 🏗 Architecture

```mermaid
flowchart LR
    UI["MainWindow & Module Widgets\n(Macro | FileShare | Clipboard | WindowTools | TextExpander | ScreenTools | Settings)"]
    QL["QuickLauncher\n(Ctrl+Space Command Palette)"]
    AC["AppController\n(Tray, Clipboard Hook, Lifecycle, Hotkeys)"]
    MM["MacroManager + ActionRegistry + MacroRecorder"]
    AI["AIManager\n(Gemini API Client)"]
    LS["LocalShareServer\n(QHttpServer + QWebSocketServer)"]
    WT["WindowManager\n(Snap Zones, Pin, Opacity)"]
    TE["TextExpanderManager\n(Global Snippet Hook)"]
    ST["ScreenToolManager\n(Color Picker + Windows OCR)"]
    PH["android-companion / Mobile Browser\n(Same Wi-Fi LAN)"]

    UI <--> AC
    QL --> MM
    QL --> WT
    QL --> ST
    QL --> AI
    AC --> MM
    AC --> LS
    AC --> WT
    AC --> TE
    AC --> ST
    AC --> QL
    MM --> AI
    LS <-->|HTTP & WebSocket| PH
```

### Directory Structure

```text
windows-companion/
├── .github/workflows/
│   └── release.yml              # CI build, windeployqt, Inno Setup & GitHub Release
├── lib/
│   ├── QHotkey/                 # Cross-platform global hotkey library
│   └── qrcodegen/               # QR code generator
├── resources/
│   ├── icons/                   # App & module icons
│   ├── styles/style.qss         # Global Qt stylesheet
│   └── modules.json             # Dynamic sidebar module registry
├── src/
│   ├── core/
│   │   ├── Actions/             # ActionRegistry, control flow, script, clipboard & OS actions
│   │   ├── AI/                  # AIManager (macro generation, clipboard transform, Quick Launcher AI)
│   │   ├── AppController/       # Core orchestrator, system tray & clipboard listener
│   │   ├── HotkeyManager/       # Global hotkey registration & shortcut recorder
│   │   ├── LocalShareServer/    # Embedded HTTP/WebSocket server & web UI
│   │   └── Utils/               # App discovery & DPAPI SecureStorage
│   ├── modules/
│   │   ├── MacroManager/        # Macro model, persistence, AI dialog & Live MacroRecorder
│   │   ├── FileShare/           # LAN file upload/download handlers & UI
│   │   ├── ClipboardSync/       # SQLite clipboard history, sync manager & UI
│   │   ├── WindowTools/         # Snap zones, Always-on-Top & opacity manager + UI
│   │   ├── TextExpander/        # System-wide snippet hook + UI
│   │   └── ScreenTools/         # Eyedropper color picker & Windows native OCR + UI
│   └── ui/                      # QuickLauncher, Welcome & Settings views
├── CMakeLists.txt
├── main.cpp
├── mainwindow.cpp / .h / .ui
└── windows-companion.iss        # Inno Setup Windows installer script
```

---

## 🛠 Tech Stack

| Component | Technology |
| :--- | :--- |
| **Desktop App** | C++17, Qt 6 (`Widgets`, `Core`, `Network`, `HttpServer`, `WebSockets`, `Svg`, `Sql`), Win32 APIs, CMake |
| **Android Companion** | Kotlin, Android ([`Kevin-47/android-companion`](https://github.com/Kevin-47/android-companion)) |
| **Installer & CI** | Inno Setup (`windows-companion.iss`) & GitHub Actions (`.github/workflows/release.yml`) |

---

## 🚀 Getting Started

### Download Pre-built Release
- **Windows Desktop Installer / Portable ZIP:** [Download windows-companion (Latest Release)](https://github.com/Kevin-47/windows-companion/releases/latest)
- **Android Companion:** [Download android-companion APK](https://github.com/Kevin-47/android-companion/releases/latest)

### Publishing a New Release (GitHub Actions)
Push a version tag (e.g. `v2.0.0`) or trigger **Build and Release Windows Companion** from the GitHub Actions tab:
```powershell
git tag v2.0.0
git push origin v2.0.0
```
The workflow automatically compiles in Release mode, bundles Qt dependencies via `windeployqt`, generates both the Inno Setup installer (`.exe`) and portable archive (`.zip`), and publishes them to GitHub Releases.

### Build from Source
**Prerequisites:** Qt 6 (`Widgets`, `Network`, `HttpServer`, `WebSockets`, `Svg`, `Sql`), CMake 3.16+, Ninja, and MinGW-w64 or MSVC (C++17).

```powershell
git clone https://github.com/Kevin-47/windows-companion.git
cd windows-companion

cmake -S . -B build -G Ninja -DCMAKE_PREFIX_PATH="C:\Qt\6.8.1\mingw_64"
cmake --build build
```

---

## 🗺 Roadmap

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

## ⚠️ Known Issues
- Phone → PC automatic background clipboard sync is restricted on modern Android/iOS versions; use [`android-companion`](https://github.com/Kevin-47/android-companion) or the web UI's **Push to PC** box.

---

## 👤 Author
- **kevingeorge** — Creator & Maintainer of [`Kevin-47/windows-companion`](https://github.com/Kevin-47/windows-companion)
