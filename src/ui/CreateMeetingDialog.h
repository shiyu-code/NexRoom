#ifndef CREATEMEETINGDIALOG_H
#define CREATEMEETINGDIALOG_H

#include <QDialog>

class QLabel;
class QLineEdit;
class QCheckBox;
class QPushButton;

class CreateMeetingDialog : public QDialog {
    Q_OBJECT
public:
    explicit CreateMeetingDialog(QWidget *parent = nullptr);
    ~CreateMeetingDialog() = default;

    QString userName() const;
    bool autoConnectAudio() const;
    bool enableCameraOnJoin() const;
    bool enableMicOnJoin() const;
    bool enableBeautyOnJoin() const;

signals:
    void createRequested();

private slots:
    void onCreateClicked();

private:
    void setupUI();

    QLabel *m_titleLabel;
    QLabel *m_userNameLabel;
    QLineEdit *m_userNameEdit;

    QLabel *m_settingsLabel;
    QCheckBox *m_autoConnectAudioCheck;
    QCheckBox *m_enableCameraCheck;
    QCheckBox *m_enableMicCheck;
    QCheckBox *m_enableBeautyCheck;

    QPushButton *m_createButton;
};

#endif // CREATEMEETINGDIALOG_H