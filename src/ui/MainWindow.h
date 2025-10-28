#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QStackedWidget>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGridLayout>
#include <QPushButton>
#include <QLabel>
#include <QLineEdit>
#include <QFrame>
#include <QSystemTrayIcon>
#include <QMenu>
#include <QAction>
#include <QTimer>
#include <QPropertyAnimation>
#include <QGraphicsOpacityEffect>

QT_BEGIN_NAMESPACE
class QStackedWidget;
class QVBoxLayout;
class QHBoxLayout;
QT_END_NAMESPACE

class MeetingWidget;
class ChatWidget;
class SettingsDialog;
class InviteDialog;
class SystemTray;
class MeetingManager;

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

    enum PageType {
        HomePage,
        MeetingPage,
        SettingsPage
    };

protected:
    void closeEvent(QCloseEvent *event) override;
    void changeEvent(QEvent *event) override;
    void resizeEvent(QResizeEvent *event) override;

private slots:
    void onQuickMeetingClicked();
    void onJoinMeetingClicked();
    void onScheduleMeetingClicked();
    void onScreenShareClicked();
    void onSettingsClicked();
    void onMeetingStarted();
    void onMeetingEnded();
    void onTrayIconActivated(QSystemTrayIcon::ActivationReason reason);
    void showMainWindow();
    void hideToTray();

private:
    void setupUI();
    void setupHomePageUI();
    void setupMeetingPageUI();
    void setupSystemTray();
    void setupConnections();
    void setupAnimations();
    void switchToPage(PageType page);
    void updateMeetingInfo();
    void applyCurrentTheme();
    
    // UI Components
    QWidget *m_centralWidget;
    QStackedWidget *m_stackedWidget;
    
    // Home page components
    QWidget *m_homePage;
    QVBoxLayout *m_homeLayout;
    QLabel *m_logoLabel;
    QLabel *m_dateLabel;
    QLabel *m_timeLabel;
    QFrame *m_buttonFrame;
    QGridLayout *m_buttonLayout;
    
    // Meeting buttons
    QPushButton *m_quickMeetingBtn;
    QPushButton *m_joinMeetingBtn;
    QPushButton *m_scheduleMeetingBtn;
    QPushButton *m_screenShareBtn;
    
    // Meeting page components
    QWidget *m_meetingPage;
    MeetingWidget *m_meetingWidget;
    ChatWidget *m_chatWidget;
    InviteDialog *m_inviteDialog;
    class JoinMeetingDialog *m_joinDialog;
    
    // Settings
    SettingsDialog *m_settingsDialog;
    
    // System integration
    SystemTray *m_systemTray;
    QSystemTrayIcon *m_trayIcon;
    QMenu *m_trayMenu;
    
    // Core components
    MeetingManager *m_meetingManager;
    
    // UI state
    bool m_isInMeeting;
    QString m_currentMeetingId;
    bool m_minimizeToTrayEnabled;
    
    // Animations
    QPropertyAnimation *m_fadeAnimation;
    QGraphicsOpacityEffect *m_opacityEffect;
    
    // Timer for updating time
    QTimer *m_timeUpdateTimer;
};

#endif // MAINWINDOW_H