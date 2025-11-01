#include "NetworkManager.h"

#include <QJsonObject>
#include <QJsonDocument>
#include <QDateTime>
#include <QDebug>
#include <QNetworkRequest>
#include <QNetworkReply>
#include <QUrl>

NetworkManager::NetworkManager(QObject *parent)
    : QObject(parent)
    , m_webSocket(nullptr)
    , m_connectionState(ConnectionState::Disconnected)
    , m_reconnectAttempts(0)
    , m_maxReconnectAttempts(5)
    , m_lastPingTime(0)
    , m_currentPing(0)
    , m_uploadSpeed(0.0)
    , m_downloadSpeed(0.0)
    , m_networkManager(nullptr)
{
    // Initialize timers
    m_reconnectTimer = new QTimer(this);
    m_reconnectTimer->setSingleShot(true);
    connect(m_reconnectTimer, &QTimer::timeout, this, &NetworkManager::onReconnectTimer);

    m_pingTimer = new QTimer(this);
    connect(m_pingTimer, &QTimer::timeout, this, &NetworkManager::onPingTimer);

    m_networkStatsTimer = new QTimer(this);
    connect(m_networkStatsTimer, &QTimer::timeout, this, &NetworkManager::onNetworkStatsTimer);

    // Initialize network manager
    m_networkManager = new QNetworkAccessManager(this);
}

NetworkManager::~NetworkManager()
{
    disconnectFromServer();
}

bool NetworkManager::connectToServer(const QString &serverUrl)
{
    if (m_connectionState == ConnectionState::Connected || 
        m_connectionState == ConnectionState::Connecting) {
        return false;
    }

    m_serverUrl = serverUrl;
    m_connectionState = ConnectionState::Connecting;
    emit connectionStateChanged(m_connectionState);

    // Create WebSocket connection
    if (m_webSocket) {
        m_webSocket->deleteLater();
    }

    m_webSocket = new QWebSocket(QString(), QWebSocketProtocol::VersionLatest, this);
    
    connect(m_webSocket, &QWebSocket::connected, this, &NetworkManager::onWebSocketConnected);
    connect(m_webSocket, &QWebSocket::disconnected, this, &NetworkManager::onWebSocketDisconnected);
    connect(m_webSocket, QOverload<QAbstractSocket::SocketError>::of(&QWebSocket::error),
            this, &NetworkManager::onWebSocketError);
    connect(m_webSocket, &QWebSocket::textMessageReceived, this, &NetworkManager::onWebSocketMessageReceived);

    // Connect to server
    qInfo() << "[Network] Attempting WebSocket connection to" << serverUrl;
    QUrl url(serverUrl);
    m_webSocket->open(url);

    return true;
}

void NetworkManager::disconnectFromServer()
{
    stopReconnection();
    stopNetworkMonitoring();

    if (m_webSocket && m_webSocket->state() == QAbstractSocket::ConnectedState) {
        // Send leave meeting message if in a meeting
        if (!m_currentMeetingId.isEmpty()) {
            QJsonObject data;
            data["meetingId"] = m_currentMeetingId;
            data["userId"] = m_currentUserId;
            // Align with server protocol: use meeting_operation with action "leave"
            data["action"] = "leave";
            sendMessage("meeting_operation", data);
        }

        m_webSocket->close();
    }

    m_connectionState = ConnectionState::Disconnected;
    emit connectionStateChanged(m_connectionState);
}

bool NetworkManager::isConnected() const
{
    return m_connectionState == ConnectionState::Connected;
}

ConnectionState NetworkManager::getConnectionState() const
{
    return m_connectionState;
}

bool NetworkManager::createMeeting(const QString &meetingId, const QString &userId, const QString &userName)
{
    if (!isConnected()) {
        return false;
    }

    m_currentMeetingId = meetingId;
    m_currentUserId = userId;
    m_currentUserName = userName;

    QJsonObject data;
    data["meetingId"] = meetingId;
    data["userId"] = userId;
    data["userName"] = userName;
    data["action"] = "create";

    sendMessage("meeting_operation", data);
    return true;
}

