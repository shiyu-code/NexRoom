#include "MeetingManager.h"
#include "AudioVideoEngine.h"
#include "RecordingManager.h"
#include "../network/NetworkManager.h"

#include <QUuid>
#include <QTimer>
#include <QDateTime>
#include "media/NativePeerConnectionManager.h"
#include <QDebug>
#include <QStandardPaths>
#include <QDir>
#include <QSettings>
#include <QFileInfo>
#include <QJsonObject>
#include <QJsonArray>
#include <QJsonDocument>

// Forward declaration for local helper used before its definition
static QJsonObject buildRtcConfigFromSettings();

MeetingManager::MeetingManager(QObject *parent)
    : QObject(parent)
    , m_audioVideoEngine(nullptr)
    , m_networkManager(nullptr)
    , m_recordingManager(nullptr)
    , m_isInMeeting(false)
    , m_isAudioMuted(false)
    , m_isVideoMuted(false)
    , m_isScreenSharing(false)
    , m_isRecording(false)
    , m_isHost(false)
    , m_maxParticipants(50)
    , m_autoConnectAudio(true)
    , m_enableCameraOnJoin(false)
    , m_unmuteMicOnJoin(false)
{
    initializeComponents();
    
    // Generate unique user ID for this session
    m_currentUserId = generateUserId();
    
    // Load user settings
    QSettings settings;
    m_userName = settings.value("user/name", "用户").toString();
    m_userAvatar = settings.value("user/avatar", "").toString();
    
    // Setup timers
    m_meetingDurationTimer = new QTimer(this);
    m_meetingDurationTimer->setInterval(1000); // Update every second
    connect(m_meetingDurationTimer, &QTimer::timeout, this, &MeetingManager::updateMeetingDuration);
    
    m_networkQualityTimer = new QTimer(this);
    m_networkQualityTimer->setInterval(5000); // Check every 5 seconds
    connect(m_networkQualityTimer, &QTimer::timeout, this, &MeetingManager::onNetworkQualityUpdate);
}

MeetingManager::~MeetingManager()
{
    if (m_isInMeeting) {
        leaveMeeting();
    }
    if (m_audioVideoEngine) {
        m_audioVideoEngine->cleanup();
    }
}

