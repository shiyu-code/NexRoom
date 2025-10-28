#include "MeetingManager.h"
#include "AudioVideoEngine.h"
#include "RecordingManager.h"
#include "../network/NetworkManager.h"

#include <QUuid>
#include <QTimer>
#include <QDateTime>
#include <QDebug>
#include <QStandardPaths>
#include <QDir>
#include <QSettings>
#include <QFileInfo>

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
    // Adapt chat message signature to MeetingManager signal
    connect(m_networkManager, &NetworkManager::chatMessageReceived, this,
            [this](const QString &from, const QString &fromName, const QString &message, qint64 timestamp){
                Q_UNUSED(fromName);
                emit chatMessageReceived(from, message, QDateTime::fromMSecsSinceEpoch(timestamp));
            });
    connect(m_networkManager, &NetworkManager::fileMessageReceived, this,
            [this](const QString &from, const QString &fromName, const QString &filePath, qint64 /*timestamp*/){
                Q_UNUSED(fromName);
                emit fileReceived(from, QFileInfo(filePath).fileName(), filePath);
            });
    // Map connection state to boolean connected
    connect(m_networkManager, &NetworkManager::connectionStateChanged, this,
            [this](ConnectionState state){
                onConnectionStateChanged(state == ConnectionState::Connected);
            });
    
    // Initialize recording manager
    m_recordingManager = new RecordingManager(this);
    connect(m_recordingManager, &RecordingManager::recordingStarted, 
            this, &MeetingManager::recordingStarted);
    connect(m_recordingManager, &RecordingManager::recordingStopped, 
            this, &MeetingManager::recordingStopped);
    connect(m_recordingManager, &RecordingManager::recordingError, 
            this, &MeetingManager::recordingError);

    // Connect to server using saved or default URL
    QSettings settings;
    const QString serverUrl = settings.value("network/serverUrl", "ws://localhost:12345").toString();
    m_networkManager->connectToServer(serverUrl);
    m_networkManager->startNetworkMonitoring();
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
    
    // Start audio/video engine
    if (m_audioVideoEngine) {
        m_audioVideoEngine->startLocalAudio();
        m_audioVideoEngine->startLocalVideo();
    }
    
    // Start network manager
    if (m_networkManager) {
        // Pass current user info to network layer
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
    
    // Start/stop audio/video engine according to preferences
    if (m_audioVideoEngine) {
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
    
    // Stop audio/video engine
    if (m_audioVideoEngine) {
        m_audioVideoEngine->stopLocalAudio();
        m_audioVideoEngine->stopLocalVideo();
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