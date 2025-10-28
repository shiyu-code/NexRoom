#include "JoinMeetingDialog.h"
#include "SettingsDialog.h"

#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGridLayout>
#include <QLabel>
#include <QComboBox>
#include <QLineEdit>
#include <QCheckBox>
#include <QPushButton>
#include <QDialogButtonBox>
#include <QRegularExpression>
#include <QRegularExpressionValidator>
#include <QSettings>
#include <QStyle>
#include <QApplication>

JoinMeetingDialog::JoinMeetingDialog(QWidget *parent)
    : QDialog(parent)
    , m_titleLabel(nullptr)
    , m_meetingIdLabel(nullptr)
    , m_meetingIdCombo(nullptr)
    , m_clearIdBtn(nullptr)
    , m_userNameLabel(nullptr)
    , m_userNameEdit(nullptr)
    , m_persistNameCheck(nullptr)
    , m_settingsLabel(nullptr)
    , m_autoConnectAudioCheck(nullptr)
    , m_enableCameraCheck(nullptr)
    , m_enableMicCheck(nullptr)
    , m_enableBeautyCheck(nullptr)
    , m_beautyHintLabel(nullptr)
    , m_joinButton(nullptr)
{
    setWindowTitle(tr("加入会议"));
    setModal(true);
    setMinimumWidth(380);
    setupUI();
}

void JoinMeetingDialog::setupUI()
{
    auto *mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(20, 20, 20, 20);
    mainLayout->setSpacing(12);

    // Title
    m_titleLabel = new QLabel(tr("加入会议"), this);
    QFont titleFont = m_titleLabel->font();
    titleFont.setPointSize(titleFont.pointSize() + 2);
    titleFont.setBold(true);
    m_titleLabel->setFont(titleFont);
    mainLayout->addWidget(m_titleLabel);

    // Meeting ID row
    m_meetingIdLabel = new QLabel(tr("会议号"), this);
    m_meetingIdCombo = new QComboBox(this);
    m_meetingIdCombo->setEditable(true);
    m_meetingIdCombo->setInsertPolicy(QComboBox::NoInsert);
    m_meetingIdCombo->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    if (auto *edit = m_meetingIdCombo->lineEdit()) {
        edit->setInputMask("000 000 000;_");
        edit->setPlaceholderText(tr("请输入会议号"));
    }

    // Load history from settings
    {
        QSettings settings;
        const auto history = settings.value("meetingIdHistory").toStringList();
        for (const auto &id : history) {
            m_meetingIdCombo->addItem(id);
        }
    }

    // Clear button for meeting ID
    m_clearIdBtn = new QPushButton(this);
    m_clearIdBtn->setToolTip(tr("清除会议号"));
    m_clearIdBtn->setText("✖");
    m_clearIdBtn->setFixedSize(24, 24);
    connect(m_clearIdBtn, &QPushButton::clicked, this, &JoinMeetingDialog::onClearMeetingId);

    auto *idRow = new QHBoxLayout();
    idRow->addWidget(m_meetingIdLabel);
    idRow->addSpacing(10);
    idRow->addWidget(m_meetingIdCombo);
    idRow->addWidget(m_clearIdBtn);
    mainLayout->addLayout(idRow);

    // User name
    m_userNameLabel = new QLabel(tr("您的名称"), this);
    m_userNameEdit = new QLineEdit(this);
    {
        QSettings settings;
        m_userNameEdit->setText(settings.value("userName", tr("会议小助手")).toString());
    }

    auto *nameLayout = new QVBoxLayout();
    nameLayout->setSpacing(6);
    nameLayout->addWidget(m_userNameLabel);
    nameLayout->addWidget(m_userNameEdit);
    mainLayout->addLayout(nameLayout);

    // Persist name
    m_persistNameCheck = new QCheckBox(tr("当前设备始终使用此名称入会"), this);
    mainLayout->addWidget(m_persistNameCheck);

    // Settings group
    m_settingsLabel = new QLabel(tr("会议设置"), this);
    QFont groupFont = m_settingsLabel->font();
    groupFont.setBold(true);
    m_settingsLabel->setFont(groupFont);
    mainLayout->addWidget(m_settingsLabel);

    m_autoConnectAudioCheck = new QCheckBox(tr("自动连接音频"), this);
    m_enableCameraCheck = new QCheckBox(tr("入会开启摄像头"), this);
    m_enableMicCheck = new QCheckBox(tr("入会开启麦克风"), this);
    m_enableBeautyCheck = new QCheckBox(tr("入会开启美颜"), this);

    // Load defaults from settings (fallback to Tencent Meeting style)
    {
        QSettings settings;
        m_autoConnectAudioCheck->setChecked(settings.value("join/autoConnectAudio", true).toBool());
        m_enableCameraCheck->setChecked(settings.value("join/enableCameraOnJoin", false).toBool());
        m_enableMicCheck->setChecked(settings.value("join/enableMicOnJoin", false).toBool());
        m_enableBeautyCheck->setChecked(settings.value("join/enableBeautyOnJoin", true).toBool());
    }

    mainLayout->addWidget(m_autoConnectAudioCheck);
    mainLayout->addWidget(m_enableCameraCheck);
    mainLayout->addWidget(m_enableMicCheck);
    mainLayout->addWidget(m_enableBeautyCheck);

    // Beauty hint with clickable text
    m_beautyHintLabel = new QLabel(this);
    m_beautyHintLabel->setText("<a href=\"beauty\">" + tr("点此查看和设置美颜效果") + "</a>");
    m_beautyHintLabel->setTextFormat(Qt::RichText);
    m_beautyHintLabel->setTextInteractionFlags(Qt::TextBrowserInteraction);
    m_beautyHintLabel->setOpenExternalLinks(false);
    connect(m_beautyHintLabel, &QLabel::linkActivated, this, [this](const QString &link){
        Q_UNUSED(link);
        onBeautyLinkClicked();
    });
    mainLayout->addWidget(m_beautyHintLabel);

    // Join button at bottom
    m_joinButton = new QPushButton(tr("加入会议"), this);
    m_joinButton->setMinimumHeight(40);
    m_joinButton->setStyleSheet("QPushButton { background:#1677FF; color:white; border-radius:6px; } QPushButton:hover { background:#3B8AFF; } QPushButton:pressed { background:#0F5ED7; }");
    connect(m_joinButton, &QPushButton::clicked, this, &JoinMeetingDialog::onJoinClicked);

    // Enable/disable join button based on validity
    auto updateJoinEnabled = [this]() {
        const bool idOk = meetingId().size() >= 6; // allow 6-9 digits
        const bool nameOk = !userName().isEmpty();
        m_joinButton->setEnabled(idOk && nameOk);
    };
    if (auto *edit = m_meetingIdCombo->lineEdit()) {
        connect(edit, &QLineEdit::textChanged, this, [updateJoinEnabled]() { updateJoinEnabled(); });
    }
    connect(m_userNameEdit, &QLineEdit::textChanged, this, [updateJoinEnabled]() { updateJoinEnabled(); });
    updateJoinEnabled();

    mainLayout->addSpacing(8);
    mainLayout->addWidget(m_joinButton);
}