void MeetingManager::initializeComponents()
{
    // Initialize audio/video engine
    m_audioVideoEngine = new AudioVideoEngine(this);
    // Map engine signals to MeetingManager signals
    connect(m_audioVideoEngine, &AudioVideoEngine::localAudioMuteStateChanged, 
            this, &MeetingManager::audioStateChanged);
    connect(m_audioVideoEngine, &AudioVideoEngine::localVideoStateChanged, this, 
            [this](bool enabled){ emit videoStateChanged(!enabled); });
    connect(m_audioVideoEngine, &AudioVideoEngine::screenShareStateChanged, 
            this, &MeetingManager::screenShareStateChanged);
    
    // Initialize network manager
    m_networkManager = new NetworkManager(this);
    connect(m_networkManager, &NetworkManager::participantJoined, 
            this, &MeetingManager::onParticipantJoined);
    connect(m_networkManager, &NetworkManager::participantLeft, 
            this, &MeetingManager::onParticipantLeft);
    // 当网络层广播参与者名称更新时，及时同步到本地映射
    connect(m_networkManager, &NetworkManager::participantNameUpdated, this,
            [this](const QString &participantId, const QString &participantName){
                if (participantId.isEmpty() || participantName.isEmpty()) return;
                auto it = m_participants.find(participantId);
                if (it != m_participants.end()) {
                    it->userName = participantName;
                } else {
                    ParticipantInfo p;
                    p.userId = participantId;
                    p.userName = participantName;
                    p.isAudioMuted = false;
                    p.isVideoMuted = false;
                    p.isHost = false;
                    p.isScreenSharing = false;
                    p.joinTime = QDateTime::currentDateTime();
                    m_participants.insert(participantId, p);
                    emit participantJoined(p);
                }
            });
    // Adapt chat message signature to MeetingManager signal
    connect(m_networkManager, &NetworkManager::chatMessageReceived, this,
            [this](const QString &from, const QString &fromName, const QString &message, qint64 timestamp){
                // 当收到聊天消息时，优先用 fromName 更新参与者的昵称，避免显示乱码或未同步名称
                if (!fromName.isEmpty()) {
                    auto it = m_participants.find(from);
                    if (it != m_participants.end()) {
                        it->userName = fromName;
                    } else {
                        ParticipantInfo p;
                        p.userId = from;
                        p.userName = fromName;
                        p.isAudioMuted = false;
                        p.isVideoMuted = false;
                        p.isHost = false;
                        p.isScreenSharing = false;
                        p.joinTime = QDateTime::fromMSecsSinceEpoch(timestamp);
                        m_participants.insert(from, p);
                        emit participantJoined(p);
                    }
                }
                emit chatMessageReceived(from, message, QDateTime::fromMSecsSinceEpoch(timestamp));
            });
    connect(m_networkManager, &NetworkManager::fileMessageReceived, this,
            [this](const QString &from, const QString &fromName, const QString &filePath, qint64 /*timestamp*/){
                // 文件消息也用 fromName 修正参与者昵称，以确保显示一致
                if (!fromName.isEmpty()) {
                    auto it = m_participants.find(from);
                    if (it != m_participants.end()) {
                        it->userName = fromName;
                    }
                }
                emit fileReceived(from, QFileInfo(filePath).fileName(), filePath);
            });
    // Map connection state to boolean connected
    connect(m_networkManager, &NetworkManager::connectionStateChanged, this,
            [this](ConnectionState state){
                onConnectionStateChanged(state == ConnectionState::Connected);
            });
    // WebRTC signaling passthrough to local handlers (skeleton)
    connect(m_networkManager, &NetworkManager::webrtcOfferReceived, this,
            &MeetingManager::onWebRTCOfferReceived);
    connect(m_networkManager, &NetworkManager::webrtcAnswerReceived, this,
            &MeetingManager::onWebRTCAnswerReceived);
    connect(m_networkManager, &NetworkManager::webrtcCandidateReceived, this,
            &MeetingManager::onWebRTCCandidateReceived);

    // Wire webrtcReady signals to NetworkManager senders
    connect(this, &MeetingManager::webrtcOfferReady, this, [this](const QString &toUserId, const QJsonObject &sdp){
        if (m_networkManager) m_networkManager->sendWebRTCOffer(toUserId, sdp);
    });
    connect(this, &MeetingManager::webrtcAnswerReady, this, [this](const QString &toUserId, const QJsonObject &sdp){
        if (m_networkManager) m_networkManager->sendWebRTCAnswer(toUserId, sdp);
    });
    connect(this, &MeetingManager::webrtcCandidateReady, this, [this](const QString &toUserId, const QJsonObject &candidate){
        if (m_networkManager) m_networkManager->sendWebRTCCandidate(toUserId, candidate);
    });

    // Initialize PeerConnection manager (native/libwebrtc skeleton)
    m_peerConnectionManager = new NativePeerConnectionManager(this);
    // Forward PC manager’s outgoing signaling to our signals (then NetworkManager sends)
    connect(m_peerConnectionManager, &PeerConnectionManager::localOfferReady,
            this, &MeetingManager::webrtcOfferReady);
    connect(m_peerConnectionManager, &PeerConnectionManager::localAnswerReady,
            this, &MeetingManager::webrtcAnswerReady);
    connect(m_peerConnectionManager, &PeerConnectionManager::localIceCandidateReady,
            this, &MeetingManager::webrtcCandidateReady);

    // Log remote media track events for quick validation (audio/video)
    connect(m_peerConnectionManager, &PeerConnectionManager::remoteTrackAdded,
            this, [](const QString &fromUserId, const QString &kind){
                qInfo() << "[WebRTC] Remote track added:" << kind << "from" << fromUserId;
            });
    connect(m_peerConnectionManager, &PeerConnectionManager::remoteTrackRemoved,
            this, [](const QString &fromUserId, const QString &kind){
                qInfo() << "[WebRTC] Remote track removed:" << kind << "from" << fromUserId;
            });

    // Bridge local AV engine state to PeerConnectionManager (audio-first)
    if (m_audioVideoEngine) {
        connect(m_audioVideoEngine, &AudioVideoEngine::localAudioStateChanged, this,
                [this](bool enabled){ if (m_peerConnectionManager) m_peerConnectionManager->onLocalAudioStateChanged(enabled, m_audioVideoEngine->isLocalAudioMuted()); });
        connect(m_audioVideoEngine, &AudioVideoEngine::localVideoStateChanged, this,
                [this](bool enabled){ if (m_peerConnectionManager) m_peerConnectionManager->onLocalVideoStateChanged(enabled, m_isVideoMuted); });
    }
    
    // Initialize recording manager
    m_recordingManager = new RecordingManager(this);
    connect(m_recordingManager, &RecordingManager::recordingStarted, 
            this, &MeetingManager::recordingStarted);
    connect(m_recordingManager, &RecordingManager::recordingStopped, 
            this, &MeetingManager::recordingStopped);
    connect(m_recordingManager, &RecordingManager::recordingError, 
            this, &MeetingManager::recordingError);

    // Connect to server using saved or default URL; honor separate serverPort if provided
    QSettings settings;
    // Prefer IPv4 loopback to avoid potential localhost/IPv6 resolution issues
    QString serverUrl = settings.value("network/serverUrl", "ws://127.0.0.1:12345").toString();
    int serverPort = settings.value("serverPort", 12345).toInt();
    {
        QUrl url(serverUrl);
        if (serverPort > 0) {
            url.setPort(serverPort);
            serverUrl = url.toString();
        }
    }
    qInfo() << "[Network] Connecting to signaling server:" << serverUrl;
    m_networkManager->connectToServer(serverUrl);
    m_networkManager->startNetworkMonitoring();

    // 入会成功后，初始化 PeerConnectionManager（仅主持人且未初始化），然后稍作延迟发起连接
    connect(this, &MeetingManager::meetingJoined, this, [this](const QString &){
        if (m_isHost && m_peerConnectionManager && !m_peerInitialized) {
            const QJsonObject rtcConfig = buildRtcConfigFromSettings();
            m_peerConnectionManager->initialize(m_currentMeetingId, m_currentUserId, rtcConfig);
            m_peerInitialized = true;
            // 回放待处理信令，确保连接流程连续
            if (!m_pendingOffers.isEmpty()) {
                for (auto it = m_pendingOffers.begin(); it != m_pendingOffers.end(); ++it) {
                    qInfo() << "[Signaling] Replaying pending offer from" << it.key();
                    m_peerConnectionManager->onRemoteOffer(it.key(), it.value());
                }
                m_pendingOffers.clear();
            }
            if (!m_pendingAnswers.isEmpty()) {
                for (auto it = m_pendingAnswers.begin(); it != m_pendingAnswers.end(); ++it) {
                    qInfo() << "[Signaling] Replaying pending answer from" << it.key();
                    m_peerConnectionManager->onRemoteAnswer(it.key(), it.value());
                }
                m_pendingAnswers.clear();
            }
            if (!m_pendingCandidates.isEmpty()) {
                for (auto it = m_pendingCandidates.begin(); it != m_pendingCandidates.end(); ++it) {
                    const QString from = it.key();
                    const auto &list = it.value();
                    qInfo() << "[Signaling] Replaying" << list.size() << "pending candidates from" << from;
                    for (const auto &cand : list) {
                        m_peerConnectionManager->onRemoteIceCandidate(from, cand);
                    }
                }
                m_pendingCandidates.clear();
            }
        }
        QTimer::singleShot(150, this, [this](){ initiateWebRTCOffersToAll(); });
    });
    // 兼容网络层的入会成功信号（服务端 ack），同样调度一次，防止本地与网络时序差异
    connect(m_networkManager, &NetworkManager::meetingJoined, this, [this](const QString &){
        QTimer::singleShot(200, this, [this](){ initiateWebRTCOffersToAll(); });
    });
}

