# NexRoom

一个轻量级、现代化的桌面视频会议应用（Qt 5 / C++）。主打“即开即用、稳定可靠”的会议体验，具备会议控制、聊天侧栏、系统托盘集成与主题切换等特性。

**关键词**：Qt Widgets、视频会议 UI、系统托盘、主题管理、CMake、Windows

## 功能特性
- 主界面首页：显示品牌、日期与会议概览，提供“快速会议/加入会议/预定会议/共享屏幕”四个入口按钮。
- 会议页面：左侧视频区域与右侧聊天侧栏并排布局，支持聊天消息与文件展示。
- 控件栏：麦克风、摄像头、屏幕共享、录制、离开会议、聊天开关等控件（按钮样式随主题动态更新）。
- 系统托盘集成：最小化/关闭时可隐藏到托盘，托盘菜单提供“显示主窗口”“退出”操作。
- 设置对话框：主题（浅色/深色/跟随系统）、语言占位、启动与托盘行为、音视频设备与音量、网络端口与自动连接等设定（持久化到 `QSettings`）。
- 主题管理：统一的 `ThemeManager` 管理颜色与样式，支持主题切换信号驱动 UI 实时刷新。
- 启动稳定性优化：避免无窗口时自动退出、移除初始淡出导致透明的问题、主窗口显示后主动 `raise/activateWindow`。

## 架构概览
项目采用模块化分层设计，主要目录与职责如下：

- `src/ui/`
  - `MainWindow`：应用主框架，首页/会议页堆叠、系统托盘、连接关系、动画与主题应用。
  - `MeetingWidget`：会议视频区域与控制栏（音频/视频/共享/录制/离开/聊天）。
  - `ChatWidget`：聊天侧栏，接收/展示消息与文件。
  - `SettingsDialog`：设置页，读写 `QSettings` 并触发主题切换。

- `src/core/`
  - `MeetingManager`：会议核心逻辑的抽象入口，提供聊天消息、文件发送、录制控制、屏幕共享开关等接口，向 UI 发出事件信号（如消息接收）。

- `src/media/`
  - `AudioVideoEngine`、`RecordingManager`：音视频引擎与录制管理的占位实现，便于后续对接真实媒体栈。

- `src/network/`
  - `NetworkManager`：网络层占位，提供基础连接参数（端口、自动连接）管理与后续扩展点。

- `src/utils/`
  - `ThemeManager`：集中管理主题颜色与样式（主窗口、按钮、会议/聊天控件），支持 `themeChanged` 信号用于 UI 动态更新。

### 关键交互与信号
- `MeetingWidget` 的控制信号（如 `audioToggled`、`videoToggled`、`screenShareToggled`、`recordingToggled`、`leaveMeetingRequested`、`chatToggled`）由 `MainWindow` 转发到 `MeetingManager` 或用于切换聊天可见性。
- `MeetingManager` 的聊天/文件接收信号由 `MainWindow` 处理并转交给 `ChatWidget` 展示。
- `ThemeManager::themeChanged` 由 `MainWindow` 监听，触发 `applyCurrentTheme()` 统一刷新样式。
- 托盘图标激活事件用于显示主窗口或处理点击行为。

## 目录结构
```
NexRoom/
├── resources/           # 资源（图标、qrc）
├── src/
│   ├── core/            # 会议逻辑入口（MeetingManager）
│   ├── media/           # 媒体引擎与录制（占位实现）
│   ├── network/         # 网络管理（占位实现）
│   ├── ui/              # 界面层（MainWindow/MeetingWidget/ChatWidget/SettingsDialog）
│   └── utils/           # 公共工具（ThemeManager）
├── translations/        # 语言包（Qt 自带）
├── build/               # 构建输出（可执行、Qt 依赖）
├── CMakeLists.txt
└── README.md
```

## 环境要求
- 操作系统：Windows 10/11
- 工具链：CMake ≥ 3.20、MinGW 或 MSVC（当前示例使用 MinGW）
- Qt 组件：Qt5Core、Qt5Gui、Qt5Widgets、Qt5Multimedia、Qt5MultimediaWidgets、Qt5Network、Qt5WebSockets、Qt5Svg

## 构建与运行
使用 CMake 与 MinGW（示例）：

```
git clone <repo>
cd NexRoom
mkdir build && cd build
cmake -G "MinGW Makefiles" ..
mingw32-make

# 运行（确保依赖 DLL 已在 build 目录内）
./NexRoom.exe
```

提示：如果链接时报 `Permission denied`，通常是可执行正在运行，请结束 `NexRoom.exe` 后重试。

### 开启调试日志（可选）
在 PowerShell 中：
```
$env:QT_DEBUG_PLUGINS=1
$env:QT_LOGGING_RULES='qt.qpa.*=true'
./NexRoom.exe
```

## 使用说明
- 启动后进入首页，四个按钮分别对应：
  - `快速会议`：发起快速会议（UI入口已就绪，后续可接入真实服务）。
  - `加入会议`：加入既有会议（占位逻辑）。
  - `预定会议`：会议日程（占位逻辑）。
  - `共享屏幕`：开启屏幕共享（占位逻辑）。
- 打开右上角“设置”可调整主题/语言、最小化到托盘、音视频设备与音量、网络端口与自动连接。
- 会议页面右侧为聊天侧栏，接收 `MeetingManager` 的消息/文件事件并展示。
- 系统托盘：最小化或关闭时（取决于设置），窗口可隐藏到托盘；右键菜单可“显示主窗口”或“退出”。

