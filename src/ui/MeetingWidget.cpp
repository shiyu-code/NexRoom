#include "MeetingWidget.h"
#include "../utils/ThemeManager.h"

#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGridLayout>
#include <QPushButton>
#include <QLabel>
#include <QFrame>
#include <QScrollArea>
#include <QIcon>
#include <QPixmap>
#include <QPainter>
#include <QtMath>

// Helper badge icons drawn at runtime to avoid resource PNG decoding
static QPixmap makeMicBadge(bool muted)
{
    QPixmap gen(18, 18);
    gen.fill(Qt::transparent);
    QPainter p(&gen);
    p.setRenderHint(QPainter::Antialiasing, true);
    QColor col = muted ? QColor(255, 77, 79) : QColor(82, 196, 26);
    p.setBrush(col);
    p.setPen(Qt::NoPen);
    p.drawEllipse(0, 0, 18, 18);
    p.end();
    return gen;
}

static QPixmap makeCamBadge(bool enabled)
{
    QPixmap gen(18, 18);
    gen.fill(Qt::transparent);
    QPainter p(&gen);
    p.setRenderHint(QPainter::Antialiasing, true);
    QColor body = enabled ? QColor(82, 196, 26) : QColor(130, 130, 130);
    p.setBrush(body);
    p.setPen(Qt::NoPen);
    p.drawRoundedRect(2, 4, 14, 10, 2, 2);
    if (enabled) {
        p.setBrush(QColor(255, 255, 255, 180));
        p.drawEllipse(12, 7, 3, 3);
    }
    p.end();
    return gen;
}

MeetingWidget::MeetingWidget(QWidget *parent)
    : QWidget(parent)
    , m_mainLayout(nullptr)
    , m_videoArea(nullptr)
    , m_videoContainer(nullptr)
    , m_videoLayout(nullptr)
    , m_controlBar(nullptr)
    , m_controlLayout(nullptr)
    , m_layoutMode(GridMode)
    , m_isAudioMuted(false)
    , m_isVideoMuted(false)
    , m_isScreenSharing(false)
    , m_isRecording(false)
{
    setObjectName("meetingWidget");
    setupUI();
    applyTheme();
}

MeetingWidget::~MeetingWidget()
{
}

void MeetingWidget::setupUI()
{
    m_mainLayout = new QVBoxLayout(this);
    m_mainLayout->setContentsMargins(0, 0, 0, 0);
    m_mainLayout->setSpacing(0);

    // Video area
    m_videoArea = new QScrollArea();
    m_videoArea->setWidgetResizable(true);
    m_videoArea->setHorizontalScrollBarPolicy(Qt::ScrollBarAsNeeded);
    m_videoArea->setVerticalScrollBarPolicy(Qt::ScrollBarAsNeeded);

    m_videoContainer = new QWidget();
    m_videoLayout = new QGridLayout(m_videoContainer);
    m_videoLayout->setSpacing(8);
    m_videoLayout->setContentsMargins(8, 8, 8, 8);

    m_videoArea->setWidget(m_videoContainer);

    // Control bar
    setupControlBar();

    // Add to main layout
    m_mainLayout->addWidget(m_videoArea, 1);
    m_mainLayout->addWidget(m_controlBar);
}

