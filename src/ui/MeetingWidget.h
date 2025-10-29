#ifndef MEETINGWIDGET_H
#define MEETINGWIDGET_H

#include <QWidget>
#include <QGridLayout>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QFrame>
#include <QScrollArea>
#include <QMap>

class MeetingWidget : public QWidget
{
    Q_OBJECT

public:
    explicit MeetingWidget(QWidget *parent = nullptr);
    ~MeetingWidget();

    enum LayoutMode {
        GridMode,
        SpeakerMode,
        ScreenShareMode
    };

    void setLayoutMode(LayoutMode mode);
    void addParticipant(const QString &userId, const QString &userName);
    void removeParticipant(const QString &userId);
    void updateParticipantVideo(const QString &userId, bool enabled);
    void updateParticipantAudio(const QString &userId, bool muted);
    void setAudioMuted(bool muted);
    void setVideoMuted(bool muted);
    void setScreenSharing(bool sharing);
    void setRecording(bool recording);

signals:
    void audioToggled();
    void videoToggled();
    void screenShareToggled();
    void chatToggled();
    void recordingToggled();
    void settingsRequested();
    void leaveMeetingRequested();
    void inviteRequested();

private slots:
    void onAudioButtonClicked();
    void onVideoButtonClicked();
    void onScreenShareButtonClicked();
    void onChatButtonClicked();
    void onRecordingButtonClicked();
    void onSettingsButtonClicked();
    void onLeaveButtonClicked();
    void onInviteButtonClicked();

private:
    void setupUI();
    void setupControlBar();
    void updateLayout();
    void applyTheme();

    // UI Components
    QVBoxLayout *m_mainLayout;
    QScrollArea *m_videoArea;
    QWidget *m_videoContainer;
    QGridLayout *m_videoLayout;
    QWidget *m_controlBar;
    QHBoxLayout *m_controlLayout;

    // Control buttons
    QPushButton *m_audioButton;
    QPushButton *m_videoButton;
    QPushButton *m_screenShareButton;
    QPushButton *m_chatButton;
    QPushButton *m_inviteButton;
    QPushButton *m_recordingButton;
    QPushButton *m_settingsButton;
    QPushButton *m_leaveButton;

    // State
    LayoutMode m_layoutMode;
    QMap<QString, QFrame*> m_participantFrames;
    QMap<QString, QLabel*> m_micIcons;
    QMap<QString, QLabel*> m_cameraIcons;
    bool m_isAudioMuted;
    bool m_isVideoMuted;
    bool m_isScreenSharing;
    bool m_isRecording;
};

#endif // MEETINGWIDGET_H