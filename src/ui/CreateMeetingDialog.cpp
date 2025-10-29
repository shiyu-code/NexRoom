#include "CreateMeetingDialog.h"

#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QFormLayout>
#include <QGroupBox>
#include <QLabel>
#include <QLineEdit>
#include <QCheckBox>
#include <QPushButton>
#include <QSettings>
#include <QApplication>

CreateMeetingDialog::CreateMeetingDialog(QWidget *parent)
    : QDialog(parent)
    , m_titleLabel(nullptr)
    , m_userNameLabel(nullptr)
    , m_userNameEdit(nullptr)
    , m_settingsLabel(nullptr)
    , m_autoConnectAudioCheck(nullptr)
    , m_enableCameraCheck(nullptr)
    , m_enableMicCheck(nullptr)
    , m_enableBeautyCheck(nullptr)
    , m_createButton(nullptr)
{
    setAttribute(Qt::WA_DeleteOnClose, true);
    setupUI();
}

void CreateMeetingDialog::setupUI()
{
    setWindowTitle(tr("创建会议"));
    setModal(true);
    resize(480, 360);

    auto *mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(16, 16, 16, 16);
    mainLayout->setSpacing(12);

    // Title
    m_titleLabel = new QLabel(tr("创建会议"), this);
    QFont titleFont = m_titleLabel->font();
    titleFont.setPointSize(titleFont.pointSize() + 4);
    titleFont.setBold(true);
    m_titleLabel->setFont(titleFont);
    mainLayout->addWidget(m_titleLabel);

    // Info group: user name
    auto *infoGroup = new QGroupBox(tr("创建会议"), this);
    auto *infoForm = new QFormLayout(infoGroup);
    infoForm->setHorizontalSpacing(12);
    infoForm->setVerticalSpacing(8);

    m_userNameLabel = new QLabel(tr("创建用户名"), this);
    m_userNameEdit = new QLineEdit(this);
    {
        QSettings settings;
        m_userNameEdit->setText(settings.value("userName", tr("会议小助手")).toString());
    }
    infoForm->addRow(m_userNameLabel, m_userNameEdit);
    mainLayout->addWidget(infoGroup);

    // Settings group
    auto *settingsGroup = new QGroupBox(tr("会议设置"), this);
    auto *settingsLayout = new QVBoxLayout(settingsGroup);

    m_autoConnectAudioCheck = new QCheckBox(tr("自动连接音频"), this);
    m_enableCameraCheck = new QCheckBox(tr("开启摄像头"), this);
    m_enableMicCheck = new QCheckBox(tr("开启麦克风"), this);
    m_enableBeautyCheck = new QCheckBox(tr("开启美颜"), this);

    // Defaults; can read persisted join prefs for consistency
    {
        QSettings settings;
        m_autoConnectAudioCheck->setChecked(settings.value("join/autoConnectAudio", true).toBool());
        m_enableCameraCheck->setChecked(settings.value("join/enableCameraOnJoin", false).toBool());
        m_enableMicCheck->setChecked(settings.value("join/enableMicOnJoin", false).toBool());
        m_enableBeautyCheck->setChecked(settings.value("join/enableBeautyOnJoin", false).toBool());
    }

    settingsLayout->addWidget(m_autoConnectAudioCheck);
    settingsLayout->addWidget(m_enableCameraCheck);
    settingsLayout->addWidget(m_enableMicCheck);
    settingsLayout->addWidget(m_enableBeautyCheck);
    mainLayout->addWidget(settingsGroup);

    // Create button at bottom
    m_createButton = new QPushButton(tr("创建会议"), this);
    m_createButton->setCursor(Qt::PointingHandCursor);
    m_createButton->setDefault(true);
    connect(m_createButton, &QPushButton::clicked, this, &CreateMeetingDialog::onCreateClicked);
    mainLayout->addWidget(m_createButton);
}

QString CreateMeetingDialog::userName() const
{
    return m_userNameEdit ? m_userNameEdit->text().trimmed() : QString();
}

bool CreateMeetingDialog::autoConnectAudio() const
{
    return m_autoConnectAudioCheck && m_autoConnectAudioCheck->isChecked();
}

bool CreateMeetingDialog::enableCameraOnJoin() const
{
    return m_enableCameraCheck && m_enableCameraCheck->isChecked();
}

bool CreateMeetingDialog::enableMicOnJoin() const
{
    return m_enableMicCheck && m_enableMicCheck->isChecked();
}

bool CreateMeetingDialog::enableBeautyOnJoin() const
{
    return m_enableBeautyCheck && m_enableBeautyCheck->isChecked();
}

void CreateMeetingDialog::onCreateClicked()
{
    // Persist basic preferences similar to join dialog for consistency
    {
        QSettings settings;
        if (!userName().isEmpty()) settings.setValue("userName", userName());
        settings.setValue("join/autoConnectAudio", autoConnectAudio());
        settings.setValue("join/enableCameraOnJoin", enableCameraOnJoin());
        settings.setValue("join/enableMicOnJoin", enableMicOnJoin());
        settings.setValue("join/enableBeautyOnJoin", enableBeautyOnJoin());
    }

    emit createRequested();
    accept();
}