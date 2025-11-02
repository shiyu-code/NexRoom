# NexRoom

一个用 C++ 与 Qt 5 构建的轻量、现代的桌面视频会议应用。项目聚焦“即开即用、稳定可靠”的会议体验，具备会议管理、信令对接、本地媒体预览、系统托盘与主题切换等能力，并为后续接入原生 WebRTC 做好了架构与构建脚手架。

关键词：Qt 5、C++17、WebSocket、WebRTC（预留）、CMake、Windows 桌面

## 当前状态
- 会议流程与信令通路已打通：客户端可与信令服务器交换 `offer/answer/ice-candidate` 消息。
- 本地音视频预览就绪：基于 `QtMultimedia`，可枚举/选择设备并预览。
- 资源管理稳定：针对频繁入会/离会、窗口开合的内存与句柄泄露进行治理。
- WebRTC 连接为桩实现（Stub）：`PeerConnectionManager` 目前未集成 `libwebrtc`，暂不具备真实端到端音视频传输能力。

下一步工作是集成 `libwebrtc` 实现音视频通话（推荐先打通“仅音频”）。

## 功能特性
- 会议管理：创建/加入/离开会议；会中状态同步与基础控制。
- 信令系统：基于 WebSocket 与后端服务器进行 WebRTC 信令交互。
- 本地媒体：摄像头/麦克风设备枚举与预览，开关与音量设置。
- UI 框架：主页入口、会议窗口（视频区 + 聊天侧栏 + 控制栏）、设置对话框（主题/设备/网络）。
- 主题与托盘：浅色/深色/系统主题切换；最小化到托盘与托盘菜单。

## 效果展示
![头像](resources/主界面效果.png)

## 架构概览

```mermaid
graph TD
  %% 简化版：避免特殊形状/HTML/多标签，提升兼容性
  subgraph UI
    A[MainWindow]
    B[MeetingWindow]
    C[JoinMeetingDialog]
    D[SettingsDialog]
  end

  subgraph Core
    E[MeetingManager]
  end

  subgraph Media
    F[AudioVideoEngine]
    G[PeerConnectionManager - Native]
  end

  subgraph Network
    H[NetworkManager]
    I[Signaling Server]
  end

  A --> E
  B --> E
  C --> E
  D --> E

  E --> F
  E --> G
  E --> H

  F --> B
  G --> B

  H --> I
  I --> H

  G --> E
  E --> H
```

如若渲染环境不支持 Mermaid，可参考如下 ASCII 结构示意：

```
[UI]
  MainWindow, MeetingWindow, JoinMeetingDialog, SettingsDialog
        │ (交互)
        ▼
  MeetingManager (Core)
   │           │             │
   ▼           ▼             ▼
AudioVideoEngine   PeerConnectionManager   NetworkManager
   │(本地预览)           │(远端媒体)          │(WebSocket)
   ▼                    ▼                  ▼
MeetingWindow      MeetingWindow      Signaling Server
```

### 信令时序图（Mermaid）

```mermaid
sequenceDiagram
  participant UI as UI
  participant MM as MeetingManager
  participant PCM as PeerConnectionManager
  participant NM as NetworkManager
  participant SS as Signaling Server
  participant RP as Remote Peer

  UI->>MM: 加入会议
  MM->>PCM: 创建本地 PeerConnection
  PCM-->>MM: localOfferReady(SDP)
  MM->>NM: sendOffer(SDP)
  NM->>SS: offer(roomId, SDP)
  SS-->>RP: offer(roomId, SDP)

  RP-->>SS: answer(roomId, SDP)
  SS-->>NM: answer(roomId, SDP)
  NM-->>MM: onRemoteAnswer(SDP)
  MM-->>PCM: setRemoteAnswer(SDP)

  PCM-->>MM: localIceCandidate(candidate)
  MM-->>NM: sendIce(candidate)
  NM-->>SS: ice(roomId, candidate)
  SS-->>RP: ice(roomId, candidate)

  RP-->>SS: ice(roomId, candidate)
  SS-->>NM: ice(roomId, candidate)
  NM-->>MM: onRemoteIce(candidate)
  MM-->>PCM: addRemoteIce(candidate)
```