bool NetworkManager::joinMeeting(const QString &meetingId, const QString &userId, const QString &userName)
{
    if (!isConnected()) {
        return false;
    }

    m_currentMeetingId = meetingId;
    m_currentUserId = userId;
    m_currentUserName = userName;

    QJsonObject data;
    data["meetingId"] = meetingId;
    data["userId"] = userId;
    data["userName"] = userName;
    data["action"] = "join";

    sendMessage("meeting_operation", data);
    return true;
}

bool NetworkManager::leaveMeeting()
{
    if (!isConnected() || m_currentMeetingId.isEmpty()) {
        return false;
    }

    QJsonObject data;
    data["meetingId"] = m_currentMeetingId;
    data["userId"] = m_currentUserId;
    data["action"] = "leave";

    sendMessage("meeting_operation", data);

    m_currentMeetingId.clear();
    m_currentUserId.clear();
    m_currentUserName.clear();

    return true;
}

void NetworkManager::sendChatMessage(const QString &message)
{
    if (!isConnected() || m_currentMeetingId.isEmpty()) {
        return;
    }

    QJsonObject data;
    data["meetingId"] = m_currentMeetingId;
    data["message"] = message;
    data["timestamp"] = QDateTime::currentMSecsSinceEpoch();
    qInfo() << "[Chat] Sending chat_message"
            << "meeting" << m_currentMeetingId
            << "from" << m_currentUserId
            << "text" << message;
    sendMessage("chat_message", data);
}

void NetworkManager::sendFileMessage(const QString &filePath)
{
    if (!isConnected() || m_currentMeetingId.isEmpty()) {
        return;
    }

    QJsonObject data;
    data["meetingId"] = m_currentMeetingId;
    data["filePath"] = filePath;
    data["timestamp"] = QDateTime::currentMSecsSinceEpoch();

    sendMessage("file_message", data);
}

void NetworkManager::sendAudioVideoState(bool audioEnabled, bool videoEnabled, bool audioMuted)
{
    if (!isConnected() || m_currentMeetingId.isEmpty()) {
        return;
    }

    QJsonObject data;
    data["meetingId"] = m_currentMeetingId;
    data["audioEnabled"] = audioEnabled;
    data["videoEnabled"] = videoEnabled;
    data["audioMuted"] = audioMuted;

    sendMessage("av_state", data);
}

void NetworkManager::sendScreenShareState(bool sharing)
{
    if (!isConnected() || m_currentMeetingId.isEmpty()) {
        return;
    }

    QJsonObject data;
    data["meetingId"] = m_currentMeetingId;
    data["screenSharing"] = sharing;

    sendMessage("screen_share", data);
}

void NetworkManager::sendParticipantUpdate(const QString &participantId, const QJsonObject &data)
{
    if (!isConnected() || m_currentMeetingId.isEmpty()) {
        return;
    }

    QJsonObject messageData = data;
    messageData["meetingId"] = m_currentMeetingId;
    messageData["participantId"] = participantId;

    sendMessage("participant_update", messageData);
}

QString NetworkManager::getServerUrl() const
{
    return m_serverUrl;
}

QString NetworkManager::getCurrentMeetingId() const
{
    return m_currentMeetingId;
}

QString NetworkManager::getCurrentUserId() const
{
    return m_currentUserId;
}

int NetworkManager::getPing() const
{
    return m_currentPing;
}

double NetworkManager::getUploadSpeed() const
{
    return m_uploadSpeed;
}

double NetworkManager::getDownloadSpeed() const
{
    return m_downloadSpeed;
}

void NetworkManager::startNetworkMonitoring()
{
    if (isConnected()) {
        m_pingTimer->start(5000); // Ping every 5 seconds
        m_networkStatsTimer->start(10000); // Update stats every 10 seconds
    }
}