void MeetingWidget::setupControlBar()
{
    m_controlBar = new QWidget();
    m_controlBar->setObjectName("controlBar");
    m_controlBar->setFixedHeight(80);

    m_controlLayout = new QHBoxLayout(m_controlBar);
    m_controlLayout->setContentsMargins(20, 20, 20, 20);
    m_controlLayout->setSpacing(15);

    // Create control buttons
    m_audioButton = new QPushButton();
    m_audioButton->setObjectName("controlButton");
    m_audioButton->setCheckable(true);
    m_audioButton->setToolTip(tr("静音/取消静音"));
    m_audioButton->setText("🎤");

    m_videoButton = new QPushButton();
    m_videoButton->setObjectName("controlButton");
    m_videoButton->setCheckable(true);
    m_videoButton->setToolTip(tr("开启/关闭摄像头"));
    m_videoButton->setText("📹");

    m_screenShareButton = new QPushButton();
    m_screenShareButton->setObjectName("controlButton");
    m_screenShareButton->setCheckable(true);
    m_screenShareButton->setToolTip(tr("屏幕共享暂未开放"));
    m_screenShareButton->setText("🖥️");
    m_screenShareButton->setEnabled(false);

    m_chatButton = new QPushButton();
    m_chatButton->setObjectName("controlButton");
    m_chatButton->setToolTip(tr("聊天"));
    m_chatButton->setText("💬");

    m_inviteButton = new QPushButton();
    m_inviteButton->setObjectName("controlButton");
    m_inviteButton->setToolTip(tr("邀请"));
    m_inviteButton->setText("🔗");

    m_recordingButton = new QPushButton();
    m_recordingButton->setObjectName("controlButton");
    m_recordingButton->setCheckable(true);
    m_recordingButton->setToolTip(tr("录制"));
    m_recordingButton->setText("⏺️");

    m_settingsButton = new QPushButton();
    m_settingsButton->setObjectName("controlButton");
    m_settingsButton->setToolTip(tr("设置"));
    m_settingsButton->setText("⚙️");

    m_leaveButton = new QPushButton();
    m_leaveButton->setObjectName("controlButton");
    m_leaveButton->setToolTip(tr("离开会议"));
    m_leaveButton->setText("📞");
    m_leaveButton->setStyleSheet("QPushButton { background-color: #ff4d4f; color: white; }");

    // Add buttons to layout
    m_controlLayout->addStretch();
    m_controlLayout->addWidget(m_audioButton);
    m_controlLayout->addWidget(m_videoButton);
    m_controlLayout->addWidget(m_screenShareButton);
    m_controlLayout->addWidget(m_chatButton);
    m_controlLayout->addWidget(m_inviteButton);
    m_controlLayout->addWidget(m_recordingButton);
    m_controlLayout->addWidget(m_settingsButton);
    m_controlLayout->addStretch();
    m_controlLayout->addWidget(m_leaveButton);

    // Connect signals
    connect(m_audioButton, &QPushButton::clicked, this, &MeetingWidget::onAudioButtonClicked);
    connect(m_videoButton, &QPushButton::clicked, this, &MeetingWidget::onVideoButtonClicked);
    connect(m_screenShareButton, &QPushButton::clicked, this, &MeetingWidget::onScreenShareButtonClicked);
    connect(m_chatButton, &QPushButton::clicked, this, &MeetingWidget::onChatButtonClicked);
    connect(m_recordingButton, &QPushButton::clicked, this, &MeetingWidget::onRecordingButtonClicked);
    connect(m_settingsButton, &QPushButton::clicked, this, &MeetingWidget::onSettingsButtonClicked);
    connect(m_leaveButton, &QPushButton::clicked, this, &MeetingWidget::onLeaveButtonClicked);
    connect(m_inviteButton, &QPushButton::clicked, this, &MeetingWidget::onInviteButtonClicked);
}

void MeetingWidget::setLayoutMode(LayoutMode mode)
{
    if (m_layoutMode == mode) {
        return;
    }

    m_layoutMode = mode;
    updateLayout();
}

void MeetingWidget::addParticipant(const QString &userId, const QString &userName)
{
    if (m_participantFrames.contains(userId)) {
        return;
    }

    // Create participant frame
    QFrame *participantFrame = new QFrame();
    participantFrame->setObjectName("videoFrame");
    participantFrame->setMinimumSize(200, 150);
    participantFrame->setFrameStyle(QFrame::Box);

    QVBoxLayout *frameLayout = new QVBoxLayout(participantFrame);
    frameLayout->setContentsMargins(0, 0, 0, 0);

    // Video placeholder
    QLabel *videoLabel = new QLabel();
    videoLabel->setAlignment(Qt::AlignCenter);
    videoLabel->setStyleSheet("background-color: #2f2f2f; color: white;");
    videoLabel->setText(tr("视频已关闭"));

    // Bottom row: name + AV indicators
    QLabel *nameLabel = new QLabel(userName);
    nameLabel->setObjectName("participantName");
    nameLabel->setAlignment(Qt::AlignLeft | Qt::AlignVCenter);
    nameLabel->setMaximumHeight(28);

    // Create mic and camera icons (small badges)
    QLabel *micIcon = new QLabel();
    micIcon->setAlignment(Qt::AlignCenter);
    micIcon->setToolTip(tr("已静音"));
    micIcon->setFixedSize(20, 20);
    micIcon->setStyleSheet("QLabel { background: transparent; } ");
    {
        micIcon->setPixmap(makeMicBadge(true));
    }

    QLabel *camIcon = new QLabel();
    camIcon->setAlignment(Qt::AlignCenter);
    camIcon->setToolTip(tr("视频已关闭"));
    camIcon->setFixedSize(20, 20);
    camIcon->setStyleSheet("QLabel { background: transparent; } ");
    {
        camIcon->setPixmap(makeCamBadge(false));
    }

    QHBoxLayout *bottomRow = new QHBoxLayout();
    bottomRow->setContentsMargins(6, 0, 6, 6);
    bottomRow->setSpacing(6);
    bottomRow->addWidget(nameLabel, 1);
    bottomRow->addWidget(micIcon);
    bottomRow->addWidget(camIcon);

    frameLayout->addWidget(videoLabel, 1);
    frameLayout->addLayout(bottomRow);

    m_participantFrames[userId] = participantFrame;
    m_micIcons[userId] = micIcon;
    m_cameraIcons[userId] = camIcon;
    updateLayout();
}

