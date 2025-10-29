#include "MainWindow.h"
#include "MeetingWidget.h"
#include "ChatWidget.h"
#include "MeetingWindow.h"
#include "SettingsDialog.h"
#include "JoinMeetingDialog.h"
#include "CreateMeetingDialog.h"
#include "InviteDialog.h"
#include "../core/MeetingManager.h"
#include "../utils/ThemeManager.h"

#include <QApplication>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGridLayout>
#include <QPushButton>
#include <QLabel>
#include <QLineEdit>
#include <QFrame>
#include <QStackedWidget>
#include <QTimer>
#include <QDateTime>
#include <QPropertyAnimation>
#include <QGraphicsOpacityEffect>
#include <QCloseEvent>
#include <QMessageBox>
#include <QDesktopWidget>
#include <QScreen>
#include <QFont>
#include <QPixmap>
#include <QPainter>
#include <QStyleOption>
#include <QSettings>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , m_centralWidget(nullptr)
    , m_stackedWidget(nullptr)
    , m_meetingPage(nullptr)
    , m_meetingWidget(nullptr)
    , m_chatWidget(nullptr)
    , m_inviteDialog(nullptr)
    , m_meetingWindow(nullptr)
    , m_joinDialog(nullptr)
    , m_createDialog(nullptr)
    , m_settingsDialog(nullptr)
    , m_meetingManager(nullptr)
    , m_isInMeeting(false)
    , m_lastEntryButton(EntryNone)
    , m_timeUpdateTimer(nullptr)
{
    setupUI();
    // Initialize core components before establishing connections
    m_meetingManager = new MeetingManager(this);
    // Apply persisted user preferences (name and join options)
    {
        QSettings settings;
        const QString persistedName = settings.value("userName").toString();
        if (!persistedName.isEmpty()) {
            m_meetingManager->setUserName(persistedName);
        }
        m_meetingManager->setAutoConnectAudio(settings.value("join/autoConnectAudio", true).toBool());
        m_meetingManager->setEnableCameraOnJoin(settings.value("join/enableCameraOnJoin", false).toBool());
        m_meetingManager->setUnmuteMicOnJoin(settings.value("join/enableMicOnJoin", false).toBool());
    }
    setupConnections();
    setupAnimations();
    
    // Apply theme
    applyCurrentTheme();
    
    // Load behavior settings (language only)
    {
        QSettings settings;
        m_currentLocale = settings.value("language", "zh_CN").toString();
        applyLanguage(m_currentLocale);
    }

    // Start time update timer
    m_timeUpdateTimer = new QTimer(this);
    connect(m_timeUpdateTimer, &QTimer::timeout, this, &MainWindow::updateMeetingInfo);
    m_timeUpdateTimer->start(1000); // Update every second
    
    // Initial update
    updateMeetingInfo();
    
    // Set window properties
    setWindowTitle("NexRoom");
    setMinimumSize(800, 600);
    resize(1000, 700);
    
    // Center window on screen (guard when primaryScreen is unavailable)
    QScreen *screen = QApplication::primaryScreen();
    if (screen) {
        QRect screenGeometry = screen->geometry();
        int x = (screenGeometry.width() - width()) / 2;
        int y = (screenGeometry.height() - height()) / 2;
        move(x, y);
    }
}

MainWindow::~MainWindow()
{
}

void MainWindow::setupUI()
{
    m_centralWidget = new QWidget(this);
    setCentralWidget(m_centralWidget);
    
    // Main horizontal layout
    m_mainLayout = new QHBoxLayout(m_centralWidget);
    m_mainLayout->setContentsMargins(0, 0, 0, 0);
    m_mainLayout->setSpacing(0);
    
    // Setup sidebar
    setupSideBar();
    
    // Setup content area
    m_stackedWidget = new QStackedWidget();
    
    setupMeetingPageUI();
    setupRecordingPageUI();
    setupSettingsPageUI();
    
    // Add to main layout
    m_mainLayout->addWidget(m_sideBar);
    m_mainLayout->addWidget(m_stackedWidget, 1); // Content area takes remaining space
    
    // Set initial page without animation to ensure visibility at startup
    m_stackedWidget->setCurrentIndex(0); // Show meeting page by default
}

void MainWindow::setupSideBar()
{
    m_sideBar = new QWidget();
    m_sideBar->setFixedWidth(80);
    m_sideBar->setObjectName("sideBar");
    
    m_sideBarLayout = new QVBoxLayout(m_sideBar);
    m_sideBarLayout->setContentsMargins(10, 20, 10, 20);
    m_sideBarLayout->setSpacing(20);
    
    // Meeting page button
    m_meetingPageBtn = new QPushButton("会议");
    m_meetingPageBtn->setObjectName("sideBarNavButton");
    m_meetingPageBtn->setCheckable(true);
    m_meetingPageBtn->setChecked(true); // Default selected
    m_sideBarLayout->addWidget(m_meetingPageBtn);
    
    // Recording page button
    m_recordingPageBtn = new QPushButton("录制");
    m_recordingPageBtn->setObjectName("sideBarNavButton");
    m_recordingPageBtn->setCheckable(true);
    m_sideBarLayout->addWidget(m_recordingPageBtn);
    
    // Add stretch to push settings button to the bottom
    m_sideBarLayout->addStretch();

    // Settings page button (stick to bottom)
    m_settingsPageBtn = new QPushButton("设置");
    m_settingsPageBtn->setObjectName("sideBarNavButton");
    m_settingsPageBtn->setCheckable(true);
    m_sideBarLayout->addWidget(m_settingsPageBtn);
    
}



