const WebSocket = require('ws');

// In-memory room store: meetingId -> Map(userId, { ws, name })
const rooms = new Map();

function getRoom(meetingId) {
  if (!rooms.has(meetingId)) rooms.set(meetingId, new Map());
  return rooms.get(meetingId);
}

function broadcastToRoom(meetingId, messageObj, exceptUserId = null) {
  const room = rooms.get(meetingId);
  if (!room) return;
  const payload = JSON.stringify(messageObj);
  for (const [uid, info] of room.entries()) {
    if (exceptUserId && uid === exceptUserId) continue;
    try {
      info.ws.send(payload);
    } catch (e) {
      // Ignore send errors
    }
  }
}

function now() {
  return Date.now();
}

const PORT = process.env.PORT ? parseInt(process.env.PORT, 10) : 12345;
const wss = new WebSocket.Server({ port: PORT });
console.log(`[SignalServer] Listening on ws://localhost:${PORT}`);

wss.on('connection', (ws) => {
  console.log('[SignalServer] Client connected');
  ws._userId = null;
  ws._userName = null;
  ws._meetingId = null;

  ws.on('message', (raw) => {
    let msg;
    try {
      msg = JSON.parse(raw);
    } catch (e) {
      return; // ignore invalid JSON
    }

    const { type, from, to, data } = msg || {};

    if (type === 'meeting_operation') {
      const { meetingId, userId, userName, action } = data || {};
      if (!meetingId || !userId || !action) return;

      const room = getRoom(meetingId);
      if (action === 'create' || action === 'join') {
        // track connection
        room.set(userId, { ws, name: userName || userId });
        ws._userId = userId;
        ws._userName = userName || userId;
        ws._meetingId = meetingId;

        console.log(`[SignalServer] ${action} meeting`, meetingId, 'user', userId, 'name', ws._userName, 'room size', room.size);

        // ack to requester
        ws.send(JSON.stringify({
          type: 'meeting_response',
          from: 'server',
          to: userId,
          timestamp: now(),
          data: {
            status: 'success',
            action,
            meetingId
          }
        }));

        // Replay existing participants to the NEW joiner so其立刻感知现有人列表
        // 这能保证客户端在不依赖聊天消息的情况下立即渲染远端视频窗格
        try {
          for (const [uid, info] of room.entries()) {
            if (uid === userId) continue; // 跳过自己
            ws.send(JSON.stringify({
              type: 'participant_joined',
              from: uid,
              to: userId,
              timestamp: now(),
              data: {
                participantId: uid,
                participantName: info?.name || uid,
                action: 'joined'
              }
            }));
          }
        } catch (e) {
          // 忽略单个发送失败
        }

        // notify others
        broadcastToRoom(meetingId, {
          type: 'participant_joined',
          from: userId,
          to: '',
          timestamp: now(),
          data: {
            participantId: userId,
            participantName: ws._userName,
            action: 'joined'
          }
        }, exceptUserId = userId);
      } else if (action === 'leave') {
        const info = room.get(userId);
        const name = info?.name || userId;
        if (room.has(userId)) room.delete(userId);
        if (room.size === 0) rooms.delete(meetingId);

        console.log('[SignalServer] leave meeting', meetingId, 'user', userId, 'name', name, 'room size', room.size || 0);

        // ack
        ws.send(JSON.stringify({
          type: 'meeting_response',
          from: 'server',
          to: userId,
          timestamp: now(),
          data: {
            status: 'success',
            action: 'leave',
            meetingId
          }
        }));

        // notify others
        broadcastToRoom(meetingId, {
          type: 'participant_left',
          from: userId,
          to: '',
          timestamp: now(),
          data: {
            participantId: userId,
            participantName: name,
            action: 'left'
          }
        }, exceptUserId = userId);
      }
      return;
    }

    // Ensure known meeting context for routing
    const meetingId = data?.meetingId || ws._meetingId;
    if (!meetingId) return;

    const room = rooms.get(meetingId);
    const senderName = room?.get(from)?.name || ws._userName || from;

    if (type === 'chat_message') {
      console.log('[SignalServer] chat_message meeting', meetingId, 'from', from, 'name', senderName, 'text', data?.message || '', 'room size', room ? room.size : 0);
      const out = {
        type: 'chat_message',
        from,
        to: '',
        timestamp: now(),
        data: {
          meetingId,
          from: from,
          fromName: senderName,
          message: data?.message || '',
          timestamp: now()
        }
      };
      broadcastToRoom(meetingId, out);
      return;
    }

    if (type === 'file_message') {
      const out = {
        type: 'file_message',
        from,
        to: '',
        timestamp: now(),
        data: {
          meetingId,
          from: from,
          fromName: senderName,
          filePath: data?.filePath || '',
          timestamp: now()
        }
      };
      broadcastToRoom(meetingId, out);
      return;
    }

    if (type === 'av_state') {
      const out = {
        type: 'participant_update',
        from,
        to: '',
        timestamp: now(),
        data: {
          meetingId,
          participantId: from,
          participantName: senderName,
          action: 'av_state',
          audioEnabled: !!data?.audioEnabled,
          videoEnabled: !!data?.videoEnabled,
          audioMuted: !!data?.audioMuted
        }
      };
      broadcastToRoom(meetingId, out, exceptUserId = from);
      return;
    }

    if (type === 'screen_share') {
      const out = {
        type: 'participant_update',
        from,
        to: '',
        timestamp: now(),
        data: {
          meetingId,
          participantId: from,
          participantName: senderName,
          action: 'screen_share',
          screenSharing: !!data?.screenSharing
        }
      };
      broadcastToRoom(meetingId, out, exceptUserId = from);
      return;
    }

    // Minimal WebRTC signaling passthrough
    if (type === 'webrtc_offer' || type === 'webrtc_answer' || type === 'webrtc_candidate') {
      const targetId = data?.targetId || to || '';
      const payload = {
        type,
        from,
        to: targetId,
        timestamp: now(),
        data: {
          meetingId,
          from: from,
          fromName: senderName,
          targetId,
          sdp: data?.sdp || undefined,
          candidate: data?.candidate || undefined
        }
      };

      if (targetId && room?.has(targetId)) {
        try { room.get(targetId).ws.send(JSON.stringify(payload)); } catch (e) {}
      } else {
        // Fallback: broadcast in room if target not specified or missing
        broadcastToRoom(meetingId, payload, exceptUserId = from);
      }
      return;
    }

    if (type === 'ping') {
      ws.send(JSON.stringify({
        type: 'pong',
        from: 'server',
        to: from || '',
        timestamp: now(),
        data: { timestamp: data?.timestamp || now() }
      }));
      return;
    }
  });

  ws.on('close', () => {
    const meetingId = ws._meetingId;
    const userId = ws._userId;
    if (meetingId && userId) {
      const room = rooms.get(meetingId);
      const name = room?.get(userId)?.name || userId;
      if (room?.has(userId)) room.delete(userId);
      if (room && room.size === 0) rooms.delete(meetingId);

      console.log('[SignalServer] ws close. meeting', meetingId, 'user', userId, 'name', name, 'room size', room ? room.size : 0);

      broadcastToRoom(meetingId, {
        type: 'participant_left',
        from: userId,
        to: '',
        timestamp: now(),
        data: {
          participantId: userId,
          participantName: name,
          action: 'left'
        }
      }, exceptUserId = userId);
    }
  });
});