// Helper: Build RTC config from QSettings with sensible fallbacks
static QJsonObject buildRtcConfigFromSettings()
{
    QSettings settings;
    QJsonArray iceServers;

    // Preferred: a JSON array under key webrtc/iceServers
    // Accept either a JSON string or an already parsed QVariant
    if (settings.contains("webrtc/iceServers")) {
        const QVariant v = settings.value("webrtc/iceServers");
        if (v.type() == QVariant::String) {
            const auto jsonText = v.toString().trimmed();
            if (!jsonText.isEmpty()) {
                const QJsonDocument doc = QJsonDocument::fromJson(jsonText.toUtf8());
                if (doc.isArray()) {
                    iceServers = doc.array();
                } else if (doc.isObject()) {
                    // In case someone provided a single object
                    iceServers.append(doc.object());
                }
            }
        }
    }

    // Fallback: comma/semicolon-delimited STUN/TURN URLs under webrtc/stunUrls or webrtc/stun
    if (iceServers.isEmpty()) {
        QString urls = settings.value("webrtc/stunUrls",
                                      settings.value("webrtc/stun").toString()).toString();
        if (!urls.trimmed().isEmpty()) {
            const QChar sep = urls.contains(';') ? QChar(';') : QChar(',');
            QStringList list = urls.split(sep, Qt::SkipEmptyParts);
            for (QString &s : list) s = s.trimmed();
            if (!list.isEmpty()) {
                QJsonObject srv;
                QJsonArray urlArray;
                for (const auto &u : list) urlArray.append(u);
                srv["urls"] = urlArray;
                iceServers.append(srv);
            }
        }
    }

    // Final fallback: Google public STUN
    if (iceServers.isEmpty()) {
        QJsonObject srv;
        QJsonArray urlArray;
        urlArray.append("stun:stun.l.google.com:19302");
        srv["urls"] = urlArray;
        iceServers.append(srv);
    }

    QJsonObject rtcConfig;
    rtcConfig["iceServers"] = iceServers;
    return rtcConfig;
}