void MainWindow::setupRecordingPageUI()
{
    m_recordingPage = new QWidget();
    m_recordingPage->setObjectName("recordingPage");
    
    QVBoxLayout *recordingLayout = new QVBoxLayout(m_recordingPage);
    recordingLayout->setContentsMargins(40, 40, 40, 40);
    recordingLayout->setSpacing(20);
    
    QLabel *titleLabel = new QLabel("录制管理");
    titleLabel->setAlignment(Qt::AlignCenter);
    QFont titleFont;
    titleFont.setPointSize(24);
    titleFont.setBold(true);
    titleLabel->setFont(titleFont);
    
    QLabel *placeholderLabel = new QLabel("录制功能正在开发中...");
    placeholderLabel->setAlignment(Qt::AlignCenter);
    placeholderLabel->setStyleSheet("color: #666; font-size: 16px;");
    
    recordingLayout->addStretch();
    recordingLayout->addWidget(titleLabel);
    recordingLayout->addWidget(placeholderLabel);
    recordingLayout->addStretch();
    
    m_stackedWidget->addWidget(m_recordingPage);
}

void MainWindow::setupSettingsPageUI()
{
    m_settingsPage = new QWidget();
    m_settingsPage->setObjectName("settingsPage");
    
    QVBoxLayout *settingsLayout = new QVBoxLayout(m_settingsPage);
    settingsLayout->setContentsMargins(40, 40, 40, 40);
    settingsLayout->setSpacing(20);
    
    m_settingsTitleLabel = new QLabel(tr("设置"));
    m_settingsTitleLabel->setAlignment(Qt::AlignCenter);
    QFont titleFont;
    titleFont.setPointSize(24);
    titleFont.setBold(true);
    m_settingsTitleLabel->setFont(titleFont);
    
    settingsLayout->addStretch();
    settingsLayout->addWidget(m_settingsTitleLabel);
    
    // Embed SettingsDialog content directly into the settings page
    {
        m_settingsDialog = new SettingsDialog(this);
        QWidget *embeddedContent = m_settingsDialog->detachContentForEmbed(m_settingsPage);
        if (embeddedContent) {
            settingsLayout->addWidget(embeddedContent, 1);
        }
        // Apply current locale to settings dialog at startup
        if (!m_currentLocale.isEmpty()) {
            m_settingsDialog->applyLanguage(m_currentLocale);
        }
        // Listen to language changes to refresh main UI texts
        connect(m_settingsDialog, &SettingsDialog::languageChanged, this, [this](const QString &locale){
            this->applyLanguage(locale);
            // Also re-apply settings dialog internal texts (tab titles etc.)
            m_settingsDialog->applyLanguage(locale);
        });
        // Listen to network settings applied to reconnect server
        connect(m_settingsDialog, &SettingsDialog::networkSettingsApplied, this, [this](const QString &url){
            if (m_meetingManager) {
                m_meetingManager->setServerUrl(url);
            }
        });
    }
    
    settingsLayout->addStretch();
    
    m_stackedWidget->addWidget(m_settingsPage);
}

void MainWindow::setupMeetingPageUI()
{
    m_meetingPage = new QWidget();
    m_meetingPage->setObjectName("meetingPage");
    
    m_meetingLayout = new QVBoxLayout(m_meetingPage);
    m_meetingLayout->setContentsMargins(40, 40, 40, 40);
    m_meetingLayout->setSpacing(30);
    
    // Logo and title
    m_logoLabel = new QLabel();
    m_logoLabel->setObjectName("logoLabel");
    m_logoLabel->setText("NexRoom");
    m_logoLabel->setAlignment(Qt::AlignCenter);
    QFont logoFont;
    logoFont.setPointSize(28);
    logoFont.setBold(true);
    m_logoLabel->setFont(logoFont);
    m_logoLabel->setStyleSheet("color: #1890ff; margin: 20px 0;");
    
    // Date and time display
    QWidget *dateTimeWidget = new QWidget();
    QVBoxLayout *dateTimeLayout = new QVBoxLayout(dateTimeWidget);
    dateTimeLayout->setSpacing(5);
    dateTimeLayout->setContentsMargins(0, 0, 0, 0);
    
    m_dateLabel = new QLabel();
    m_dateLabel->setObjectName("dateLabel");
    m_dateLabel->setAlignment(Qt::AlignCenter);
    QFont dateFont;
    dateFont.setPointSize(16);
    m_dateLabel->setFont(dateFont);
    
    m_timeLabel = new QLabel();
    m_timeLabel->setObjectName("timeLabel");
    m_timeLabel->setAlignment(Qt::AlignCenter);
    QFont timeFont;
    timeFont.setPointSize(14);
    m_timeLabel->setFont(timeFont);
    
    dateTimeLayout->addWidget(m_dateLabel);
    dateTimeLayout->addWidget(m_timeLabel);
    
    // Meeting buttons frame
    m_buttonFrame = new QFrame();
    m_buttonFrame->setObjectName("buttonFrame");
    m_buttonFrame->setFrameStyle(QFrame::NoFrame);
    m_buttonFrame->setMaximumWidth(600);
    
    m_buttonLayout = new QGridLayout(m_buttonFrame);
    m_buttonLayout->setSpacing(20);
    m_buttonLayout->setContentsMargins(20, 20, 20, 20);
    
    // Create meeting buttons with icons and labels
    m_quickMeetingBtn = new QPushButton();
    m_quickMeetingBtn->setObjectName("quickMeetingBtn");
    m_quickMeetingBtn->setText("快速会议");
    m_quickMeetingBtn->setMinimumSize(120, 120);
    m_quickMeetingBtn->setMaximumSize(120, 120);
    
    m_joinMeetingBtn = new QPushButton();
    m_joinMeetingBtn->setObjectName("joinMeetingBtn");
    m_joinMeetingBtn->setText("加入会议");
    m_joinMeetingBtn->setMinimumSize(120, 120);
    m_joinMeetingBtn->setMaximumSize(120, 120);
    
    m_scheduleMeetingBtn = new QPushButton();
    m_scheduleMeetingBtn->setObjectName("scheduleMeetingBtn");
    m_scheduleMeetingBtn->setText("预定会议");
    m_scheduleMeetingBtn->setMinimumSize(120, 120);
    m_scheduleMeetingBtn->setMaximumSize(120, 120);
    // 全局禁用：暂不实现预约会议
    m_scheduleMeetingBtn->setEnabled(false);
    m_scheduleMeetingBtn->setToolTip(tr("预约会议暂未开放"));
    
    m_screenShareBtn = new QPushButton();
    m_screenShareBtn->setObjectName("screenShareBtn");
    m_screenShareBtn->setText("共享屏幕");
    m_screenShareBtn->setMinimumSize(120, 120);
    m_screenShareBtn->setMaximumSize(120, 120);
    // 全局禁用：暂不实现屏幕共享
    m_screenShareBtn->setEnabled(false);
    m_screenShareBtn->setToolTip(tr("屏幕共享暂未开放"));
    
    // Add buttons to grid layout (2x2 grid)
    m_buttonLayout->addWidget(m_quickMeetingBtn, 0, 0);
    m_buttonLayout->addWidget(m_joinMeetingBtn, 0, 1);
    m_buttonLayout->addWidget(m_scheduleMeetingBtn, 1, 0);
    m_buttonLayout->addWidget(m_screenShareBtn, 1, 1);
    
    // Layout content
    m_meetingLayout->addStretch();
    m_meetingLayout->addWidget(m_logoLabel);
    m_meetingLayout->addWidget(dateTimeWidget);
    m_meetingLayout->addStretch();
    QHBoxLayout *buttonContainerLayout = new QHBoxLayout();
    buttonContainerLayout->addStretch();
    buttonContainerLayout->addWidget(m_buttonFrame);
    buttonContainerLayout->addStretch();
    m_meetingLayout->addLayout(buttonContainerLayout);
    m_meetingLayout->addStretch();
    
    // Meeting widget (video area) - hidden initially
    m_meetingWidget = new MeetingWidget(this);
    m_meetingWidget->setObjectName("meetingWidget");
    m_meetingWidget->hide();
    
    // Chat widget (side panel) - hidden initially
    m_chatWidget = new ChatWidget(this);
    m_chatWidget->setObjectName("chatWidget");
    m_chatWidget->setMaximumWidth(300);
    m_chatWidget->setMinimumWidth(250);
    m_chatWidget->hide();
    
    // Add meeting page to stacked widget
    m_stackedWidget->addWidget(m_meetingPage);
}

