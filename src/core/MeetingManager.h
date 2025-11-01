#ifndef MEETINGMANAGER_H
#define MEETINGMANAGER_H

#include <QObject>
#include <QString>
#include <QDateTime>
#include <QTimer>
#include <QMap>
#include <QJsonObject>

class AudioVideoEngine;
class NetworkManager;
class RecordingManager;

struct MeetingInfo {
    QString meetingId;
    QString meetingName;
    QString hostId;
    QDateTime startTime;
    QDateTime endTime;
    int maxParticipants;
    bool isRecording;
    bool isScreenSharing;
    QString password;
};

struct ParticipantInfo {
    QString userId;
    QString userName;
    QString userAvatar;
    bool isAudioMuted;
    bool isVideoMuted;
    bool isHost;
    bool isScreenSharing;
    QDateTime joinTime;
};

class MeetingManager : public QObject
{
    Q_OBJECT

public:
    explicit MeetingManager(QObject *parent = nullptr);
    ~MeetingManager();

    // Meeting lifecycle
    QString createQuickMeeting();
    QString createScheduledMeeting(const QString &meetingName, const QDateTime &startTime, 
                                  const QDateTime &endTime, const QString &password = QString());
    bool joinMeeting(const QString &meetingId, const QString &password = QString());
    void leaveMeeting();
    void endMeeting();

    // Meeting state
    bool isInMeeting() const { return m_isInMeeting; }
    QString getCurrentMeetingId() const { return m_currentMeetingId; }
    MeetingInfo getCurrentMeetingInfo() const { return m_currentMeetingInfo; }
    QList<ParticipantInfo> getParticipants() const { return m_participants.values(); }
    int getParticipantCount() const { return m_participants.size(); }
    QString getCurrentUserId() const { return m_currentUserId; }
    QString getCurrentUserName() const { return m_userName; }

    // Audio/Video controls
    void toggleAudio();
    void toggleVideo();
    void toggleScreenShare();
    void setAudioMuted(bool muted);
    void setVideoMuted(bool muted);
    void setUserName(const QString &name);
    void setAutoConnectAudio(bool enabled);
    void setEnableCameraOnJoin(bool enabled);
    void setUnmuteMicOnJoin(bool enabled);
    bool isAudioMuted() const { return m_isAudioMuted; }
    bool isVideoMuted() const { return m_isVideoMuted; }
    bool isScreenSharing() const { return m_isScreenSharing; }

    // Recording
    void startRecording();
    void stopRecording();
    bool isRecording() const { return m_isRecording; }

    // Chat
    void sendChatMessage(const QString &message);
    void sendFile(const QString &filePath);

    // Meeting settings
    void setMeetingPassword(const QString &password);
    void setMaxParticipants(int maxParticipants);
    void muteAllParticipants();
    void unmuteAllParticipants();

    // Pre-join preview: expose audio/video engine for device enumeration and widgets
    AudioVideoEngine *getAudioVideoEngine() const;

    // Network
    void setServerUrl(const QString &serverUrl);
    // WebRTC skeleton API
    void initiateWebRTCOfferTo(const QString &userId);
    void initiateWebRTCOffersToAll();
    void sendWebRTCCandidateTo(const QString &userId, const QJsonObject &candidate);

signals:
    // Meeting events
    void meetingCreated(const QString &meetingId);
    void meetingJoined(const QString &meetingId);
    void meetingLeft();
    void meetingEnded();
    void meetingError(const QString &error);

    // Participant events
    void participantJoined(const ParticipantInfo &participant);
    void participantLeft(const QString &userId);
    void participantAudioChanged(const QString &userId, bool muted);
    void participantVideoChanged(const QString &userId, bool muted);
    void participantScreenShareChanged(const QString &userId, bool sharing);

    // Audio/Video events
    void audioStateChanged(bool muted);
    void videoStateChanged(bool muted);
    void screenShareStateChanged(bool sharing);

    // Recording events
    void recordingStarted();
    void recordingStopped();
    void recordingError(const QString &error);

    // Chat events
    void chatMessageReceived(const QString &userId, const QString &message, const QDateTime &timestamp);
    void fileReceived(const QString &userId, const QString &fileName, const QString &filePath);

    // Network events
    void networkQualityChanged(const QString &userId, int quality); // 0-5 scale
    void connectionStateChanged(bool connected);
    // WebRTC signaling events (skeleton)
    void webrtcOfferReady(const QString &toUserId, const QJsonObject &sdp);
    void webrtcAnswerReady(const QString &toUserId, const QJsonObject &sdp);
    void webrtcCandidateReady(const QString &toUserId, const QJsonObject &candidate);

private slots:
    void onParticipantJoined(const QString &userId, const QString &userName);
    void onParticipantLeft(const QString &userId);
    void onAudioVideoStateChanged(const QString &userId, bool audioMuted, bool videoMuted);
    void onScreenShareStateChanged(const QString &userId, bool sharing);
    void onChatMessageReceived(const QString &userId, const QString &message);
    void onNetworkQualityUpdate();
    void onConnectionStateChanged(bool connected);
    // WebRTC signaling handlers
    void onWebRTCOfferReceived(const QString &from, const QString &fromName, const QJsonObject &sdp);
    void onWebRTCAnswerReceived(const QString &from, const QString &fromName, const QJsonObject &sdp);
    void onWebRTCCandidateReceived(const QString &from, const QString &fromName, const QJsonObject &candidate);

private:
    void initializeComponents();
    void cleanupMeeting();
    QString generateMeetingId();
    QString generateUserId();
    void updateMeetingDuration();

    // Core components
    AudioVideoEngine *m_audioVideoEngine;
    NetworkManager *m_networkManager;
    RecordingManager *m_recordingManager;
    class PeerConnectionManager *m_peerConnectionManager; // fwd-declared to avoid header include

    // Meeting state
    bool m_isInMeeting;
    QString m_currentMeetingId;
    QString m_currentUserId;
    MeetingInfo m_currentMeetingInfo;
    QMap<QString, ParticipantInfo> m_participants;

    // Local user state
    bool m_isAudioMuted;
    bool m_isVideoMuted;
    bool m_isScreenSharing;
    bool m_isRecording;
    bool m_isHost;
    // Minimal placeholder for WebRTC session state
    QMap<QString, QJsonObject> m_pendingOffers; // fromUserId -> sdp
    QMap<QString, QJsonObject> m_pendingAnswers; // fromUserId -> sdp
    QMap<QString, QList<QJsonObject>> m_pendingCandidates; // fromUserId -> candidates

    // Timers
    QTimer *m_meetingDurationTimer;
    QTimer *m_networkQualityTimer;

    // Settings
    QString m_userName;
    QString m_userAvatar;
    int m_maxParticipants;

    // Join preferences
    bool m_autoConnectAudio;
    bool m_enableCameraOnJoin;
    bool m_unmuteMicOnJoin;

    // Internal flags to control lifecycle
    bool m_peerInitialized = false;
};

#endif // MEETINGMANAGER_H