## 配置项（QSettings）
- `theme`：`light` / `dark` / `system`（保存时会转换为内部枚举）。
- `minimizeToTray`：是否最小化/关闭时隐藏到托盘，默认 `true`。
- `startup`：是否开机自启（当前为占位）。
- 音视频相关：`micVolume`、`speakerVolume`、设备选择（占位）。
- 网络相关：`serverPort`、`autoConnect`。

## 稳定性与已知问题
- 已修复：
  - 应用在无可见窗口时提前退出的问题（禁用“最后窗口关闭即退出”）。
  - 首次启动页面淡出导致界面透明的问题（初始页不使用动画切换，默认不透明度设为 1.0）。
  - 主窗口显示后主动 `raise()/activateWindow()`，减少被系统压后台的情况。
  - 居中逻辑对 `primaryScreen` 判空，避免极端环境异常。
- 如遇“闪屏结束后界面消失”：
  - 检查系统托盘是否有“NexRoom”图标，右键选择“显示主窗口”。
  - 若无托盘图标，建议开启 Qt 调试日志并反馈日志。

## 开发建议与后续规划
- 媒体栈接入：将 `AudioVideoEngine` 接入实际的音视频 SDK（WebRTC 等），完善设备枚举与采集渲染。
- 会议流程：完善 `MeetingManager` 的状态机（入会/退会/错误处理/重连）。
- UI 优化：分页切换动画更细腻、按钮图标与文案统一、深色主题适配更多控件。
- 国际化与本地化：补齐中文/英文文案与翻译。
- 日志与诊断：启动阶段与会议阶段的文件日志、问题自检（依赖缺失/权限）。

---
如需进一步定制或接入后端服务，请在 `src/core/MeetingManager.*` 与 `src/media/*` 中扩展实现，并在 `MainWindow::setupConnections()` 中追加信号槽转接。欢迎提出需求与改进建议。

## 启用原生 WebRTC（可选，实验性）
当前默认使用桩实现的 PeerConnection，用于打通会议流程与信令，不进行真实媒体传输。若需开启真实音视频通话，可按以下步骤集成原生 WebRTC：

步骤概览（Windows/MSVC 推荐）：
- 准备 WebRTC SDK：获取 MSVC x64 版 `libwebrtc`（或自行编译）；记录头文件与库目录。
- 生成工程：使用 Visual Studio 生成器；在 CMake 中设置 `ENABLE_NATIVE_WEBRTC=ON`，并设置 `WEBRTC_INCLUDE_DIR`、`WEBRTC_LIB_DIR`（可在 CMake GUI/ccmake 中添加为缓存变量）。
- 连接库：在 `CMakeLists.txt` 中根据实际 SDK 名称补齐 `target_link_libraries(NexRoom webrtc.lib ...)` 等条目（文件内已留注释占位）。
- 编译运行：启动时日志会打印 `[WebRTC] Native mode enabled...` 表示启用原生模式；未启用时为 `[WebRTC] Stub mode active...`。

建议路线：
- 先完成“仅音频”的最小可用闭环，再接入视频与屏幕共享。
- PC 与 Track 生命周期请与 `AudioVideoEngine::cleanup()` 保持幂等对称，避免设备句柄残留。


## English Summary

NexRoom is a lightweight desktop video meeting app built with Qt 5 (C++), focused on instant startup and reliable meeting UX. It offers a meeting UI with controls, a chat sidebar, system tray integration, and theme switching.

Features
- Home page with four quick actions: Quick Meeting, Join, Schedule, Screen Share.
- Meeting page with video area and a chat sidebar.
- Control bar with mic/camera/screen share/record/leave/chat toggle; styles react to theme changes.
- System tray integration with configurable minimize-to-tray behavior.
- Settings dialog backed by `QSettings`: theme, language placeholder, startup/tray, A/V devices and volumes, network port and auto-connect.
- Central `ThemeManager` broadcasts `themeChanged` and provides styles for unified theming.
- Startup robustness: avoid accidental transparency or premature exit; ensure the main window raises/activates on show.

Architecture Overview
- `src/ui/`: MainWindow, MeetingWidget, ChatWidget, SettingsDialog.
- `src/core/`: MeetingManager (meeting logic abstraction, signals for UI).
- `src/media/`: AudioVideoEngine, RecordingManager (placeholders, ready for SDK integration).
- `src/network/`: NetworkManager (basic config and extension points).
- `src/utils/`: ThemeManager (central styles and theme signal).

Build & Run (Windows + MinGW)
```
git clone <repo>
cd NexRoom
mkdir build && cd build
cmake -G "MinGW Makefiles" ..
mingw32-make
./NexRoom.exe
```
Tip: If you see `Permission denied` during link, ensure `NexRoom.exe` is not running.

Usage
- Launch to the Home page and pick an action.
- Open Settings to configure theme and tray behavior, A/V and network settings.
- On the Meeting page, use the control bar and chat sidebar.
- System tray menu provides Show Window and Exit.

Configuration (`QSettings`)
- `theme`: `light`/`dark`/`system`.
- `minimizeToTray`: default `true`.
- `startup`: placeholder.
- A/V volumes and devices (placeholders).
- Network `serverPort` and `autoConnect`.

Status & Next Steps
- UI and core flow are in place; theming and tray behavior are reactive and configurable.
- Media and network layers are placeholders pending SDK/service integration.
- Planned: WebRTC integration, meeting state machine, refined animations, i18n, file logging.

For the full English documentation, see `README_EN.md`.