// 系统托盘功能已移除

void MainWindow::setupConnections()
{
    // Connect sidebar navigation buttons
    connect(m_meetingPageBtn, &QPushButton::clicked, this, &MainWindow::onMeetingPageClicked);
    connect(m_recordingPageBtn, &QPushButton::clicked, this, &MainWindow::onRecordingPageClicked);
    connect(m_settingsPageBtn, &QPushButton::clicked, this, &MainWindow::onSettingsPageClicked);
    
    // Connect meeting function buttons
    connect(m_quickMeetingBtn, &QPushButton::clicked, this, &MainWindow::onQuickMeetingClicked);
    connect(m_joinMeetingBtn, &QPushButton::clicked, this, &MainWindow::onJoinMeetingClicked);
    connect(m_scheduleMeetingBtn, &QPushButton::clicked, this, &MainWindow::onScheduleMeetingClicked);
    connect(m_screenShareBtn, &QPushButton::clicked, this, &MainWindow::onScreenShareClicked);
    
    // 不再连接系统托盘相关信号，托盘图标与菜单已移除

    // Chat send -> MeetingManager
    if (m_chatWidget) {
        connect(m_chatWidget, &ChatWidget::messageSent, this, [this](const QString &text) {
            if (m_meetingManager) {
                m_meetingManager->sendChatMessage(text);
            }
        });
        connect(m_chatWidget, &ChatWidget::fileSent, this, [this](const QString &filePath) {
            if (m_meetingManager) {
                m_meetingManager->sendFile(filePath);
            }
        });
    }

    // MeetingWidget controls -> MeetingManager
    if (m_meetingWidget) {
        connect(m_meetingWidget, &MeetingWidget::audioToggled, this, [this]() {
            if (m_meetingManager) m_meetingManager->toggleAudio();
        });
        connect(m_meetingWidget, &MeetingWidget::videoToggled, this, [this]() {
            if (m_meetingManager) m_meetingManager->toggleVideo();
        });
        connect(m_meetingWidget, &MeetingWidget::screenShareToggled, this, [this]() {
            if (m_meetingManager) m_meetingManager->toggleScreenShare();
        });
        connect(m_meetingWidget, &MeetingWidget::recordingToggled, this, [this]() {
            if (m_meetingManager) {
                if (m_meetingManager->isRecording()) m_meetingManager->stopRecording();
                else m_meetingManager->startRecording();
            }
        });
        connect(m_meetingWidget, &MeetingWidget::leaveMeetingRequested, this, [this]() {
            if (m_meetingManager) m_meetingManager->leaveMeeting();
            onMeetingEnded();
        });
        connect(m_meetingWidget, &MeetingWidget::chatToggled, this, [this]() {
            if (m_chatWidget) m_chatWidget->setVisible(!m_chatWidget->isVisible());
        });

        // 邀请弹窗
        connect(m_meetingWidget, &MeetingWidget::inviteRequested, this, [this]() {
            if (!m_meetingManager) return;
            const auto info = m_meetingManager->getCurrentMeetingInfo();
            const QString inviter = m_meetingManager->getCurrentUserName();
            const QString topic = info.meetingName.isEmpty() ? tr("会议") : info.meetingName;
            const QDateTime time = info.startTime.isValid() ? info.startTime : QDateTime::currentDateTime();
            const QString id = m_meetingManager->getCurrentMeetingId();
            const QString link = QString("https://nexroom.app/join/%1").arg(id);

            // 每次都创建新的邀请对话框，确保内存能够正确释放
            if (m_inviteDialog) {
                m_inviteDialog->deleteLater();
                m_inviteDialog = nullptr;
            }
            
            m_inviteDialog = new InviteDialog(this);
            m_inviteDialog->setAttribute(Qt::WA_DeleteOnClose, true);
            
            // 连接关闭信号，确保指针置空
            connect(m_inviteDialog, &QDialog::finished, this, [this]() {
                m_inviteDialog = nullptr;
            });
            
            m_inviteDialog->setInviteDetails(inviter, topic, time, id, link);
            m_inviteDialog->show();
            m_inviteDialog->raise();
            m_inviteDialog->activateWindow();
        });
    }

    // MeetingManager -> ChatWidget display incoming messages
    if (m_meetingManager) {
        // 同步参与者变化到会议视频区
        connect(m_meetingManager, &MeetingManager::participantJoined, this,
                [this](const ParticipantInfo &p){ if (m_meetingWidget) m_meetingWidget->addParticipant(p.userId, p.userName); });
        connect(m_meetingManager, &MeetingManager::participantLeft, this,
                [this](const QString &userId){ if (m_meetingWidget) m_meetingWidget->removeParticipant(userId); });
        connect(m_meetingManager, &MeetingManager::participantVideoChanged, this,
                [this](const QString &userId, bool muted){ if (m_meetingWidget) m_meetingWidget->updateParticipantVideo(userId, !muted); });
        connect(m_meetingManager, &MeetingManager::participantAudioChanged, this,
                [this](const QString &userId, bool muted){ if (m_meetingWidget) m_meetingWidget->updateParticipantAudio(userId, muted); });

        // 本地音视频与共享/录制状态 -> 更新控制栏按钮状态
        connect(m_meetingManager, &MeetingManager::audioStateChanged, this,
                [this](bool muted){
            if (!m_meetingWidget || !m_meetingManager) return;
            // 更新控制栏按钮状态
            m_meetingWidget->setAudioMuted(muted);
            // 同步更新本地参会者的麦克风指示
            const QString selfId = m_meetingManager->getCurrentUserId();
            m_meetingWidget->updateParticipantAudio(selfId, muted);
        });
        connect(m_meetingManager, &MeetingManager::videoStateChanged, this,
                [this](bool muted){
            if (!m_meetingWidget || !m_meetingManager) return;
            // 更新控制栏按钮状态
            m_meetingWidget->setVideoMuted(muted);
            // 同步更新本地参会者的摄像头指示（muted 为关闭，指示需为开启状态）
            const QString selfId = m_meetingManager->getCurrentUserId();
            m_meetingWidget->updateParticipantVideo(selfId, !muted);
        });
        connect(m_meetingManager, &MeetingManager::screenShareStateChanged, this,
                [this](bool sharing){ if (m_meetingWidget) m_meetingWidget->setScreenSharing(sharing); });
        connect(m_meetingManager, &MeetingManager::recordingStarted, this,
                [this](){ if (m_meetingWidget) m_meetingWidget->setRecording(true); });
        connect(m_meetingManager, &MeetingManager::recordingStopped, this,
                [this](){ if (m_meetingWidget) m_meetingWidget->setRecording(false); });

        connect(m_meetingManager, &MeetingManager::chatMessageReceived, this,
                [this](const QString &userId, const QString &message, const QDateTime &timestamp) {
            if (!m_chatWidget) return;
            // Avoid duplicating sender's own message: ChatWidget already locally echoed on send
            if (m_meetingManager && userId == m_meetingManager->getCurrentUserId()) {
                return;
            }
            // Resolve user name from participants if possible
            QString userName = userId;
            const auto participants = m_meetingManager->getParticipants();
            for (const auto &p : participants) {
                if (p.userId == userId) { userName = p.userName; break; }
            }
            ChatMessage msg; msg.userId = userId; msg.userName = userName; msg.message = message;
            msg.timestamp = timestamp; msg.isFile = false;
            m_chatWidget->addMessage(msg);
        });

        connect(m_meetingManager, &MeetingManager::fileReceived, this,
                [this](const QString &userId, const QString &fileName, const QString &filePath) {
            if (!m_chatWidget) return;
            // Avoid duplicating sender's own file message: already locally echoed on send
            if (m_meetingManager && userId == m_meetingManager->getCurrentUserId()) {
                return;
            }
            QString userName = userId;
            const auto participants = m_meetingManager->getParticipants();
            for (const auto &p : participants) {
                if (p.userId == userId) { userName = p.userName; break; }
            }
            ChatMessage msg; msg.userId = userId; msg.userName = userName; msg.isFile = true;
            msg.filePath = filePath; msg.timestamp = QDateTime::currentDateTime();
            m_chatWidget->addMessage(msg);
        });
    }

    // Theme change -> re-apply styles
    connect(&ThemeManager::instance(), &ThemeManager::themeChanged, this, [this](ThemeManager::Theme){
        applyCurrentTheme();
    });
}

