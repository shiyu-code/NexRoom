# NexRoom 轻量信令服务端（Node.js）

本服务端提供 WebSocket 信令能力以支持：
- 会议创建/加入/离开与成员入退广播
- 群聊与文件消息在房间内广播
- 音视频开关、静音与屏幕共享状态更新广播
- ping/pong 心跳

默认监听：`ws://localhost:12345`

## 启动

1. 安装依赖：
   ```bash
   npm install
   ```
2. 启动服务端：
   ```bash
   npm start
   ```

启动后，你可以在 NexRoom 客户端中使用相同会议号在多台设备加入，实现跨设备入会与聊天/文件消息互通（媒体流仍为本地预览，后续可接入 WebRTC）。

## 消息协议（与客户端 `NetworkManager` 对齐）

- 入会/退会：客户端发送 `type: "meeting_operation"`，服务端回复 `type: "meeting_response"`，并向房间广播 `participant_joined/participant_left`。
- 聊天：客户端发送 `type: "chat_message"`（`data.message`），服务端广播同类型并补充 `data.from` 与 `data.fromName`。
- 文件：客户端发送 `type: "file_message"`（`data.filePath`），服务端广播同类型并补充 `data.from` 与 `data.fromName`。
- 音视频状态：客户端发送 `type: "av_state"`，服务端转为 `type: "participant_update"` 且 `data.action: "av_state"`。
- 屏幕共享状态：客户端发送 `type: "screen_share"`，服务端转为 `type: "participant_update"` 且 `data.action: "screen_share"`。
- 心跳：客户端发送 `type: "ping"`，服务端回 `type: "pong"`。

## 常见问题

- 客户端默认服务端地址为 `ws://localhost:12345`；若需更换主机或端口，请在设置中修改并重启客户端。
- 服务端为演示用途，使用内存存储房间与成员；生产环境建议持久化、鉴权与限流。