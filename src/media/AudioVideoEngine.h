#ifndef AUDIOVIDEOENGINE_H
#define AUDIOVIDEOENGINE_H

#include <QObject>
#include <QCamera>
#include <QCameraViewfinder>
#include <QAudioInput>
#include <QAudioOutput>
#include <QVideoWidget>
#include <QPointer>
#include <QMediaRecorder>
#include <QAudioRecorder>
#include <QTimer>
#include <QMap>
#include <QIODevice>

struct AudioVideoSettings {
    // Video settings
    QString videoDevice;
    QSize videoResolution;
    int videoFrameRate;
    int videoBitrate;
    
    // Audio settings
    QString audioInputDevice;
    QString audioOutputDevice;
    int audioSampleRate;
    int audioBitrate;
    
    // Quality settings
    bool enableHD;
    bool enableAudioProcessing;
    bool enableVideoProcessing;
};

struct ParticipantStream {
    QString participantId;
    QString participantName;
    QVideoWidget *videoWidget;
    bool hasVideo;
    bool hasAudio;
    bool isMuted;
    bool isVideoEnabled;
    int audioLevel;
};

class AudioVideoEngine : public QObject
{
    Q_OBJECT

public:
    explicit AudioVideoEngine(QObject *parent = nullptr);
    ~AudioVideoEngine();

    // Initialization
    bool initialize();
    void cleanup();

    // Device management
    QStringList getVideoDevices() const;
    QStringList getAudioInputDevices() const;
    QStringList getAudioOutputDevices() const;
    void setVideoDevice(const QString &deviceId);
    void setAudioInputDevice(const QString &deviceId);
    void setAudioOutputDevice(const QString &deviceId);

    // Local media control
    bool startLocalVideo();
    void stopLocalVideo();
    bool startLocalAudio();
    void stopLocalAudio();
    bool isLocalVideoEnabled() const;
    bool isLocalAudioEnabled() const;
    bool isLocalAudioMuted() const;

    // Media settings
    void setAudioVideoSettings(const AudioVideoSettings &settings);
    AudioVideoSettings getAudioVideoSettings() const;

    // Participant management
    void addParticipant(const QString &participantId, const QString &participantName);
    void removeParticipant(const QString &participantId);
    void updateParticipantVideo(const QString &participantId, bool hasVideo);
    void updateParticipantAudio(const QString &participantId, bool hasAudio, bool isMuted);
    void updateParticipantAudioLevel(const QString &participantId, int level);

    // Video widgets
    QVideoWidget* getLocalVideoWidget();
    QVideoWidget* getParticipantVideoWidget(const QString &participantId);
    QList<ParticipantStream> getAllParticipantStreams() const;

    // Screen sharing
    bool startScreenShare();
    void stopScreenShare();
    bool isScreenSharing() const;

    // Hardware initialization hooks
    void initializeAudioHardware();

    // Audio level monitoring
    void startAudioLevelMonitoring();
    void stopAudioLevelMonitoring();
    int getLocalAudioLevel() const;

    // Speaker test
    bool startSpeakerTest(int frequencyHz = 440);
    void stopSpeakerTest();
    bool isSpeakerTesting() const;

signals:
    void localVideoStateChanged(bool enabled);
    void localAudioStateChanged(bool enabled);
    void localAudioMuteStateChanged(bool muted);
    void participantVideoStateChanged(const QString &participantId, bool hasVideo);
    void participantAudioStateChanged(const QString &participantId, bool hasAudio, bool isMuted);
    void participantAudioLevelChanged(const QString &participantId, int level);
    void localAudioLevelChanged(int level);
    void screenShareStateChanged(bool sharing);
    void deviceError(const QString &error);

public slots:
    void toggleLocalVideo();
    void toggleLocalAudio();
    void muteLocalAudio(bool mute);
    void setLocalVideoEnabled(bool enabled);
    void setLocalAudioEnabled(bool enabled);

private slots:
    void onCameraStateChanged(QCamera::State state);
    void onCameraError(QCamera::Error error);
    void onAudioLevelTimer();

private:
    void setupLocalVideo();
    void setupLocalAudio();
    void updateAudioLevel();

    // Local media
    QCamera *m_camera;
    QCameraViewfinder *m_viewfinder;
    QPointer<QVideoWidget> m_localVideoWidget;
    QAudioInput *m_audioInput;
    QAudioOutput *m_audioOutput;

    // Settings
    AudioVideoSettings m_settings;

    // State
    bool m_localVideoEnabled;
    bool m_localAudioEnabled;
    bool m_localAudioMuted;
    bool m_screenSharing;
    bool m_initialized;

    // Participants
    QMap<QString, ParticipantStream> m_participants;

    // Audio monitoring
    QTimer *m_audioLevelTimer;
    int m_localAudioLevel;

    // Speaker test
    QIODevice *m_speakerTestSource;
    bool m_speakerTesting;

    // Device lists
    QStringList m_videoDevices;
    QStringList m_audioInputDevices;
    QStringList m_audioOutputDevices;
};

#endif // AUDIOVIDEOENGINE_H