void MainWindow::setupAnimations()
{
    m_opacityEffect = new QGraphicsOpacityEffect(this);
    m_stackedWidget->setGraphicsEffect(m_opacityEffect);
    m_opacityEffect->setOpacity(1.0);
    
    m_fadeAnimation = new QPropertyAnimation(m_opacityEffect, "opacity", this);
    m_fadeAnimation->setDuration(300);
}

void MainWindow::switchToPage(PageType page)
{
    if (m_fadeAnimation->state() == QAbstractAnimation::Running) {
        return;
    }
    
    m_fadeAnimation->setStartValue(1.0);
    m_fadeAnimation->setEndValue(0.0);
    
    connect(m_fadeAnimation, &QPropertyAnimation::finished, this, [this, page]() {
        // Map page type to stacked widget index
        int pageIndex = 0;
        switch (page) {
            case MeetingPage:
                pageIndex = 0;
                break;
            case RecordingPage:
                pageIndex = 1;
                break;
            case SettingsPage:
                pageIndex = 2;
                break;
        }
        
        m_stackedWidget->setCurrentIndex(pageIndex);
        
        m_fadeAnimation->setStartValue(0.0);
        m_fadeAnimation->setEndValue(1.0);
        m_fadeAnimation->start();
        
        disconnect(m_fadeAnimation, &QPropertyAnimation::finished, this, nullptr);
    });
    
    m_fadeAnimation->start();
}