### 兼容版架构图（纯平面，无子图）

```mermaid
graph TD
  A[MainWindow] --> E[MeetingManager]
  B[MeetingWindow] --> E
  C[JoinMeetingDialog] --> E
  D[SettingsDialog] --> E

  E --> F[AudioVideoEngine]
  E --> G[PeerConnectionManager - Native]
  E --> H[NetworkManager]

  F --> B
  G --> B

  H --> I[Signaling Server]
  I --> H

  G --> E
  E --> H
```

### 核心模块职责
- UI 层（`src/ui`）
  - `MainWindow`/`MeetingWindow`/`SettingsDialog` 等界面组件与交互逻辑。
  - 用户动作经由 `MeetingManager` 下发到媒体/网络层。
- 核心层（`src/core`）
  - `MeetingManager`：统一调度与状态机，协调信令与媒体模块。
- 媒体层（`src/media`）
  - `AudioVideoEngine`：本地音视频设备管理与预览（基于 QtMultimedia）。
  - `PeerConnectionManager`：WebRTC 对等连接抽象；`NativePeerConnectionManager` 提供原生模式/桩模式运行时提示与后续对接点。
- 网络层（`src/network`）
  - `NetworkManager`：与信令服务器建立 WebSocket 连接，收发会控/信令消息。

## 技术栈
- 框架与语言：Qt 5.15.x、C++17
- 构建系统：CMake（支持 MinGW 与 MSVC；推荐 MSVC 以对接 WebRTC）
- 信令：`QWebSocket`（WebSocket）
- 媒体（本地）：`QtMultimedia`
- 实时通信（计划）：`libwebrtc`（通过 `ENABLE_NATIVE_WEBRTC` 切换）
- 平台：Windows 10/11（当前主要开发/测试平台；具备跨平台潜力）

## 目录结构
```
NexRoom/
├── resources/           # 资源（图标、qrc）
├── server/              # Node.js 信令服务器（开发与联调用）
├── src/
│   ├── core/            # 会议逻辑（MeetingManager）
│   ├── media/           # 本地媒体与 PeerConnection 管理
│   ├── network/         # 信令与网络
│   ├── ui/              # UI 视图与交互
│   └── utils/           # 公共工具（ThemeManager 等）
├── translations/        # 语言包
├── CMakeLists.txt
└── README.md
```

## 构建与运行

### 1) 准备环境
- Qt 5.15.2（或兼容版本），配置好对应的工具链环境变量。
- CMake ≥ 3.16。
- 编译器：
  - Windows：MSVC 2019/2022（推荐）或 MinGW；
  - 其他平台：Clang/GCC（未重点验证）。

### 2) 构建客户端（示例：MSVC）
```
git clone <repo>
cd NexRoom
cmake -S . -B build-msvc-x64 -G "Visual Studio 17 2022" -A x64
cmake --build build-msvc-x64 --config Release
```

注：若使用 MinGW，请改用 `-G "MinGW Makefiles"` 并以 `mingw32-make` 构建。

### 4) macOS 构建与运行（Clang + Qt5）
前置条件：
- 安装 Xcode 命令行工具
- 安装 Qt 5.15（官方安装器或 Homebrew）

方式一：使用脚本
```
chmod +x scripts/run-macos-debug.sh
./scripts/run-macos-debug.sh
```

方式二：手动构建
```
mkdir -p build-macos && cd build-macos
cmake -G "Unix Makefiles" -DCMAKE_BUILD_TYPE=Debug ..
cmake --build . -- -j8
macdeployqt NexRoom.app -verbose=2
open NexRoom.app
```

说明：
- `Info.plist` 已声明麦克风与摄像头权限（`NSMicrophoneUsageDescription`、`NSCameraUsageDescription`）。
- 构建后若找到 `macdeployqt`，会自动将 Qt 框架与插件部署到 `.app` 包内。
- 若通过 Homebrew 安装 Qt，请确保 `macdeployqt` 在 PATH（如 `/opt/homebrew/opt/qt@5/bin`）。

