#include "MainWindow.h"
#include "MeetingWidget.h"
#include "ChatWidget.h"
#include "SettingsDialog.h"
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
#include <QSystemTrayIcon>
#include <QMenu>
#include <QAction>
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
    , m_homePage(nullptr)
    , m_meetingPage(nullptr)
    , m_meetingWidget(nullptr)
    , m_chatWidget(nullptr)
    , m_settingsDialog(nullptr)
    , m_systemTray(nullptr)
    , m_trayIcon(nullptr)
    , m_meetingManager(nullptr)
    , m_isInMeeting(false)
    , m_timeUpdateTimer(nullptr)
{
    setupUI();
    setupSystemTray();
    // Initialize core components before establishing connections
    m_meetingManager = new MeetingManager(this);
    setupConnections();
    setupAnimations();
    
    // Apply theme
    applyCurrentTheme();
    
    // Load behavior settings
    {
        QSettings settings;
        m_minimizeToTrayEnabled = settings.value("minimizeToTray", true).toBool();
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
    
    m_stackedWidget = new QStackedWidget(m_centralWidget);
    
    QVBoxLayout *mainLayout = new QVBoxLayout(m_centralWidget);
    mainLayout->setContentsMargins(0, 0, 0, 0);
    mainLayout->addWidget(m_stackedWidget);
    
    setupHomePageUI();
    setupMeetingPageUI();
    
    // Set initial page without animation to ensure visibility at startup
    m_stackedWidget->setCurrentIndex(static_cast<int>(HomePage));
}

void MainWindow::setupHomePageUI()
{
    m_homePage = new QWidget();
    m_homePage->setObjectName("homePage");
    
    m_homeLayout = new QVBoxLayout(m_homePage);
    m_homeLayout->setSpacing(30);
    m_homeLayout->setContentsMargins(40, 40, 40, 40);
    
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
    
    m_screenShareBtn = new QPushButton();
    m_screenShareBtn->setObjectName("screenShareBtn");
    m_screenShareBtn->setText("共享屏幕");
    m_screenShareBtn->setMinimumSize(120, 120);
    m_screenShareBtn->setMaximumSize(120, 120);
    
    // Initial button styles will be applied in applyCurrentTheme()
    
    // Add buttons to grid layout (2x2 grid)
    m_buttonLayout->addWidget(m_quickMeetingBtn, 0, 0);
    m_buttonLayout->addWidget(m_joinMeetingBtn, 0, 1);
    m_buttonLayout->addWidget(m_scheduleMeetingBtn, 1, 0);
    m_buttonLayout->addWidget(m_screenShareBtn, 1, 1);
    
    // Add widgets to home layout
    m_homeLayout->addStretch();
    m_homeLayout->addWidget(m_logoLabel);
    m_homeLayout->addWidget(dateTimeWidget);
    m_homeLayout->addStretch();
    
    QHBoxLayout *buttonContainerLayout = new QHBoxLayout();
    buttonContainerLayout->addStretch();
    buttonContainerLayout->addWidget(m_buttonFrame);
    buttonContainerLayout->addStretch();
    
    m_homeLayout->addLayout(buttonContainerLayout);
    m_homeLayout->addStretch();
    
    // Add home page to stacked widget
    m_stackedWidget->addWidget(m_homePage);
}

void MainWindow::setupMeetingPageUI()
{
    m_meetingPage = new QWidget();
    m_meetingPage->setObjectName("meetingPage");
    
    QHBoxLayout *meetingLayout = new QHBoxLayout(m_meetingPage);
    meetingLayout->setContentsMargins(0, 0, 0, 0);
    meetingLayout->setSpacing(0);
    
    // Meeting widget (video area)
    m_meetingWidget = new MeetingWidget(m_meetingPage);
    meetingLayout->addWidget(m_meetingWidget, 3); // 3/4 of the width
    
    // Chat widget (side panel)
    m_chatWidget = new ChatWidget(m_meetingPage);
    m_chatWidget->setMaximumWidth(300);
    m_chatWidget->setMinimumWidth(250);
    // 默认显示聊天面板，可按聊天按钮切换显隐
    m_chatWidget->setVisible(true);
    meetingLayout->addWidget(m_chatWidget, 1); // 1/4 of the width
    
    // Add meeting page to stacked widget
    m_stackedWidget->addWidget(m_meetingPage);
}

void MainWindow::setupSystemTray()
{
    if (!QSystemTrayIcon::isSystemTrayAvailable()) {
        return;
    }
    
    m_trayIcon = new QSystemTrayIcon(this);
    m_trayIcon->setIcon(QIcon(":/icons/app_icon.png"));
    m_trayIcon->setToolTip("NexRoom");
    
    // Create tray menu
    m_trayMenu = new QMenu(this);
    
    QAction *showAction = new QAction(tr("显示主窗口"), this);
    connect(showAction, &QAction::triggered, this, &MainWindow::showMainWindow);
    
    QAction *quitAction = new QAction(tr("退出"), this);
    connect(quitAction, &QAction::triggered, qApp, &QApplication::quit);
    
    m_trayMenu->addAction(showAction);
    m_trayMenu->addSeparator();
    m_trayMenu->addAction(quitAction);
    
    m_trayIcon->setContextMenu(m_trayMenu);
    m_trayIcon->show();
}

void MainWindow::setupConnections()
{
    // Button connections
    connect(m_quickMeetingBtn, &QPushButton::clicked, this, &MainWindow::onQuickMeetingClicked);
    connect(m_joinMeetingBtn, &QPushButton::clicked, this, &MainWindow::onJoinMeetingClicked);
    connect(m_scheduleMeetingBtn, &QPushButton::clicked, this, &MainWindow::onScheduleMeetingClicked);
    connect(m_screenShareBtn, &QPushButton::clicked, this, &MainWindow::onScreenShareClicked);
    
    // System tray connections
    if (m_trayIcon) {
        connect(m_trayIcon, &QSystemTrayIcon::activated, this, &MainWindow::onTrayIconActivated);
    }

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
    }

    // MeetingManager -> ChatWidget display incoming messages
    if (m_meetingManager) {
        connect(m_meetingManager, &MeetingManager::chatMessageReceived, this,
                [this](const QString &userId, const QString &message, const QDateTime &timestamp) {
            if (!m_chatWidget) return;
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
        m_stackedWidget->setCurrentIndex(static_cast<int>(page));
        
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
    QString dateStr = currentDateTime.toString("M月d日");
    QString weekDay;
    switch (currentDateTime.date().dayOfWeek()) {
        case 1: weekDay = "周一"; break;
        case 2: weekDay = "周二"; break;
        case 3: weekDay = "周三"; break;
        case 4: weekDay = "周四"; break;
        case 5: weekDay = "周五"; break;
        case 6: weekDay = "周六"; break;
        case 7: weekDay = "周日"; break;
    }
    
    m_dateLabel->setText(dateStr);
    
    // Update time
    QString timeStr = QString("今天 %1 个会议已安排").arg(0); // TODO: Get actual meeting count
    m_timeLabel->setText(timeStr);
}

void MainWindow::applyCurrentTheme()
{
    // Apply theme styles via ThemeManager
    m_homePage->setStyleSheet(ThemeManager::instance().getMainWindowStyleSheet());
    const QString buttonStyle = ThemeManager::instance().getButtonStyleSheet();
    if (m_quickMeetingBtn) m_quickMeetingBtn->setStyleSheet(buttonStyle);
    if (m_joinMeetingBtn) m_joinMeetingBtn->setStyleSheet(buttonStyle);
    if (m_scheduleMeetingBtn) m_scheduleMeetingBtn->setStyleSheet(buttonStyle);
    if (m_screenShareBtn) m_screenShareBtn->setStyleSheet(buttonStyle);
}

void MainWindow::onQuickMeetingClicked()
{
    // Start a quick meeting
    if (m_meetingManager) {
        QString meetingId = m_meetingManager->createQuickMeeting();
        if (!meetingId.isEmpty()) {
            m_currentMeetingId = meetingId;
            m_isInMeeting = true;
            switchToPage(MeetingPage);
            onMeetingStarted();
        }
    }
}

void MainWindow::onJoinMeetingClicked()
{
    // Show join meeting dialog
    // TODO: Implement join meeting dialog
}

void MainWindow::onScheduleMeetingClicked()
{
    // Show schedule meeting dialog
    // TODO: Implement schedule meeting dialog
}

void MainWindow::onScreenShareClicked()
{
    // Start screen sharing
    // TODO: Implement screen sharing
}

void MainWindow::onSettingsClicked()
{
    if (!m_settingsDialog) {
        m_settingsDialog = new SettingsDialog(this);
    }
    m_settingsDialog->show();
}

void MainWindow::onMeetingStarted()
{
    setWindowTitle(QString("NexRoom - 会议中 (%1)").arg(m_currentMeetingId));
}

void MainWindow::onMeetingEnded()
{
    m_isInMeeting = false;
    m_currentMeetingId.clear();
    setWindowTitle("NexRoom");
    switchToPage(HomePage);
}

void MainWindow::onTrayIconActivated(QSystemTrayIcon::ActivationReason reason)
{
    switch (reason) {
        case QSystemTrayIcon::Trigger:
        case QSystemTrayIcon::DoubleClick:
            showMainWindow();
            break;
        default:
            break;
    }
}

void MainWindow::showMainWindow()
{
    show();
    raise();
    activateWindow();
}

void MainWindow::hideToTray()
{
    if (m_minimizeToTrayEnabled && m_trayIcon && m_trayIcon->isVisible()) {
        hide();
    }
}

void MainWindow::closeEvent(QCloseEvent *event)
{
    if (m_minimizeToTrayEnabled && m_trayIcon && m_trayIcon->isVisible()) {
        QMessageBox::information(this, tr("系统托盘"),
                                tr("程序将继续在系统托盘中运行。要终止程序，"
                                   "请在系统托盘图标上右键选择退出。"));
        hide();
        event->ignore();
    } else {
        event->accept();
    }
}

void MainWindow::changeEvent(QEvent *event)
{
    if (event->type() == QEvent::WindowStateChange) {
        if (m_minimizeToTrayEnabled && isMinimized() && m_trayIcon && m_trayIcon->isVisible()) {
            hideToTray();
        }
    }
    QMainWindow::changeEvent(event);
}

void MainWindow::resizeEvent(QResizeEvent *event)
{
    QMainWindow::resizeEvent(event);
    // Handle resize if needed
}