void NetworkManager::stopNetworkMonitoring()
{
    m_pingTimer->stop();
    m_networkStatsTimer->stop();
}

void NetworkManager::onWebSocketConnected()
{
    qDebug() << "WebSocket connected to:" << m_serverUrl;
    
    m_connectionState = ConnectionState::Connected;
    m_reconnectAttempts = 0;
    
    emit connectionStateChanged(m_connectionState);
    
    startNetworkMonitoring();
}

void NetworkManager::onWebSocketDisconnected()
{
    qDebug() << "WebSocket disconnected";
    
    stopNetworkMonitoring();
    
    if (m_connectionState != ConnectionState::Disconnected) {
        m_connectionState = ConnectionState::Disconnected;
        emit connectionStateChanged(m_connectionState);
        
        // Start reconnection if not intentionally disconnected
        startReconnection();
    }
}

void NetworkManager::onWebSocketError(QAbstractSocket::SocketError error)
{
    QString errorString;
    switch (error) {
    case QAbstractSocket::ConnectionRefusedError:
        errorString = tr("Connection refused");
        break;
    case QAbstractSocket::RemoteHostClosedError:
        errorString = tr("Remote host closed connection");
        break;
    case QAbstractSocket::HostNotFoundError:
        errorString = tr("Host not found");
        break;
    case QAbstractSocket::SocketTimeoutError:
        errorString = tr("Connection timeout");
        break;
    case QAbstractSocket::NetworkError:
        errorString = tr("Network error");
        break;
    default:
        errorString = tr("Unknown network error");
        break;
    }
    
    qDebug() << "WebSocket error:" << errorString;
    
    m_connectionState = ConnectionState::Error;
    emit connectionStateChanged(m_connectionState);
    emit networkError(errorString);
    
    startReconnection();
}

void NetworkManager::onWebSocketMessageReceived(const QString &message)
{
    QJsonParseError error;
    QJsonDocument doc = QJsonDocument::fromJson(message.toUtf8(), &error);
    
    if (error.error != QJsonParseError::NoError) {
        qDebug() << "Failed to parse JSON message:" << error.errorString();
        return;
    }
    
    QJsonObject obj = doc.object();
    
    NetworkMessage networkMessage;
    networkMessage.type = obj["type"].toString();
    networkMessage.from = obj["from"].toString();
    networkMessage.to = obj["to"].toString();
    networkMessage.data = obj["data"].toObject();
    networkMessage.timestamp = obj["timestamp"].toVariant().toLongLong();
    
    handleMessage(networkMessage);
}

void NetworkManager::onReconnectTimer()
{
    if (m_reconnectAttempts < m_maxReconnectAttempts) {
        m_reconnectAttempts++;
        qDebug() << "Reconnection attempt" << m_reconnectAttempts << "of" << m_maxReconnectAttempts;
        
        m_connectionState = ConnectionState::Reconnecting;
        emit connectionStateChanged(m_connectionState);
        
        connectToServer(m_serverUrl);
    } else {
        qDebug() << "Max reconnection attempts reached";
        m_connectionState = ConnectionState::Error;
        emit connectionStateChanged(m_connectionState);
        emit networkError(tr("Failed to reconnect after %1 attempts").arg(m_maxReconnectAttempts));
    }
}

void NetworkManager::onPingTimer()
{
    sendPing();
}

void NetworkManager::onNetworkStatsTimer()
{
    updateNetworkStats();
}