void MeetingWidget::removeParticipant(const QString &userId)
{
    if (!m_participantFrames.contains(userId)) {
        return;
    }

    QFrame *frame = m_participantFrames.take(userId);
    m_videoLayout->removeWidget(frame);
    frame->deleteLater();

    if (m_micIcons.contains(userId)) {
        m_micIcons.remove(userId);
    }
    if (m_cameraIcons.contains(userId)) {
        m_cameraIcons.remove(userId);
    }

    updateLayout();
}

void MeetingWidget::updateParticipantVideo(const QString &userId, bool enabled)
{
    if (!m_participantFrames.contains(userId)) {
        return;
    }

    QFrame *frame = m_participantFrames[userId];
    QLabel *videoLabel = frame->findChild<QLabel*>();
    if (videoLabel) {
        if (enabled) {
            videoLabel->setText(tr("视频流"));
            videoLabel->setStyleSheet("background-color: #1f1f1f; color: white;");
        } else {
            videoLabel->setText(tr("视频已关闭"));
            videoLabel->setStyleSheet("background-color: #2f2f2f; color: white;");
        }
    }

    if (m_cameraIcons.contains(userId)) {
        QLabel *cam = m_cameraIcons[userId];
        if (cam) {
            if (enabled) {
                cam->setPixmap(makeCamBadge(true));
                cam->setToolTip(tr("视频打开"));
            } else {
                cam->setPixmap(makeCamBadge(false));
                cam->setToolTip(tr("视频已关闭"));
            }
        }
    }
}

void MeetingWidget::updateParticipantAudio(const QString &userId, bool muted)
{
    if (!m_participantFrames.contains(userId)) {
        return;
    }

    if (m_micIcons.contains(userId)) {
        QLabel *mic = m_micIcons[userId];
        if (mic) {
            if (muted) {
                mic->setPixmap(makeMicBadge(true));
                mic->setToolTip(tr("已静音"));
            } else {
                mic->setPixmap(makeMicBadge(false));
                mic->setToolTip(tr("音频打开"));
            }
        }
    }
}

void MeetingWidget::updateLayout()
{
    // Clear current layout
    while (QLayoutItem *item = m_videoLayout->takeAt(0)) {
        if (item->widget()) {
            m_videoLayout->removeWidget(item->widget());
        }
        delete item;
    }

    int participantCount = m_participantFrames.size();
    if (participantCount == 0) {
        return;
    }

    switch (m_layoutMode) {
        case GridMode: {
            // Calculate grid dimensions
            int cols = qCeil(qSqrt(participantCount));
            int rows = qCeil(static_cast<double>(participantCount) / cols);

            int index = 0;
            for (auto it = m_participantFrames.begin(); it != m_participantFrames.end(); ++it) {
                int row = index / cols;
                int col = index % cols;
                m_videoLayout->addWidget(it.value(), row, col);
                index++;
            }
            break;
        }
        case SpeakerMode: {
            // 主讲模式：第一个参会者作为主画面，其余作为底部缩略条
            auto it = m_participantFrames.begin();
            if (it == m_participantFrames.end()) break;
            QFrame *primary = it.value();
            // 主画面置于第一行，跨 3 列
            m_videoLayout->addWidget(primary, 0, 0, 1, 3);
            m_videoLayout->setRowStretch(0, 3);
            m_videoLayout->setRowStretch(1, 1);
            int thumbCol = 0;
            ++it;
            for (; it != m_participantFrames.end(); ++it) {
                QFrame *thumb = it.value();
                thumb->setMinimumSize(160, 120);
                m_videoLayout->addWidget(thumb, 1, thumbCol);
                m_videoLayout->setColumnStretch(thumbCol, 1);
                thumbCol++;
            }
            break;
        }
        case ScreenShareMode: {
            // 屏幕共享模式：第一个参会者作为共享主画面，其余作为右侧侧边栏
            auto it = m_participantFrames.begin();
            if (it == m_participantFrames.end()) break;
            QFrame *sharedPrimary = it.value();
            // 主共享画面跨 2 列 2 行，侧边栏占据第 3 列
            m_videoLayout->addWidget(sharedPrimary, 0, 0, 2, 2);
            m_videoLayout->setColumnStretch(0, 3);
            m_videoLayout->setColumnStretch(1, 2);
            m_videoLayout->setColumnStretch(2, 1);
            int thumbRow = 0;
            ++it;
            for (; it != m_participantFrames.end(); ++it) {
                QFrame *thumb = it.value();
                thumb->setMinimumSize(140, 100);
                m_videoLayout->addWidget(thumb, thumbRow, 2);
                m_videoLayout->setRowStretch(thumbRow, 1);
                thumbRow++;
            }
            break;
        }
    }
}

