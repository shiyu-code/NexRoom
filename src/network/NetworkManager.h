#ifndef NETWORKMANAGER_H
#define NETWORKMANAGER_H

#include <QObject>
#include <QWebSocket>
#include <QWebSocketServer>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QTimer>
#include <QJsonObject>
#include <QJsonDocument>

enum class ConnectionState {
    Disconnected,
    Connecting,
    Connected,
    Reconnecting,
    Error
};

struct NetworkMessage {
    QString type;
    QString from;
    QString to;
    QJsonObject data;
    qint64 timestamp;
};

class NetworkManager : public QObject
{
    Q_OBJECT

public:
    explicit NetworkManager(QObject *parent = nullptr);
    ~NetworkManager();

    // Connection management
    bool connectToServer(const QString &serverUrl);
    void disconnectFromServer();
    bool isConnected() const;
    ConnectionState getConnectionState() const;

    // Meeting operations
    bool createMeeting(const QString &meetingId, const QString &userId, const QString &userName);
    bool joinMeeting(const QString &meetingId, const QString &userId, const QString &userName);
    bool leaveMeeting();

    // Message sending
    void sendChatMessage(const QString &message);
    void sendFileMessage(const QString &filePath);
    void sendAudioVideoState(bool audioEnabled, bool videoEnabled, bool audioMuted);
    void sendScreenShareState(bool sharing);
    void sendParticipantUpdate(const QString &participantId, const QJsonObject &data);
    // WebRTC signaling
    void sendWebRTCOffer(const QString &targetId, const QJsonObject &sdp);
    void sendWebRTCAnswer(const QString &targetId, const QJsonObject &sdp);
    void sendWebRTCCandidate(const QString &targetId, const QJsonObject &candidate);

    // Network info
    QString getServerUrl() const;
    QString getCurrentMeetingId() const;
    QString getCurrentUserId() const;
    int getPing() const;
    double getUploadSpeed() const;
    double getDownloadSpeed() const;

signals:
    void connectionStateChanged(ConnectionState state);
    void meetingJoined(const QString &meetingId);
    void meetingLeft();
    void participantJoined(const QString &participantId, const QString &participantName);
    void participantLeft(const QString &participantId);
    void chatMessageReceived(const QString &from, const QString &fromName, const QString &message, qint64 timestamp);
    void fileMessageReceived(const QString &from, const QString &fromName, const QString &filePath, qint64 timestamp);
    void participantAudioVideoStateChanged(const QString &participantId, bool audioEnabled, bool videoEnabled, bool audioMuted);
    void participantScreenShareStateChanged(const QString &participantId, bool sharing);
    // 当任何参与者相关消息中包含名称时，广播名称更新，便于上层保持昵称一致
    void participantNameUpdated(const QString &participantId, const QString &participantName);
    void networkStatsUpdated(int ping, double uploadSpeed, double downloadSpeed);
    void networkError(const QString &error);
    // WebRTC signaling
    void webrtcOfferReceived(const QString &from, const QString &fromName, const QJsonObject &sdp);
    void webrtcAnswerReceived(const QString &from, const QString &fromName, const QJsonObject &sdp);
    void webrtcCandidateReceived(const QString &from, const QString &fromName, const QJsonObject &candidate);

public slots:
    void startNetworkMonitoring();
    void stopNetworkMonitoring();

private slots:
    void onWebSocketConnected();
    void onWebSocketDisconnected();
    void onWebSocketError(QAbstractSocket::SocketError error);
    void onWebSocketMessageReceived(const QString &message);
    void onReconnectTimer();
    void onPingTimer();
    void onNetworkStatsTimer();

private:
    void handleMessage(const NetworkMessage &message);
    void handleMeetingMessage(const QJsonObject &data);
    void handleChatMessage(const QJsonObject &data);
    void handleParticipantMessage(const QJsonObject &data);
    void handleSystemMessage(const QJsonObject &data);
    
    void sendMessage(const QString &type, const QJsonObject &data, const QString &to = QString());
    void startReconnection();
    void stopReconnection();
    void updateNetworkStats();
    void sendPing();

    // WebSocket connection
    QWebSocket *m_webSocket;
    QString m_serverUrl;
    ConnectionState m_connectionState;

    // Meeting info
    QString m_currentMeetingId;
    QString m_currentUserId;
    QString m_currentUserName;

    // Reconnection
    QTimer *m_reconnectTimer;
    int m_reconnectAttempts;
    int m_maxReconnectAttempts;

    // Network monitoring
    QTimer *m_pingTimer;
    QTimer *m_networkStatsTimer;
    qint64 m_lastPingTime;
    int m_currentPing;
    double m_uploadSpeed;
    double m_downloadSpeed;

    // Network access manager for HTTP requests
    QNetworkAccessManager *m_networkManager;
};

#endif // NETWORKMANAGER_H