void NetworkManager::handleMessage(const NetworkMessage &message)
{
    if (message.type == "meeting_response") {
        handleMeetingMessage(message.data);
    } else if (message.type == "chat_message") {
        handleChatMessage(message.data);
    } else if (message.type == "file_message") {
        QJsonObject data = message.data;
        emit fileMessageReceived(
            message.from,
            data["fromName"].toString(),
            data["filePath"].toString(),
            message.timestamp
        );
    } else if (message.type == "participant_joined" || 
               message.type == "participant_left" ||
               message.type == "participant_update") {
        QJsonObject data = message.data;
        // 兼容未带 action 的参与者消息：根据外层 type 推断 action
        if (!data.contains("action")) {
            if (message.type == "participant_joined") {
                data["action"] = "joined";
            } else if (message.type == "participant_left") {
                data["action"] = "left";
            } else if (message.type == "participant_update") {
                if (data.contains("audioEnabled") || data.contains("videoEnabled") || data.contains("audioMuted")) {
                    data["action"] = "av_state";
                } else if (data.contains("screenSharing")) {
                    data["action"] = "screen_share";
                }
            }
        }
        qDebug() << "Received participant message:" << data;
        handleParticipantMessage(data);
    } else if (message.type == "system_message") {
    handleSystemMessage(message.data);
} else if (message.type == "webrtc_offer") {
        QJsonObject data = message.data;
        qInfo() << "[Signaling] Received webrtc_offer from" << message.from
                << "target" << data["targetId"].toString()
                << "meeting" << data["meetingId"].toString();
        emit webrtcOfferReceived(message.from, data["fromName"].toString(), data["sdp"].toObject());
    } else if (message.type == "webrtc_answer") {
        QJsonObject data = message.data;
        qInfo() << "[Signaling] Received webrtc_answer from" << message.from
                << "target" << data["targetId"].toString()
                << "meeting" << data["meetingId"].toString();
        emit webrtcAnswerReceived(message.from, data["fromName"].toString(), data["sdp"].toObject());
    } else if (message.type == "webrtc_candidate") {
        QJsonObject data = message.data;
        qInfo() << "[Signaling] Received webrtc_candidate from" << message.from
                << "target" << data["targetId"].toString()
                << "meeting" << data["meetingId"].toString();
        emit webrtcCandidateReceived(message.from, data["fromName"].toString(), data["candidate"].toObject());
    } else if (message.type == "pong") {
        qint64 currentTime = QDateTime::currentMSecsSinceEpoch();
        m_currentPing = static_cast<int>(currentTime - m_lastPingTime);
    }
}

void NetworkManager::handleMeetingMessage(const QJsonObject &data)
{
    QString action = data["action"].toString();
    QString status = data["status"].toString();
    
    if (status == "success") {
        if (action == "create" || action == "join") {
            emit meetingJoined(data["meetingId"].toString());
        } else if (action == "leave") {
            emit meetingLeft();
        }
    } else {
        emit networkError(data["message"].toString());
    }
}

void NetworkManager::handleChatMessage(const QJsonObject &data)
{
    qInfo() << "[Chat] Received chat_message"
            << "from" << data["from"].toString()
            << "name" << data["fromName"].toString()
            << "text" << data["message"].toString()
            << "ts" << data["timestamp"].toVariant().toLongLong();
    emit chatMessageReceived(
        data["from"].toString(),
        data["fromName"].toString(),
        data["message"].toString(),
        data["timestamp"].toVariant().toLongLong()
    );
}

void NetworkManager::handleParticipantMessage(const QJsonObject &data)
{
    QString participantId = data["participantId"].toString();
    QString participantName = data["participantName"].toString();
    QString action = data["action"].toString();
    // 如消息携带名称，优先广播名称更新，确保上层及时同步昵称
    qInfo() << "[Participant]" << action
            << "id" << participantId
            << "name" << participantName;
    if (!participantName.isEmpty()) {
        emit participantNameUpdated(participantId, participantName);
    }
    if (action == "joined") {
        emit participantJoined(participantId, participantName);
        qDebug() << "Emitting participantJoined signal for user:" << participantId;
    } else if (action == "left") {
        emit participantLeft(participantId);
    } else if (action == "av_state") {
        emit participantAudioVideoStateChanged(
            participantId,
            data["audioEnabled"].toBool(),
            data["videoEnabled"].toBool(),
            data["audioMuted"].toBool()
        );
    } else if (action == "screen_share") {
        emit participantScreenShareStateChanged(
            participantId,
            data["screenSharing"].toBool()
        );
    }
}

