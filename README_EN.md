# NexRoom

Instant video rooms that feel next-door. One click, stable UX, and unified theming. NexRoom is a lightweight desktop video meeting app built with Qt 5 (C++), designed for fast startup, reliable behavior, and clean UI architecture.

## Features
- Home page with four quick actions: Quick Meeting, Join, Schedule, Screen Share.
- Meeting page with a video area and a chat sidebar.
- Control bar: mic, camera, screen share, recording, leave, chat toggle; button styles react to theme changes.
- System tray integration: configurable minimize-to-tray behavior with a tray menu (Show Window, Exit).
- Settings dialog backed by `QSettings`: theme (light/dark/system), language placeholder, startup/tray behavior, A/V devices and volumes, network port and auto-connect.
- Central `ThemeManager`: unified color/styles, emits `themeChanged` to refresh UI live.
- Startup robustness: avoid accidental transparency or premature exit; ensure main window raises/activates when shown.

## Architecture Overview
- `src/ui/`
  - `MainWindow`: app frame, stacked pages (home/meeting), tray, connections, animations, and theme application.
  - `MeetingWidget`: video area and meeting controls.
  - `ChatWidget`: chat sidebar for messages/files.
  - `SettingsDialog`: settings UI that reads/writes `QSettings` and triggers theme changes.

- `src/core/`
  - `MeetingManager`: meeting logic abstraction, interfaces for chat/file/record/share, emits UI-facing signals.

- `src/media/`
  - `AudioVideoEngine`, `RecordingManager`: placeholders ready for integration with a real media SDK.

- `src/network/`
  - `NetworkManager`: basic config and extension points for connectivity.

- `src/utils/`
  - `ThemeManager`: central theming (colors/stylesheets) with `themeChanged` signal.

## Project Structure
```
NexRoom/
├── resources/           # assets (icons, qrc)
├── src/
│   ├── core/            # meeting logic (MeetingManager)
│   ├── media/           # media engine & recording (placeholders)
│   ├── network/         # network manager (placeholders)
│   ├── ui/              # UI (MainWindow/MeetingWidget/ChatWidget/SettingsDialog)
│   └── utils/           # shared utils (ThemeManager)
├── translations/        # Qt translations
├── build/               # build output (exe, Qt DLLs)
├── CMakeLists.txt
└── README.md
```

## Requirements
- OS: Windows 10/11
- Toolchain: CMake ≥ 3.20, MinGW or MSVC (example uses MinGW)
- Qt: Qt5Core, Qt5Gui, Qt5Widgets, Qt5Multimedia, Qt5MultimediaWidgets, Qt5Network, Qt5WebSockets, Qt5Svg

## Build & Run (Windows + MinGW)
```
git clone <repo>
cd NexRoom
mkdir build && cd build
cmake -G "MinGW Makefiles" ..
mingw32-make
./NexRoom.exe
```
Tip: If you see `Permission denied` during link, make sure `NexRoom.exe` is not running.

## Build & Run (macOS + Clang)
Requirements:
- Xcode command line tools
- Qt 5.15 (installed via official installer or Homebrew)

Option A: Use the helper script
```
chmod +x scripts/run-macos-debug.sh
./scripts/run-macos-debug.sh
```

Option B: Manual steps
```
mkdir -p build-macos && cd build-macos
cmake -G "Unix Makefiles" -DCMAKE_BUILD_TYPE=Debug ..
cmake --build . -- -j8
macdeployqt NexRoom.app -verbose=2
open NexRoom.app
```

Notes:
- Microphone/camera permissions are declared in `Info.plist` via `NSMicrophoneUsageDescription` and `NSCameraUsageDescription`.
- The build runs `macdeployqt` after build (if found) to copy Qt frameworks/plugins into the `.app` bundle.
- If Qt is installed via Homebrew, ensure `macdeployqt` is on PATH (e.g., `/opt/homebrew/opt/qt@5/bin`).

## Usage
- Start at the Home page and choose an action.
- Open Settings to configure theme, tray behavior, A/V, and network settings.
- On the Meeting page, use the control bar; toggle the chat sidebar as needed.
- Use the system tray menu to Show Window or Exit.

## Configuration (`QSettings`)
- `theme`: `light` / `dark` / `system`.
- `minimizeToTray`: whether to hide to tray on minimize/close (default `true`).
- `startup`: placeholder.
- A/V volumes and devices (placeholders).
- Network: `serverPort`, `autoConnect`.

## Stability & Known Issues
- Fixed:
  - No premature exit when there is no visible window.
  - Avoid initial fade-out that caused transparency on first load.
  - After show, `raise()`/`activateWindow()` improves foreground behavior.
  - Safer window centering with `primaryScreen` null checks.
- If UI seems missing after splash:
  - Check the system tray for the NexRoom icon and choose Show Window.
  - If the tray icon is missing, enable Qt debug logs and share the output.

## Development Roadmap
- Media: integrate a real A/V SDK (e.g., WebRTC), device enumeration and rendering.
- Meetings: strengthen `MeetingManager` state machine (join/leave/errors/retry).
- UI: refine page transition animations, iconography, and dark theme coverage.
- i18n/l10n: complete English/Chinese texts and translations.
- Logging/diagnostics: file logs during startup/meeting, dependency/permissions self-check.

---
To customize or integrate backend services, extend `src/core/MeetingManager.*` and `src/media/*`, then hook signals/slots in `MainWindow::setupConnections()`.

## Enable Native WebRTC (optional, experimental)
By default, PeerConnection is a stub used to validate meeting flow and signaling without real media transport. To enable actual audio/video calls, integrate native WebRTC:

Recommended (Windows/MSVC):
- Prepare the WebRTC SDK (prebuilt MSVC x64 or build from source). Note `WEBRTC_INCLUDE_DIR` and `WEBRTC_LIB_DIR`.
- Generate with Visual Studio generator; set `ENABLE_NATIVE_WEBRTC=ON` and provide `WEBRTC_INCLUDE_DIR`/`WEBRTC_LIB_DIR` via CMake cache (GUI/ccmake).
- Link libraries: in `CMakeLists.txt`, add the actual SDK libs to `target_link_libraries(NexRoom ...)` (placeholders are commented in the file).
- Run: on startup you should see `[WebRTC] Native mode enabled...` in logs. If disabled, you'll see `[WebRTC] Stub mode active...`.

Guidance:
- Start with audio-only minimum viable loop, then add video and screen share.
- Keep PC/track lifecycle symmetric with `AudioVideoEngine::cleanup()` to avoid dangling device handles.