void MainWindow::updateMeetingInfo()
{
    QDateTime currentDateTime = QDateTime::currentDateTime();
    
    // Update date (Chinese format)
    QString dateStr = m_currentLocale.startsWith("zh") ? currentDateTime.toString("M月d日") : currentDateTime.toString("MMM d");
    QString weekDay;
    if (m_currentLocale.startsWith("zh")) {
        switch (currentDateTime.date().dayOfWeek()) {
            case 1: weekDay = "周一"; break;
            case 2: weekDay = "周二"; break;
            case 3: weekDay = "周三"; break;
            case 4: weekDay = "周四"; break;
            case 5: weekDay = "周五"; break;
            case 6: weekDay = "周六"; break;
            case 7: weekDay = "周日"; break;
        }
    } else {
        static const char* days[] = {"Mon","Tue","Wed","Thu","Fri","Sat","Sun"};
        weekDay = days[currentDateTime.date().dayOfWeek()-1];
    }
    
    m_dateLabel->setText(dateStr);
    
    // Update time
    QString timeStr;
    if (m_currentLocale.startsWith("zh")) {
        timeStr = QString("今天 %1 个会议已安排").arg(0);
    } else {
        timeStr = QString("Today %1 meetings scheduled").arg(0);
    }
    m_timeLabel->setText(timeStr);
}

void MainWindow::applyCurrentTheme()
{
    // Apply theme styles via ThemeManager
    const QString mainStyle = ThemeManager::instance().getMainWindowStyleSheet();
    if (m_meetingPage) m_meetingPage->setStyleSheet(mainStyle);
    if (m_settingsPage) m_settingsPage->setStyleSheet(mainStyle);
    // Ensure embedded settings tab adopts theme colors
    if (m_settingsPage) {
        if (auto tab = m_settingsPage->findChild<QTabWidget*>()) {
            const QString tabStyle = QString(
                "QTabWidget::pane { background-color: %1; }\n"
                "QTabBar::tab { color: %2; }\n"
                "QWidget { color: %2; }"
            ).arg(ThemeManager::instance().backgroundColor().name())
             .arg(ThemeManager::instance().textColor().name());
            tab->setStyleSheet(tabStyle);
        }
        if (m_settingsDialog) m_settingsDialog->applyTheme();
    }
    const QString buttonStyle = ThemeManager::instance().getButtonStyleSheet();
    if (m_quickMeetingBtn) m_quickMeetingBtn->setStyleSheet(buttonStyle);
    if (m_joinMeetingBtn) m_joinMeetingBtn->setStyleSheet(buttonStyle);
    if (m_scheduleMeetingBtn) m_scheduleMeetingBtn->setStyleSheet(buttonStyle);
    if (m_screenShareBtn) m_screenShareBtn->setStyleSheet(buttonStyle);

    // Apply Material style to sidebar and its nav buttons
    const QString sideBarStyle = ThemeManager::instance().getSideBarMaterialStyleSheet();
    if (m_sideBar) m_sideBar->setStyleSheet(sideBarStyle);
}

void MainWindow::applyLanguage(const QString &locale)
{
    m_currentLocale = locale;
    const bool zh = locale.startsWith("zh");
    // Sidebar
    if (m_meetingPageBtn) m_meetingPageBtn->setText(zh ? tr("会议") : tr("Meeting"));
    if (m_recordingPageBtn) m_recordingPageBtn->setText(zh ? tr("录制") : tr("Recording"));
    if (m_settingsPageBtn) m_settingsPageBtn->setText(zh ? tr("设置") : tr("Settings"));
    // Settings page title
    if (m_settingsTitleLabel) m_settingsTitleLabel->setText(zh ? tr("设置") : tr("Settings"));
    // Meeting page buttons：仅入会来源的按钮变为“返回会议”
    if (m_quickMeetingBtn) {
        const bool showReturn = m_isInMeeting && m_lastEntryButton == EntryQuick;
        m_quickMeetingBtn->setText(showReturn ? (zh ? tr("返回会议") : tr("Return to Meeting"))
                                             : (zh ? tr("快速会议") : tr("Quick Meeting")));
    }
    if (m_joinMeetingBtn) {
        const bool showReturn = m_isInMeeting && m_lastEntryButton == EntryJoin;
        m_joinMeetingBtn->setText(showReturn ? (zh ? tr("返回会议") : tr("Return to Meeting"))
                                            : (zh ? tr("加入会议") : tr("Join Meeting")));
    }
    if (m_scheduleMeetingBtn) m_scheduleMeetingBtn->setText(zh ? tr("预约会议") : tr("Schedule Meeting"));
    if (m_screenShareBtn) m_screenShareBtn->setText(zh ? tr("屏幕共享") : tr("Screen Share"));
    // Refresh meeting info text immediately
    updateMeetingInfo();
}