QString MeetingManager::createQuickMeeting()
{
    if (m_isInMeeting) {
        qWarning() << "Already in a meeting";
        return QString();
    }
    
    QString meetingId = generateMeetingId();
    
    // Setup meeting info
    m_currentMeetingInfo.meetingId = meetingId;
    m_currentMeetingInfo.meetingName = QString("快速会议 - %1").arg(QDateTime::currentDateTime().toString("hh:mm"));
    m_currentMeetingInfo.hostId = m_currentUserId;
    m_currentMeetingInfo.startTime = QDateTime::currentDateTime();
    m_currentMeetingInfo.maxParticipants = m_maxParticipants;
    m_currentMeetingInfo.isRecording = false;
    m_currentMeetingInfo.isScreenSharing = false;
    
    // Initialize meeting state
    m_currentMeetingId = meetingId;
    m_isInMeeting = true;
    m_isHost = true;

    // 应用用户的入会偏好到本地静音与视频状态
    if (m_autoConnectAudio) {
        m_isAudioMuted = !m_unmuteMicOnJoin;
    } else {
        m_isAudioMuted = true;
    }
    m_isVideoMuted = !m_enableCameraOnJoin;

    // Add self as participant
    ParticipantInfo selfInfo;
    selfInfo.userId = m_currentUserId;
    selfInfo.userName = m_userName;
    selfInfo.userAvatar = m_userAvatar;
    selfInfo.isAudioMuted = m_isAudioMuted;
    selfInfo.isVideoMuted = m_isVideoMuted;
    selfInfo.isHost = true;
    selfInfo.isScreenSharing = false;
    selfInfo.joinTime = QDateTime::currentDateTime();
    
    m_participants[m_currentUserId] = selfInfo;

    // QuickMeeting: 延迟初始化 PeerConnectionManager 到收到入会成功后，避免早期崩溃风险

    // 初始化并按偏好启动/停止本地音视频
    if (m_audioVideoEngine) {
        m_audioVideoEngine->initialize();
        // 入会时明确初始化音频设备对象，用于真实采集所需的硬件准备
    m_audioVideoEngine->initializeAudioHardware();
        if (m_autoConnectAudio) {
            m_audioVideoEngine->startLocalAudio();
        } else {
            m_audioVideoEngine->stopLocalAudio();
        }
        if (m_enableCameraOnJoin) {
            m_audioVideoEngine->startLocalVideo();
        } else {
            m_audioVideoEngine->stopLocalVideo();
        }
    }
    // 同步静音与视频状态到引擎/网络/UI
    setAudioMuted(m_isAudioMuted);
    setVideoMuted(m_isVideoMuted);
    
    // 创建会议（一次性使用 create，而不是先 join 再 create）
    if (m_networkManager) {
        qInfo() << "[MeetingManager] QuickMeeting creating network meeting" << meetingId
                << "user" << m_currentUserId << "name" << m_userName;
        m_networkManager->createMeeting(meetingId, m_currentUserId, m_userName);
    }
    
    // Start timers
    m_meetingDurationTimer->start();
    m_networkQualityTimer->start();
    
    emit meetingCreated(meetingId);
    emit meetingJoined(meetingId);
    
    qDebug() << "Quick meeting created:" << meetingId;
    
    return meetingId;
}

QString MeetingManager::createScheduledMeeting(const QString &meetingName, 
                                              const QDateTime &startTime, 
                                              const QDateTime &endTime, 
                                              const QString &password)
{
    QString meetingId = generateMeetingId();
    
    // Setup meeting info
    m_currentMeetingInfo.meetingId = meetingId;
    m_currentMeetingInfo.meetingName = meetingName;
    m_currentMeetingInfo.hostId = m_currentUserId;
    m_currentMeetingInfo.startTime = startTime;
    m_currentMeetingInfo.endTime = endTime;
    m_currentMeetingInfo.maxParticipants = m_maxParticipants;
    m_currentMeetingInfo.password = password;
    m_currentMeetingInfo.isRecording = false;
    m_currentMeetingInfo.isScreenSharing = false;
    
    // TODO: Save scheduled meeting to database/server
    
    emit meetingCreated(meetingId);
    
    return meetingId;
}