### 3) 启动信令服务器（本地联调）
```
cd server
npm install
npm start
```
默认监听 `ws://localhost:12345`。

### 5) 运行客户端
- 在“设置”中确认信令服务器地址；
- 启动两个客户端实例，用相同会议 ID 创建/加入会议，验证信令往返；
- 当前不具备真实媒体传输，远端画面为占位（桩实现）。

## 启用原生 WebRTC（可选，实验性）
默认使用桩实现的 PeerConnection 以保证流程与信令可验证；要启用真实音视频传输：

- 准备 WebRTC SDK：获取 MSVC x64 版 `libwebrtc`（或自行编译）。
- 以 MSVC 生成工程，并设置 CMake 选项：`ENABLE_NATIVE_WEBRTC=ON`。
- 配置头/库路径：`WEBRTC_INCLUDE_DIR`、`WEBRTC_LIB_DIR`（可用 CMake GUI/ccmake 设置缓存变量）。
- 在 `CMakeLists.txt` 中补齐实际库名到 `target_link_libraries(NexRoom ...)`（已留占位注释）。
- 运行时日志将打印：原生模式 `[WebRTC] Native mode enabled...`；桩模式 `[WebRTC] Stub mode active...`。

建议路线：先打通“仅音频”，再接入视频与屏幕共享；确保与 `AudioVideoEngine::cleanup()` 的资源释放对称与幂等。

## 使用说明
- 主页入口：快速会议 / 加入会议 / 预定会议 / 共享屏幕（部分为占位）。
- 会议窗口：视频区域 + 控制栏（麦克风/摄像头/共享/录制/离开/聊天）+ 聊天侧栏。
- 设置页面：主题（浅/深/系统）、设备选择与音量、网络配置（信令地址等）。
- 托盘行为：可配置最小化到托盘、托盘菜单“显示窗口/退出”。

## 稳定性与诊断
- 已处理：无窗口时提前退出、首启透明问题、显示后 `raise/activateWindow`、居中判空等。
- 若链接时报 `Permission denied`：多为可执行正在运行，请退出后重试。
- 调试日志：
```
$env:QT_DEBUG_PLUGINS=1
$env:QT_LOGGING_RULES='qt.qpa.*=true'
```

## 路线图（Roadmap）
- 里程碑 A（音频）：集成 `libwebrtc`，打通端到端音频通话与静音控制。
- 里程碑 B（视频）：接入视频轨与远端渲染，完善设备与编码配置。
- 里程碑 C（增强）：屏幕共享、录制、TURN/NAT、弱网与重连、错误处理与日志。

---
如需二次开发或接入自有后端，可从 `src/core/MeetingManager.*` 与 `src/media/*` 扩展，并在 `MainWindow::setupConnections()` 中追加信号/槽对接。

## 运行指南（统一运行目录）

- 构建后，二进制会部署到统一的 `run` 目录：
  - MSVC：`run/msvc/<配置>`（例如 `run/msvc/Debug`）
  - MinGW：`run/mingw`
- 为简化启动和调试插件加载，提供了脚本：
  - 启动 MSVC Debug：`powershell -ExecutionPolicy Bypass -File scripts/run-msvc-debug.ps1`
  - 启动 MinGW Debug：`powershell -ExecutionPolicy Bypass -File scripts/run-mingw-debug.ps1`
  - 如需输出 Qt 插件加载日志，加入 `-PluginDebug` 参数，例如：
    - `powershell -ExecutionPolicy Bypass -File scripts/run-msvc-debug.ps1 -PluginDebug`
    - `powershell -ExecutionPolicy Bypass -File scripts/run-mingw-debug.ps1 -PluginDebug`

说明：不同工具链的 Qt 运行库不可混用，统一目录采用“按工具链分隔”的布局以避免崩溃或不兼容。