void NetworkManager::handleSystemMessage(const QJsonObject &data)
{
    QString messageType = data["messageType"].toString();
    
    if (messageType == "meeting_ended") {
        emit meetingLeft();
    } else if (messageType == "network_stats") {
        m_currentPing = data["ping"].toInt();
        m_uploadSpeed = data["uploadSpeed"].toDouble();
        m_downloadSpeed = data["downloadSpeed"].toDouble();
        emit networkStatsUpdated(m_currentPing, m_uploadSpeed, m_downloadSpeed);
    }
}

void NetworkManager::sendMessage(const QString &type, const QJsonObject &data, const QString &to)
{
    if (!m_webSocket || m_webSocket->state() != QAbstractSocket::ConnectedState) {
        return;
    }
    
    QJsonObject message;
    message["type"] = type;
    message["from"] = m_currentUserId;
    message["to"] = to;
    message["data"] = data;
    message["timestamp"] = QDateTime::currentMSecsSinceEpoch();
    
    QJsonDocument doc(message);
    m_webSocket->sendTextMessage(doc.toJson(QJsonDocument::Compact));
}

void NetworkManager::startReconnection()
{
    if (m_reconnectTimer->isActive()) {
        return;
    }
    
    // Exponential backoff: 1s, 2s, 4s, 8s, 16s
    int delay = qMin(1000 * (1 << m_reconnectAttempts), 16000);
    m_reconnectTimer->start(delay);
}

void NetworkManager::stopReconnection()
{
    m_reconnectTimer->stop();
    m_reconnectAttempts = 0;
}

void NetworkManager::updateNetworkStats()
{
    // Simulate network stats (in real implementation, this would measure actual network performance)
    static int counter = 0;
    counter++;
    
    // Simulate varying upload/download speeds
    m_uploadSpeed = 1000 + (counter % 500); // 1000-1500 kbps
    m_downloadSpeed = 5000 + (counter % 2000); // 5000-7000 kbps
    
    emit networkStatsUpdated(m_currentPing, m_uploadSpeed, m_downloadSpeed);
}

void NetworkManager::sendPing()
{
    if (!isConnected()) {
        return;
    }
    
    m_lastPingTime = QDateTime::currentMSecsSinceEpoch();
    
    QJsonObject data;
    data["timestamp"] = m_lastPingTime;
    
    sendMessage("ping", data);
}

// WebRTC signaling senders
void NetworkManager::sendWebRTCOffer(const QString &targetId, const QJsonObject &sdp)
{
    QJsonObject data;
    data["meetingId"] = m_currentMeetingId;
    data["targetId"] = targetId;
    data["sdp"] = sdp;
    qInfo() << "[Signaling] Sending webrtc_offer to" << targetId
            << "meeting" << m_currentMeetingId
            << "from" << m_currentUserId;
    sendMessage("webrtc_offer", data, targetId);
}

void NetworkManager::sendWebRTCAnswer(const QString &targetId, const QJsonObject &sdp)
{
    QJsonObject data;
    data["meetingId"] = m_currentMeetingId;
    data["targetId"] = targetId;
    data["sdp"] = sdp;
    qInfo() << "[Signaling] Sending webrtc_answer to" << targetId
            << "meeting" << m_currentMeetingId
            << "from" << m_currentUserId;
    sendMessage("webrtc_answer", data, targetId);
}

void NetworkManager::sendWebRTCCandidate(const QString &targetId, const QJsonObject &candidate)
{
    QJsonObject data;
    data["meetingId"] = m_currentMeetingId;
    data["targetId"] = targetId;
    data["candidate"] = candidate;
    qInfo() << "[Signaling] Sending webrtc_candidate to" << targetId
            << "meeting" << m_currentMeetingId
            << "from" << m_currentUserId;
    sendMessage("webrtc_candidate", data, targetId);
}