bool MeetingManager::joinMeeting(const QString &meetingId, const QString &password)
{
    if (m_isInMeeting) {
        qWarning() << "Already in a meeting";
        return false;
    }
    
    // TODO: Validate meeting ID and password with server
    
    m_currentMeetingId = meetingId;
    m_isInMeeting = true;
    m_isHost = false;
    
    // Apply initial AV preferences to local state prior to joining
    if (m_autoConnectAudio) {
        m_isAudioMuted = !m_unmuteMicOnJoin;
    } else {
        m_isAudioMuted = true;
    }
    m_isVideoMuted = !m_enableCameraOnJoin;

    // Add self as participant
    ParticipantInfo selfInfo;
    selfInfo.userId = m_currentUserId;
    selfInfo.userName = m_userName;
    selfInfo.userAvatar = m_userAvatar;
    selfInfo.isAudioMuted = m_isAudioMuted;
    selfInfo.isVideoMuted = m_isVideoMuted;
    selfInfo.isHost = false;
    selfInfo.isScreenSharing = false;
    selfInfo.joinTime = QDateTime::currentDateTime();
    
    m_participants[m_currentUserId] = selfInfo;

    // 初始化 PeerConnectionManager（加载配置化 ICE，带默认回退）
    if (m_peerConnectionManager) {
        const QJsonObject rtcConfig = buildRtcConfigFromSettings();
        m_peerConnectionManager->initialize(meetingId, m_currentUserId, rtcConfig);
        m_peerInitialized = true;
        // 回放待处理信令，确保连接流程连续
        if (!m_pendingOffers.isEmpty()) {
            for (auto it = m_pendingOffers.begin(); it != m_pendingOffers.end(); ++it) {
                qInfo() << "[Signaling] Replaying pending offer from" << it.key();
                m_peerConnectionManager->onRemoteOffer(it.key(), it.value());
            }
            m_pendingOffers.clear();
        }
        if (!m_pendingAnswers.isEmpty()) {
            for (auto it = m_pendingAnswers.begin(); it != m_pendingAnswers.end(); ++it) {
                qInfo() << "[Signaling] Replaying pending answer from" << it.key();
                m_peerConnectionManager->onRemoteAnswer(it.key(), it.value());
            }
            m_pendingAnswers.clear();
        }
        if (!m_pendingCandidates.isEmpty()) {
            for (auto it = m_pendingCandidates.begin(); it != m_pendingCandidates.end(); ++it) {
                const QString from = it.key();
                const auto &list = it.value();
                qInfo() << "[Signaling] Replaying" << list.size() << "pending candidates from" << from;
                for (const auto &cand : list) {
                    m_peerConnectionManager->onRemoteIceCandidate(from, cand);
                }
            }
            m_pendingCandidates.clear();
        }
    }

    // Ensure engine is initialized, then start/stop audio/video according to preferences
    if (m_audioVideoEngine) {
        m_audioVideoEngine->initialize();
        // 入会时明确初始化音频设备对象，用于真实采集所需的硬件准备
        m_audioVideoEngine->initializeAudioHardware();
        if (m_autoConnectAudio) {
            m_audioVideoEngine->startLocalAudio();
        } else {
            m_audioVideoEngine->stopLocalAudio();
        }

        if (m_enableCameraOnJoin) {
            m_audioVideoEngine->startLocalVideo();
        } else {
            m_audioVideoEngine->stopLocalVideo();
        }
    }

    // Sync AV mute states to engine/network/UI
    setAudioMuted(m_isAudioMuted);
    setVideoMuted(m_isVideoMuted);
    
    // Join network session
    if (m_networkManager) {
        // Network layer uses meetingId + user identity; password校验另行处理
        m_networkManager->joinMeeting(meetingId, m_currentUserId, m_userName);
    }
    
    // Start timers
    m_meetingDurationTimer->start();
    m_networkQualityTimer->start();
    
    emit meetingJoined(meetingId);
    
    return true;
}

void MeetingManager::leaveMeeting()
{
    if (!m_isInMeeting) {
        return;
    }
    
    // Stop recording if active
    if (m_isRecording) {
        stopRecording();
    }
    
    // Stop screen sharing if active
    if (m_isScreenSharing) {
        toggleScreenShare();
    }
    
    // Stop and cleanup audio/video engine thoroughly
    if (m_audioVideoEngine) {
        m_audioVideoEngine->cleanup();
    }
    
    // Leave network session
    if (m_networkManager) {
        m_networkManager->leaveMeeting();
    }
    
    cleanupMeeting();
    
    emit meetingLeft();
}

void MeetingManager::endMeeting()
{
    if (!m_isInMeeting || !m_isHost) {
        return;
    }
    
    // End meeting for all participants
    if (m_networkManager) {
        m_networkManager->leaveMeeting();
    }
    
    cleanupMeeting();
    
    emit meetingEnded();
}