void MeetingWidget::applyTheme()
{
    setStyleSheet(ThemeManager::instance().getMeetingWidgetStyleSheet());
}

void MeetingWidget::setAudioMuted(bool muted)
{
    m_isAudioMuted = muted;
    if (m_audioButton) {
        m_audioButton->setChecked(muted);
        if (muted) {
            m_audioButton->setText("🔇");
            m_audioButton->setToolTip(tr("取消静音"));
        } else {
            m_audioButton->setText("🎤");
            m_audioButton->setToolTip(tr("静音"));
        }
    }
}

void MeetingWidget::setVideoMuted(bool muted)
{
    m_isVideoMuted = muted;
    if (m_videoButton) {
        m_videoButton->setChecked(muted);
        if (muted) {
            m_videoButton->setText("📷");
            m_videoButton->setToolTip(tr("开启摄像头"));
        } else {
            m_videoButton->setText("📹");
            m_videoButton->setToolTip(tr("关闭摄像头"));
        }
    }
}

void MeetingWidget::setScreenSharing(bool sharing)
{
    m_isScreenSharing = sharing;
    if (m_screenShareButton) {
        // 屏幕共享功能暂未开放，保持禁用与默认提示
        m_screenShareButton->setEnabled(false);
        m_screenShareButton->setChecked(false);
        m_screenShareButton->setToolTip(tr("屏幕共享暂未开放"));
        setLayoutMode(GridMode);
    }
}

void MeetingWidget::setRecording(bool recording)
{
    m_isRecording = recording;
    if (m_recordingButton) {
        m_recordingButton->setChecked(recording);
        if (recording) {
            m_recordingButton->setToolTip(tr("停止录制"));
        } else {
            m_recordingButton->setToolTip(tr("开始录制"));
        }
    }
}

void MeetingWidget::onAudioButtonClicked()
{
    m_isAudioMuted = !m_isAudioMuted;
    m_audioButton->setChecked(m_isAudioMuted);
    
    if (m_isAudioMuted) {
        m_audioButton->setText("🔇");
        m_audioButton->setToolTip(tr("取消静音"));
    } else {
        m_audioButton->setText("🎤");
        m_audioButton->setToolTip(tr("静音"));
    }
    
    emit audioToggled();
}

void MeetingWidget::onVideoButtonClicked()
{
    m_isVideoMuted = !m_isVideoMuted;
    m_videoButton->setChecked(m_isVideoMuted);
    
    if (m_isVideoMuted) {
        m_videoButton->setText("📷");
        m_videoButton->setToolTip(tr("开启摄像头"));
    } else {
        m_videoButton->setText("📹");
        m_videoButton->setToolTip(tr("关闭摄像头"));
    }
    
    emit videoToggled();
}

void MeetingWidget::onScreenShareButtonClicked()
{
    m_isScreenSharing = !m_isScreenSharing;
    m_screenShareButton->setChecked(m_isScreenSharing);
    
    if (m_isScreenSharing) {
        m_screenShareButton->setToolTip(tr("停止共享"));
        setLayoutMode(ScreenShareMode);
    } else {
        m_screenShareButton->setToolTip(tr("共享屏幕"));
        setLayoutMode(GridMode);
    }
    
    emit screenShareToggled();
}

void MeetingWidget::onChatButtonClicked()
{
    emit chatToggled();
}

void MeetingWidget::onRecordingButtonClicked()
{
    m_isRecording = !m_isRecording;
    m_recordingButton->setChecked(m_isRecording);
    
    if (m_isRecording) {
        m_recordingButton->setToolTip(tr("停止录制"));
    } else {
        m_recordingButton->setToolTip(tr("开始录制"));
    }
    
    emit recordingToggled();
}

void MeetingWidget::onSettingsButtonClicked()
{
    emit settingsRequested();
}

void MeetingWidget::onLeaveButtonClicked()
{
    emit leaveMeetingRequested();
}

void MeetingWidget::onInviteButtonClicked()
{
    emit inviteRequested();
}