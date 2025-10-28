#ifndef JOINMEETINGDIALOG_H
#define JOINMEETINGDIALOG_H

#include <QDialog>
#include <QString>

class QLabel;
class QComboBox;
class QLineEdit;
class QCheckBox;
class QPushButton;

class JoinMeetingDialog : public QDialog
{
    Q_OBJECT
public:
    explicit JoinMeetingDialog(QWidget *parent = nullptr);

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
};

#endif // JOINMEETINGDIALOG_H