void MeetingManager::toggleAudio()
{
    m_isAudioMuted = !m_isAudioMuted;
    
    if (m_audioVideoEngine) {
        m_audioVideoEngine->muteLocalAudio(m_isAudioMuted);
    }
    
    // Update participant info
    if (m_participants.contains(m_currentUserId)) {
        m_participants[m_currentUserId].isAudioMuted = m_isAudioMuted;
    }
    
    // Notify other participants
    if (m_networkManager) {
        m_networkManager->sendAudioVideoState(!m_isAudioMuted, !m_isVideoMuted, m_isAudioMuted);
    }
    
    emit audioStateChanged(m_isAudioMuted);
}

void MeetingManager::toggleVideo()
{
    if (!m_audioVideoEngine) {
        qWarning() << "AudioVideoEngine not initialized";
        return;
    }
    
    m_isVideoMuted = !m_isVideoMuted;
    
    if (m_audioVideoEngine) {
        m_audioVideoEngine->setLocalVideoEnabled(!m_isVideoMuted);
    }
    
    // 发送视频状态到网络
    if (m_networkManager) {
        m_networkManager->sendAudioVideoState(!m_isAudioMuted, !m_isVideoMuted, m_isAudioMuted);
    }
    
    emit videoStateChanged(m_isVideoMuted);
}

void MeetingManager::setAudioMuted(bool muted)
{
    m_isAudioMuted = muted;
    if (m_audioVideoEngine) {
        m_audioVideoEngine->muteLocalAudio(m_isAudioMuted);
    }
    if (m_participants.contains(m_currentUserId)) {
        m_participants[m_currentUserId].isAudioMuted = m_isAudioMuted;
    }
    if (m_networkManager) {
        m_networkManager->sendAudioVideoState(!m_isAudioMuted, !m_isVideoMuted, m_isAudioMuted);
    }
    emit audioStateChanged(m_isAudioMuted);
}

void MeetingManager::setVideoMuted(bool muted)
{
    if (!m_audioVideoEngine) {
        qWarning() << "AudioVideoEngine not initialized";
        return;
    }
    m_isVideoMuted = muted;
    m_audioVideoEngine->setLocalVideoEnabled(!m_isVideoMuted);
    if (m_networkManager) {
        m_networkManager->sendAudioVideoState(!m_isAudioMuted, !m_isVideoMuted, m_isAudioMuted);
    }
    emit videoStateChanged(m_isVideoMuted);
}

void MeetingManager::setUserName(const QString &name)
{
    if (name.isEmpty() || name == m_userName) return;
    m_userName = name;
}

void MeetingManager::setAutoConnectAudio(bool enabled)
{
    m_autoConnectAudio = enabled;
}

void MeetingManager::setEnableCameraOnJoin(bool enabled)
{
    m_enableCameraOnJoin = enabled;
}

void MeetingManager::setUnmuteMicOnJoin(bool enabled)
{
    m_unmuteMicOnJoin = enabled;
}

void MeetingManager::toggleScreenShare()
{
    m_isScreenSharing = !m_isScreenSharing;
    
    if (m_audioVideoEngine) {
        if (m_isScreenSharing) {
            m_audioVideoEngine->startScreenShare();
        } else {
            m_audioVideoEngine->stopScreenShare();
        }
    }
    
    // Update participant info
    if (m_participants.contains(m_currentUserId)) {
        m_participants[m_currentUserId].isScreenSharing = m_isScreenSharing;
    }
    
    // Update meeting info
    m_currentMeetingInfo.isScreenSharing = m_isScreenSharing;
    
    // Notify other participants
    if (m_networkManager) {
        m_networkManager->sendScreenShareState(m_isScreenSharing);
    }
    
    emit screenShareStateChanged(m_isScreenSharing);
}

void MeetingManager::startRecording()
{
    if (m_isRecording || !m_isHost) {
        return;
    }
    
    QString recordingPath = QStandardPaths::writableLocation(QStandardPaths::MoviesLocation);
    recordingPath += QString("/NexRoom/Recording_%1_%2.mp4")
                    .arg(m_currentMeetingId)
                    .arg(QDateTime::currentDateTime().toString("yyyyMMdd_hhmmss"));
    
    QDir().mkpath(QFileInfo(recordingPath).absolutePath());
    
    if (m_recordingManager) {
        m_recordingManager->startRecording(recordingPath);
        m_isRecording = true;
        m_currentMeetingInfo.isRecording = true;
    }
}

void MeetingManager::stopRecording()
{
    if (!m_isRecording) {
        return;
    }
    
    if (m_recordingManager) {
        m_recordingManager->stopRecording();
        m_isRecording = false;
        m_currentMeetingInfo.isRecording = false;
    }
}

void MeetingManager::sendChatMessage(const QString &message)
{
    if (!m_isInMeeting || message.isEmpty()) {
        return;
    }
    
    if (m_networkManager) {
        m_networkManager->sendChatMessage(message);
    }
}