void MainWindow::onQuickMeetingClicked()
{
    // 若已在会议中，且来源为“快速会议”，则充当“返回会议”入口
    if (m_isInMeeting && m_lastEntryButton == EntryQuick) {
        if (m_meetingWindow) {
            // 若窗口处于最小化状态，则恢复
            if (m_meetingWindow->windowState() & Qt::WindowMinimized) {
                m_meetingWindow->showNormal();
            } else {
                m_meetingWindow->show();
            }
            m_meetingWindow->raise();
            m_meetingWindow->activateWindow();
        }
        else { show(); raise(); activateWindow(); }
        return;
    }
    // 显示“创建会议”对话框以收集用户名和入会设置
    // 每次都创建新的创建会议对话框，确保内存能够正确释放
    if (m_createDialog) {
        m_createDialog->deleteLater();
        m_createDialog = nullptr;
    }
    
    m_createDialog = new CreateMeetingDialog(this);
    m_createDialog->setAttribute(Qt::WA_DeleteOnClose, true);
    
    // 连接关闭信号，确保指针置空
    connect(m_createDialog, &QDialog::finished, this, [this]() {
        m_createDialog = nullptr;
    });
    connect(m_createDialog, &CreateMeetingDialog::createRequested, this, [this]() {
        if (!m_meetingManager) return;
        // 应用用户名称与会议偏好设置
        const QString name = m_createDialog->userName();
        if (!name.isEmpty()) m_meetingManager->setUserName(name);
        m_meetingManager->setAutoConnectAudio(m_createDialog->autoConnectAudio());
        m_meetingManager->setEnableCameraOnJoin(m_createDialog->enableCameraOnJoin());
        m_meetingManager->setUnmuteMicOnJoin(m_createDialog->enableMicOnJoin());
        // 美颜作为入会偏好，可以在后续视频初始化时读取
        {
            QSettings settings;
            settings.setValue("join/enableBeautyOnJoin", m_createDialog->enableBeautyOnJoin());
        }

        // 创建快速会议
        QString meetingId = m_meetingManager->createQuickMeeting();
        if (!meetingId.isEmpty()) {
            m_currentMeetingId = meetingId;
            m_isInMeeting = true;
            m_lastEntryButton = EntryQuick;
            onMeetingStarted();
        }
    });
    m_createDialog->show();
    m_createDialog->raise();
    m_createDialog->activateWindow();
}

void MainWindow::onJoinMeetingClicked()
{
    // 若已在会议中，且来源为“加入会议”，则充当“返回会议”入口
    if (m_isInMeeting && m_lastEntryButton == EntryJoin) {
        if (m_meetingWindow) {
            // 若窗口处于最小化状态，则恢复
            if (m_meetingWindow->windowState() & Qt::WindowMinimized) {
                m_meetingWindow->showNormal();
            } else {
                m_meetingWindow->show();
            }
            m_meetingWindow->raise();
            m_meetingWindow->activateWindow();
        }
        else { show(); raise(); activateWindow(); }
        return;
    }
    // 每次都创建新的加入会议对话框，确保内存能够正确释放
    if (m_joinDialog) {
        m_joinDialog->deleteLater();
        m_joinDialog = nullptr;
    }
    
    m_joinDialog = new JoinMeetingDialog(this, m_meetingManager);
    m_joinDialog->setAttribute(Qt::WA_DeleteOnClose, true);
    
    // 连接关闭信号，确保指针置空
    connect(m_joinDialog, &QDialog::finished, this, [this]() {
        m_joinDialog = nullptr;
    });

    // When user clicks join
    connect(m_joinDialog, &JoinMeetingDialog::joinRequested, this, [this]() {
        if (!m_meetingManager) return;

        // Apply user name (and persist handled by dialog)
        const QString name = m_joinDialog->userName();
        if (!name.isEmpty()) {
            m_meetingManager->setUserName(name);
        }

        const QString id = m_joinDialog->meetingId();
        if (id.isEmpty()) return;

        // Apply join preferences to manager before joining
        m_meetingManager->setAutoConnectAudio(m_joinDialog->autoConnectAudio());
        m_meetingManager->setEnableCameraOnJoin(m_joinDialog->enableCameraOnJoin());
        m_meetingManager->setUnmuteMicOnJoin(m_joinDialog->enableMicOnJoin());

        // Join meeting via manager
        if (m_meetingManager->joinMeeting(id)) {
            m_currentMeetingId = id;
            m_isInMeeting = true;
            m_lastEntryButton = EntryJoin;

            // Persist beauty preference (placeholder)
            QSettings settings;
            settings.setValue("enableBeauty", m_joinDialog->enableBeautyOnJoin());

            switchToPage(MeetingPage);
            onMeetingStarted();
        } else {
            QMessageBox::warning(this, tr("加入会议失败"), tr("请检查会议号或网络连接后重试"));
        }
    }, Qt::UniqueConnection);

    m_joinDialog->show();
    m_joinDialog->raise();
    m_joinDialog->activateWindow();
}

void MainWindow::onScheduleMeetingClicked()
{
    // Show schedule meeting dialog
    // TODO: Implement schedule meeting dialog
}