QString JoinMeetingDialog::normalizedMeetingId(const QString &text) const
{
    QString t = text;
    t.remove(' ');
    t.remove('-');
    return t.trimmed();
}

QString JoinMeetingDialog::meetingId() const
{
    const QString raw = m_meetingIdCombo->currentText();
    return normalizedMeetingId(raw);
}

QString JoinMeetingDialog::userName() const
{
    return m_userNameEdit->text().trimmed();
}

bool JoinMeetingDialog::persistUserName() const
{
    return m_persistNameCheck->isChecked();
}

bool JoinMeetingDialog::autoConnectAudio() const
{
    return m_autoConnectAudioCheck->isChecked();
}

bool JoinMeetingDialog::enableCameraOnJoin() const
{
    return m_enableCameraCheck->isChecked();
}

bool JoinMeetingDialog::enableMicOnJoin() const
{
    return m_enableMicCheck->isChecked();
}

bool JoinMeetingDialog::enableBeautyOnJoin() const
{
    return m_enableBeautyCheck->isChecked();
}

void JoinMeetingDialog::onJoinClicked()
{
    // Basic validation: meeting id must not be empty
    const QString id = meetingId();
    if (id.isEmpty()) {
        m_meetingIdCombo->setFocus();
        return;
    }

    // Persist user name if requested
    if (persistUserName()) {
        QSettings settings;
        settings.setValue("userName", userName());
    }

    // Update history
    {
        QSettings settings;
        QStringList history = settings.value("meetingIdHistory").toStringList();
        if (!history.contains(id)) {
            history.prepend(id);
            while (history.size() > 10) history.removeLast();
            settings.setValue("meetingIdHistory", history);
        }
    }

    // Persist join preferences
    {
        QSettings settings;
        settings.setValue("join/autoConnectAudio", autoConnectAudio());
        settings.setValue("join/enableCameraOnJoin", enableCameraOnJoin());
        settings.setValue("join/enableMicOnJoin", enableMicOnJoin());
        settings.setValue("join/enableBeautyOnJoin", enableBeautyOnJoin());
    }

    emit joinRequested();
    accept();
}

void JoinMeetingDialog::onClearMeetingId()
{
    m_meetingIdCombo->setEditText("");
}

void JoinMeetingDialog::onBeautyLinkClicked()
{
    // Open settings dialog and jump to Audio/Video tab for beauty related options
    auto *parentWin = parentWidget();
    SettingsDialog *dialog = parentWin ? parentWin->findChild<SettingsDialog*>() : nullptr;
    if (!dialog && parentWin) {
        dialog = new SettingsDialog(parentWin);
    }
    if (dialog) {
        dialog->showAudioVideoTab();
    }
}