void MeetingManager::sendFile(const QString &filePath)
{
    if (!m_isInMeeting || filePath.isEmpty()) {
        return;
    }
    
    if (m_networkManager) {
        m_networkManager->sendFileMessage(filePath);
    }
}

void MeetingManager::setMeetingPassword(const QString &password)
{
    if (m_isHost) {
        m_currentMeetingInfo.password = password;
        // TODO: Update server with new password
    }
}

AudioVideoEngine* MeetingManager::getAudioVideoEngine() const
{
    return m_audioVideoEngine;
}

void MeetingManager::setMaxParticipants(int maxParticipants)
{
    m_maxParticipants = maxParticipants;
    if (m_isHost) {
        m_currentMeetingInfo.maxParticipants = maxParticipants;
        // TODO: Update server with new limit
    }
}

void MeetingManager::muteAllParticipants()
{
    if (!m_isHost) {
        return;
    }
    
    // TODO: Implement mute all participants functionality
    // This would require sending individual mute commands to each participant
    for (auto it = m_participants.begin(); it != m_participants.end(); ++it) {
        if (it.key() != m_currentUserId) {
            // Send mute command to participant
            // m_networkManager->sendMuteCommand(it.key(), true);
        }
    }
}

void MeetingManager::unmuteAllParticipants()
{
    if (!m_isHost) {
        return;
    }
    
    // TODO: Implement unmute all participants functionality
    // This would require sending individual unmute commands to each participant
    for (auto it = m_participants.begin(); it != m_participants.end(); ++it) {
        if (it.key() != m_currentUserId) {
            // Send unmute command to participant
            // m_networkManager->sendMuteCommand(it.key(), false);
        }
    }
}

void MeetingManager::onParticipantJoined(const QString &userId, const QString &userName)
{
    ParticipantInfo participant;
    participant.userId = userId;
    participant.userName = userName;
    participant.isAudioMuted = false;
    participant.isVideoMuted = false;
    participant.isHost = false;
    participant.isScreenSharing = false;
    participant.joinTime = QDateTime::currentDateTime();
    
    m_participants[userId] = participant;
    
    emit participantJoined(participant);

    // 仅由 userId 较小的一侧发起 Offer，避免双方同时发起导致的信令冲突
    if (m_isInMeeting && userId != m_currentUserId) {
        if (m_currentUserId < userId) {
            initiateWebRTCOfferTo(userId);
        }
    }
}

void MeetingManager::onParticipantLeft(const QString &userId)
{
    if (m_participants.contains(userId)) {
        m_participants.remove(userId);
        emit participantLeft(userId);
    }
}

void MeetingManager::onAudioVideoStateChanged(const QString &userId, bool audioMuted, bool videoMuted)
{
    if (m_participants.contains(userId)) {
        m_participants[userId].isAudioMuted = audioMuted;
        m_participants[userId].isVideoMuted = videoMuted;
        
        emit participantAudioChanged(userId, audioMuted);
        emit participantVideoChanged(userId, videoMuted);
    }
}

void MeetingManager::onScreenShareStateChanged(const QString &userId, bool sharing)
{
    if (m_participants.contains(userId)) {
        m_participants[userId].isScreenSharing = sharing;
        emit participantScreenShareChanged(userId, sharing);
    }
}

void MeetingManager::onChatMessageReceived(const QString &userId, const QString &message)
{
    emit chatMessageReceived(userId, message, QDateTime::currentDateTime());
}

void MeetingManager::onNetworkQualityUpdate()
{
    // TODO: Implement network quality monitoring
    // For now, emit a dummy quality value
    for (const auto &participant : m_participants) {
        emit networkQualityChanged(participant.userId, 4); // Good quality
    }
}

void MeetingManager::onConnectionStateChanged(bool connected)
{
    emit connectionStateChanged(connected);
    
    if (!connected && m_isInMeeting) {
        // Handle connection loss
        qWarning() << "Connection lost during meeting";
        emit meetingError(tr("网络连接已断开"));
    } else if (connected) {
        // Auto rejoin current meeting after reconnection
        if (m_isInMeeting && !m_currentMeetingId.isEmpty() && m_networkManager) {
            m_networkManager->joinMeeting(m_currentMeetingId, m_currentUserId, m_userName);
        }
    }
}

void MeetingManager::cleanupMeeting()
{
    m_isInMeeting = false;
    m_isHost = false;
    m_isRecording = false;
    m_isScreenSharing = false;
    m_currentMeetingId.clear();
    m_participants.clear();
    
    // Stop timers
    m_meetingDurationTimer->stop();
    m_networkQualityTimer->stop();
    
    // Reset meeting info
    m_currentMeetingInfo = MeetingInfo();

    // Reset peer initialization guard for next session
    m_peerInitialized = false;
}

