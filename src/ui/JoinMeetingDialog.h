#ifndef JOINMEETINGDIALOG_H
#define JOINMEETINGDIALOG_H

#include <QDialog>
#include <QString>
#include <QPointer>

class QLabel;
class QComboBox;
class QLineEdit;
class QCheckBox;
class QPushButton;
class QVideoWidget;
class QProgressBar;
class QWidget;
class QVBoxLayout;
class MeetingManager;

class JoinMeetingDialog : public QDialog
{
    Q_OBJECT
public:
    explicit JoinMeetingDialog(QWidget *parent = nullptr, MeetingManager *manager = nullptr);
    ~JoinMeetingDialog() override;

    QString meetingId() const;
    QString userName() const;
    bool persistUserName() const;
    bool autoConnectAudio() const;
    bool enableCameraOnJoin() const;
    bool enableMicOnJoin() const;
    bool enableBeautyOnJoin() const;

signals:
    void joinRequested();

private slots:
    void onJoinClicked();
    void onClearMeetingId();
    void onBeautyLinkClicked();

private:
    void setupUI();
    QString normalizedMeetingId(const QString &text) const;
    void initPreviewIfAvailable();
    void cleanupPreview();

protected:
    void closeEvent(QCloseEvent *event) override;

private:
    QLabel *m_titleLabel;
    QLabel *m_meetingIdLabel;
    QComboBox *m_meetingIdCombo;
    QPushButton *m_clearIdBtn;

    QLabel *m_userNameLabel;
    QLineEdit *m_userNameEdit;
    QCheckBox *m_persistNameCheck;

    QLabel *m_settingsLabel;
    QCheckBox *m_autoConnectAudioCheck;
    QCheckBox *m_enableCameraCheck;
    QCheckBox *m_enableMicCheck;
    QCheckBox *m_enableBeautyCheck;
    QLabel *m_beautyHintLabel;

    QPushButton *m_joinButton;

    // Pre-join preview
    MeetingManager *m_meetingManager;
    QComboBox *m_cameraDeviceCombo;
    QComboBox *m_microphoneDeviceCombo;
    QPointer<QVideoWidget> m_previewWidget;
    QProgressBar *m_micLevelBar;
    QCheckBox *m_previewCameraCheck;
    QPushButton *m_speakerTestButton;
    QWidget *m_previewContainer;
    QVBoxLayout *m_previewLayout;
    bool m_speakerTesting;
};

#endif // JOINMEETINGDIALOG_H