void MainWindow::onScreenShareClicked()
{
    // 首页“屏幕共享”按钮行为：
    // - 若已在会议中：切换屏幕共享，并将会议窗口置前
    // - 若未入会：发起快速会议并自动开启屏幕共享
    if (!m_meetingManager) return;

    if (m_isInMeeting) {
        // 会中直接切换共享状态
        m_meetingManager->toggleScreenShare();
        // 置前会议窗口，便于用户看到共享状态变化
        if (m_meetingWindow) {
            if (m_meetingWindow->windowState() & Qt::WindowMinimized) {
                m_meetingWindow->showNormal();
            } else {
                m_meetingWindow->show();
            }
            m_meetingWindow->raise();
            m_meetingWindow->activateWindow();
        }
        return;
    }

    // 未入会：发起快速会议，并立即开启共享
    const QString meetingId = m_meetingManager->createQuickMeeting();
    if (!meetingId.isEmpty()) {
        m_currentMeetingId = meetingId;
        m_isInMeeting = true;
        m_lastEntryButton = EntryQuick;
        onMeetingStarted();

        // 入会后立即开启屏幕共享（若当前未共享）
        if (!m_meetingManager->isScreenSharing()) {
            m_meetingManager->toggleScreenShare();
        }
        // 置前会议窗口
        if (m_meetingWindow) {
            if (m_meetingWindow->windowState() & Qt::WindowMinimized) {
                m_meetingWindow->showNormal();
            } else {
                m_meetingWindow->show();
            }
            m_meetingWindow->raise();
            m_meetingWindow->activateWindow();
        }
    } else {
        QMessageBox::warning(this, tr("创建会议失败"), tr("请检查网络连接后重试"));
    }
}

void MainWindow::onSettingsClicked()
{
    // 每次都创建新的设置对话框，确保内存能够正确释放
    if (m_settingsDialog) {
        m_settingsDialog->deleteLater();
        m_settingsDialog = nullptr;
    }
    
    m_settingsDialog = new SettingsDialog(this);
    m_settingsDialog->setAttribute(Qt::WA_DeleteOnClose, true);
    
    // 连接关闭信号，确保指针置空
    connect(m_settingsDialog, &QDialog::finished, this, [this]() {
        m_settingsDialog = nullptr;
    });
    
    m_settingsDialog->show();
}

void MainWindow::onMeetingPageClicked()
{
    // Update sidebar button states
    m_meetingPageBtn->setChecked(true);
    m_recordingPageBtn->setChecked(false);
    m_settingsPageBtn->setChecked(false);
    
    // Switch to meeting page
    switchToPage(MeetingPage);
}

void MainWindow::onRecordingPageClicked()
{
    // Update sidebar button states
    m_meetingPageBtn->setChecked(false);
    m_recordingPageBtn->setChecked(true);
    m_settingsPageBtn->setChecked(false);
    
    // Switch to recording page
    switchToPage(RecordingPage);
}

void MainWindow::onSettingsPageClicked()
{
    // Update sidebar button states
    m_meetingPageBtn->setChecked(false);
    m_recordingPageBtn->setChecked(false);
    m_settingsPageBtn->setChecked(true);
    
    // Switch to settings page
    switchToPage(SettingsPage);
}

void MainWindow::onMeetingStarted()
{
    // 创建或显示独立会议窗口
    if (!m_meetingWindow) {
        m_meetingWindow = new MeetingWindow(nullptr);
        // 将已存在的会议与聊天控件重挂到会议窗口
        if (m_meetingWidget) m_meetingWidget->hide();
        if (m_chatWidget) m_chatWidget->hide();
        m_meetingWindow->setMeetingWidgets(m_meetingWidget, m_chatWidget);
        connect(m_meetingWindow, &MeetingWindow::meetingWindowClosed, this, [this]() {
            // 会议窗口关闭视为退会
            if (m_meetingManager) m_meetingManager->leaveMeeting();
            onMeetingEnded();
        });
    }
    m_meetingWindow->setMeetingTitle(m_currentMeetingId);
    m_meetingWindow->show();
    m_meetingWindow->raise();
    m_meetingWindow->activateWindow();

    // 同步聊天用户身份（使用 MeetingManager 的当前用户信息）
    if (m_meetingManager && m_chatWidget) {
        m_chatWidget->setCurrentUserInfo(m_meetingManager->getCurrentUserId(), m_meetingManager->getCurrentUserName());
    }

    // 将当前参与者列表同步到会议视频区（包括本地用户）
    if (m_meetingManager && m_meetingWidget) {
        const auto participants = m_meetingManager->getParticipants();
        for (const auto &p : participants) {
            m_meetingWidget->addParticipant(p.userId, p.userName);
            m_meetingWidget->updateParticipantVideo(p.userId, !p.isVideoMuted);
            m_meetingWidget->updateParticipantAudio(p.userId, p.isAudioMuted);
        }
        // 初始化本地按钮状态一致性
        m_meetingWidget->setAudioMuted(m_meetingManager->isAudioMuted());
        m_meetingWidget->setVideoMuted(m_meetingManager->isVideoMuted());
        m_meetingWidget->setScreenSharing(m_meetingManager->isScreenSharing());
        m_meetingWidget->setRecording(m_meetingManager->isRecording());
    }

    // 主窗口保持不阻塞，主页元素无需隐藏
    if (m_chatWidget) m_chatWidget->hide();
    // 入会后将来源按钮高亮为淡黄色“返回会议”，并禁用其他三个按钮
    const bool zh = m_currentLocale.startsWith("zh");
    const QString defaultButtonStyle = ThemeManager::instance().getButtonStyleSheet();
    const QString returnButtonStyle = QString(
        "QPushButton {\n"
        "    background-color: #FFE58F;\n"  // 淡黄色
        "    border: none;\n"
        "    border-radius: 8px;\n"
        "    color: %1;\n"
        "    font-size: 14px;\n"
        "    font-weight: bold;\n"
        "    padding: 8px 16px;\n"
        "}\n"
        "QPushButton:hover {\n"
        "    background-color: #FFD666;\n"
        "}\n"
        "QPushButton:pressed {\n"
        "    background-color: #FADB14;\n"
        "}"
    ).arg(ThemeManager::instance().textColor().name());

    if (m_lastEntryButton == EntryQuick) {
        if (m_quickMeetingBtn) {
            m_quickMeetingBtn->setText(zh ? tr("返回会议") : tr("Return to Meeting"));
            m_quickMeetingBtn->setStyleSheet(returnButtonStyle);
            m_quickMeetingBtn->setEnabled(true);
        }
        if (m_joinMeetingBtn) { m_joinMeetingBtn->setEnabled(false); m_joinMeetingBtn->setStyleSheet(defaultButtonStyle); }
        if (m_scheduleMeetingBtn) { m_scheduleMeetingBtn->setEnabled(false); m_scheduleMeetingBtn->setStyleSheet(defaultButtonStyle); }
        if (m_screenShareBtn) { m_screenShareBtn->setEnabled(false); m_screenShareBtn->setStyleSheet(defaultButtonStyle); }
    } else if (m_lastEntryButton == EntryJoin) {
        if (m_joinMeetingBtn) {
            m_joinMeetingBtn->setText(zh ? tr("返回会议") : tr("Return to Meeting"));
            m_joinMeetingBtn->setStyleSheet(returnButtonStyle);
            m_joinMeetingBtn->setEnabled(true);
        }
        if (m_quickMeetingBtn) { m_quickMeetingBtn->setEnabled(false); m_quickMeetingBtn->setStyleSheet(defaultButtonStyle); }
        if (m_scheduleMeetingBtn) { m_scheduleMeetingBtn->setEnabled(false); m_scheduleMeetingBtn->setStyleSheet(defaultButtonStyle); }
        if (m_screenShareBtn) { m_screenShareBtn->setEnabled(false); m_screenShareBtn->setStyleSheet(defaultButtonStyle); }
    }
}

