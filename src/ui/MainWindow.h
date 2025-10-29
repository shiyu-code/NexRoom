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
#include <QTimer>
#include <QPropertyAnimation>
#include <QGraphicsOpacityEffect>
#include <QPointer>

QT_BEGIN_NAMESPACE
class QStackedWidget;
class QVBoxLayout;
class QHBoxLayout;
QT_END_NAMESPACE

class MeetingWidget;
class ChatWidget;
class MeetingWindow;
class SettingsDialog;
class InviteDialog;
class MeetingManager;
class CreateMeetingDialog;

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

    enum PageType {
        MeetingPage,
        RecordingPage,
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
    
    void onMeetingPageClicked();
    void onRecordingPageClicked();
    void onSettingsPageClicked();

private:
    void setupUI();
    void setupSideBar();
    void setupMeetingPageUI();
    void setupRecordingPageUI();
    void setupSettingsPageUI();
    void setupConnections();
    void setupAnimations();
    void switchToPage(PageType page);
    void updateMeetingInfo();
    void applyCurrentTheme();
    void applyLanguage(const QString &locale);
    
    // UI Components
    QWidget *m_centralWidget;
    QHBoxLayout *m_mainLayout;
    
    // Sidebar components
    QWidget *m_sideBar;
    QVBoxLayout *m_sideBarLayout;
    QPushButton *m_meetingPageBtn;
    QPushButton *m_recordingPageBtn;
    QPushButton *m_settingsPageBtn;
    
    // Content area
    QStackedWidget *m_stackedWidget;
    
    // Meeting page components
    QWidget *m_meetingPage;
    QVBoxLayout *m_meetingLayout;
    QLabel *m_logoLabel;
    QLabel *m_dateLabel;
    QLabel *m_timeLabel;
    QFrame *m_buttonFrame;
    QGridLayout *m_buttonLayout;
    QPushButton *m_quickMeetingBtn;
    QPushButton *m_joinMeetingBtn;
    QPushButton *m_scheduleMeetingBtn;
    QPushButton *m_screenShareBtn;
    
    // In-meeting components
    MeetingWidget *m_meetingWidget;
    ChatWidget *m_chatWidget;
    QPointer<MeetingWindow> m_meetingWindow;
    QPointer<InviteDialog> m_inviteDialog;
    QPointer<class JoinMeetingDialog> m_joinDialog;
    QPointer<CreateMeetingDialog> m_createDialog;
    
    // Recording page components
    QWidget *m_recordingPage;
    QVBoxLayout *m_recordingLayout;
    QLabel *m_recordingLabel;
    
    // Settings page components
    QWidget *m_settingsPage;
    QPointer<SettingsDialog> m_settingsDialog;
    QLabel *m_settingsTitleLabel;
    
    // System integration
    
    
    // Core components
    MeetingManager *m_meetingManager;
    
    // UI state
    bool m_isInMeeting;
    QString m_currentMeetingId;
    
    QString m_currentLocale;
    enum EntryButton { EntryNone, EntryQuick, EntryJoin };
    EntryButton m_lastEntryButton{EntryNone};
    
    // Animations
    QPropertyAnimation *m_fadeAnimation;
    QGraphicsOpacityEffect *m_opacityEffect;
    
    // Timer for updating time
    QTimer *m_timeUpdateTimer;
};

#endif // MAINWINDOW_H