QString MeetingManager::generateMeetingId()
{
    // Generate a 9-digit meeting ID
    qint64 timestamp = QDateTime::currentMSecsSinceEpoch();
    QString meetingId = QString::number(timestamp % 1000000000);
    
    // Ensure it's always 9 digits
    while (meetingId.length() < 9) {
        meetingId.prepend("0");
    }
    
    return meetingId;
}

QString MeetingManager::generateUserId()
{
    return QUuid::createUuid().toString(QUuid::WithoutBraces);
}

void MeetingManager::updateMeetingDuration()
{
    if (!m_isInMeeting) {
        return;
    }
    
    // Update meeting duration and emit signals if needed
    QDateTime now = QDateTime::currentDateTime();
    qint64 duration = m_currentMeetingInfo.startTime.secsTo(now);
    
    // TODO: Emit duration update signal if needed
    Q_UNUSED(duration)
}

void MeetingManager::setServerUrl(const QString &serverUrl)
{
    // Persist new server URL
    QSettings settings;
    settings.setValue("network/serverUrl", serverUrl);
    // Also persist parsed port to keep Settings port in sync
    {
        QUrl url(serverUrl);
        if (url.port() > 0) {
            settings.setValue("serverPort", url.port());
        }
    }

    // Reconnect network manager
    if (m_networkManager) {
        m_networkManager->disconnectFromServer();
        m_networkManager->connectToServer(serverUrl);
        m_networkManager->startNetworkMonitoring();
    }
}

// WebRTC signaling handlers (skeleton implementations)
void MeetingManager::onWebRTCOfferReceived(const QString &from, const QString &fromName, const QJsonObject &sdp)
{
    Q_UNUSED(fromName);
    qInfo() << "[Signaling] onWebRTCOfferReceived from" << from
            << "sdp keys" << sdp.keys();
    m_pendingOffers[from] = sdp;
    if (m_peerConnectionManager) {
        m_peerConnectionManager->onRemoteOffer(from, sdp);
    }
}

void MeetingManager::onWebRTCAnswerReceived(const QString &from, const QString &fromName, const QJsonObject &sdp)
{
    Q_UNUSED(fromName);
    qInfo() << "[Signaling] onWebRTCAnswerReceived from" << from
            << "sdp keys" << sdp.keys();
    m_pendingAnswers[from] = sdp;
    if (m_peerConnectionManager) {
        m_peerConnectionManager->onRemoteAnswer(from, sdp);
    }
}

void MeetingManager::onWebRTCCandidateReceived(const QString &from, const QString &fromName, const QJsonObject &candidate)
{
    Q_UNUSED(fromName);
    qInfo() << "[Signaling] onWebRTCCandidateReceived from" << from
            << "candidate keys" << candidate.keys();
    m_pendingCandidates[from].append(candidate);
    if (m_peerConnectionManager) {
        m_peerConnectionManager->onRemoteIceCandidate(from, candidate);
    }
}

// WebRTC skeleton API implementations
void MeetingManager::initiateWebRTCOfferTo(const QString &userId)
{
    if (userId.isEmpty() || userId == m_currentUserId) return;
    if (!m_isInMeeting || m_currentMeetingId.isEmpty()) return;
    // 仅当本端 userId 更小（选举为发起方）才发起连接
    if (!(m_currentUserId < userId)) return;
    if (m_peerConnectionManager) {
        qInfo() << "[Signaling] Initiating WebRTC offer to" << userId
                << "(elected: " << m_currentUserId << "<" << userId << ")";
        m_peerConnectionManager->startPeerConnectionWith(userId);
    }
}

void MeetingManager::initiateWebRTCOffersToAll()
{
    if (!m_isInMeeting) return;
    qInfo() << "[Signaling] Initiating offers to all eligible participants";
    for (auto it = m_participants.begin(); it != m_participants.end(); ++it) {
        const QString &uid = it.key();
        if (uid != m_currentUserId) {
            // 仅向 userId 更大的对端发起 Offer
            if (m_currentUserId < uid) {
                qInfo() << "[Signaling] Eligible target" << uid << "from" << m_currentUserId;
                initiateWebRTCOfferTo(uid);
            }
        }
    }
}

void MeetingManager::sendWebRTCCandidateTo(const QString &userId, const QJsonObject &candidate)
{
    if (userId.isEmpty() || userId == m_currentUserId) return;
    // Candidates are typically produced by the PeerConnectionManager; keep helper for manual sends
    emit webrtcCandidateReady(userId, candidate);
}