void MainWindow::onMeetingEnded()
{
    m_isInMeeting = false;
    m_currentMeetingId.clear();
    m_lastEntryButton = EntryNone;
    setWindowTitle("NexRoom");
    switchToPage(MeetingPage);

    // 恢复首页元素，隐藏会议组件
    if (m_buttonFrame) m_buttonFrame->show();
    if (m_logoLabel) m_logoLabel->show();
    if (m_meetingWidget) m_meetingWidget->hide();
    if (m_chatWidget) m_chatWidget->hide();

    // 退会后恢复按钮文案（不涉及禁用/启用）
    const bool zh = m_currentLocale.startsWith("zh");
    const QString defaultButtonStyle = ThemeManager::instance().getButtonStyleSheet();
    if (m_quickMeetingBtn) {
        m_quickMeetingBtn->setText(zh ? tr("快速会议") : tr("Quick Meeting"));
        m_quickMeetingBtn->setStyleSheet(defaultButtonStyle);
        m_quickMeetingBtn->setEnabled(true);
    }
    if (m_joinMeetingBtn) {
        m_joinMeetingBtn->setText(zh ? tr("加入会议") : tr("Join Meeting"));
        m_joinMeetingBtn->setStyleSheet(defaultButtonStyle);
        m_joinMeetingBtn->setEnabled(true);
    }
    // 退会后保持“预约会议”“屏幕共享”禁用状态，不恢复可点击
    if (m_scheduleMeetingBtn) {
        m_scheduleMeetingBtn->setStyleSheet(defaultButtonStyle);
        m_scheduleMeetingBtn->setEnabled(false);
        m_scheduleMeetingBtn->setToolTip(tr("预约会议暂未开放"));
    }
    if (m_screenShareBtn) {
        m_screenShareBtn->setStyleSheet(defaultButtonStyle);
        m_screenShareBtn->setEnabled(false);
        m_screenShareBtn->setToolTip(tr("屏幕共享暂未开放"));
    }

    // 关闭并释放会议窗口，同时恢复控件父级为主窗口
    if (m_meetingWindow) {
        if (m_meetingWidget) m_meetingWidget->setParent(this), m_meetingWidget->hide();
        if (m_chatWidget) m_chatWidget->setParent(this), m_chatWidget->hide();
        m_meetingWindow->close();
        m_meetingWindow->deleteLater();  // 确保内存被正确释放
        m_meetingWindow = nullptr;
    }
}

// 托盘相关方法已移除

void MainWindow::closeEvent(QCloseEvent *event)
{
    // 优雅退出：确保所有顶层窗口与对话框关闭，并断开会议，避免资源泄漏
    if (m_meetingManager) {
        m_meetingManager->leaveMeeting();
    }

    // 关闭独立会议窗口（顶层）
    if (m_meetingWindow) {
        m_meetingWindow->close();
        m_meetingWindow = nullptr;
    }
    // 关闭可能仍然打开的对话框
    if (m_joinDialog) { m_joinDialog->close(); m_joinDialog = nullptr; }
    if (m_createDialog) { m_createDialog->close(); m_createDialog = nullptr; }
    if (m_inviteDialog) { m_inviteDialog->close(); m_inviteDialog = nullptr; }
    if (m_settingsDialog) { m_settingsDialog->close(); m_settingsDialog = nullptr; }

    // 停止定时器
    if (m_timeUpdateTimer) { m_timeUpdateTimer->stop(); }

    // 确保其余顶层窗口一并关闭
    QApplication::closeAllWindows();

    event->accept();
    QMainWindow::closeEvent(event);
    // 触发应用事件循环退出（防止因其他顶层窗口存在而不退出）
    QCoreApplication::quit();
}

void MainWindow::changeEvent(QEvent *event)
{
    // 移除最小化到托盘逻辑，保持默认窗口状态变更处理
    QMainWindow::changeEvent(event);
}

void MainWindow::resizeEvent(QResizeEvent *event)
{
    QMainWindow::resizeEvent(event);
    // Handle resize if needed
}