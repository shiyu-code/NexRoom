#include "JoinMeetingDialog.h"
#include "SettingsDialog.h"
#include "BeautyPreviewDialog.h"

#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGridLayout>
#include <QFormLayout>
#include <QGroupBox>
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
#include <QCloseEvent>

#include "../core/MeetingManager.h"
#include "../media/AudioVideoEngine.h"
#include <QProgressBar>

JoinMeetingDialog::JoinMeetingDialog(QWidget *parent, MeetingManager *manager)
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
    , m_meetingManager(manager)
    , m_cameraDeviceCombo(nullptr)
    , m_microphoneDeviceCombo(nullptr)
    , m_previewWidget(nullptr)
    , m_micLevelBar(nullptr)
    , m_previewCameraCheck(nullptr)
    , m_speakerTestButton(nullptr)
    , m_previewContainer(nullptr)
    , m_previewLayout(nullptr)
    , m_speakerTesting(false)
{
    setAttribute(Qt::WA_DeleteOnClose, true);
    setWindowTitle(tr("加入会议"));
    // 使用非模态，避免阻塞主窗口交互
    setModal(false);
    setWindowModality(Qt::NonModal);
    setMinimumWidth(380);
    setupUI();
}

JoinMeetingDialog::~JoinMeetingDialog()
{
    // 兜底释放预览相关资源，避免异常销毁路径泄漏
    cleanupPreview();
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

    // Info group: Meeting ID + User name
    auto *infoGroup = new QGroupBox(tr("入会信息"), this);
    auto *infoForm = new QFormLayout(infoGroup);
    infoForm->setLabelAlignment(Qt::AlignRight);

    // Meeting ID field with clear button
    m_meetingIdLabel = new QLabel(tr("会议号"), this);
    m_meetingIdCombo = new QComboBox(this);
    m_meetingIdCombo->setEditable(true);
    m_meetingIdCombo->setInsertPolicy(QComboBox::NoInsert);
    m_meetingIdCombo->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    if (auto *edit = m_meetingIdCombo->lineEdit()) {
        edit->setInputMask("000 000 000;_");
        edit->setPlaceholderText(tr("请输入会议号"));
    }
    {
        QSettings settings;
        const auto history = settings.value("meetingIdHistory").toStringList();
        for (const auto &id : history) m_meetingIdCombo->addItem(id);
    }
    m_clearIdBtn = new QPushButton(this);
    m_clearIdBtn->setToolTip(tr("清除会议号"));
    m_clearIdBtn->setText("✖");
    m_clearIdBtn->setFixedSize(24, 24);
    connect(m_clearIdBtn, &QPushButton::clicked, this, &JoinMeetingDialog::onClearMeetingId);
    auto *idFieldContainer = new QWidget(this);
    auto *idFieldLayout = new QHBoxLayout(idFieldContainer);
    idFieldLayout->setContentsMargins(0,0,0,0);
    idFieldLayout->setSpacing(6);
    idFieldLayout->addWidget(m_meetingIdCombo);
    idFieldLayout->addWidget(m_clearIdBtn);
    infoForm->addRow(m_meetingIdLabel, idFieldContainer);

    // User name field
    m_userNameLabel = new QLabel(tr("您的名称"), this);
    m_userNameEdit = new QLineEdit(this);
    {
        QSettings settings;
        m_userNameEdit->setText(settings.value("userName", tr("会议小助手")).toString());
    }
    infoForm->addRow(m_userNameLabel, m_userNameEdit);

    // Persist user name
    m_persistNameCheck = new QCheckBox(tr("当前设备始终使用此名称入会"), this);
    infoForm->addRow(QString(), m_persistNameCheck);
    mainLayout->addWidget(infoGroup);

    // Settings group
    // Settings group
    auto *settingsGroup = new QGroupBox(tr("会议设置"), this);
    auto *settingsGrid = new QGridLayout(settingsGroup);
    settingsGrid->setHorizontalSpacing(12);
    settingsGrid->setVerticalSpacing(8);
    settingsGrid->setContentsMargins(12, 12, 12, 12);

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

    settingsGrid->addWidget(m_autoConnectAudioCheck, 0, 0);
    settingsGrid->addWidget(m_enableCameraCheck,    0, 1);
    settingsGrid->addWidget(m_enableMicCheck,       1, 0);
    settingsGrid->addWidget(m_enableBeautyCheck,    1, 1);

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
    settingsGrid->addWidget(m_beautyHintLabel, 2, 0, 1, 2);
    mainLayout->addWidget(settingsGroup);

    // Device preview group
    auto *previewGroup = new QGroupBox(tr("设备预览"), this);
    auto *previewGroupLayout = new QVBoxLayout(previewGroup);
    previewGroupLayout->setContentsMargins(12, 12, 12, 12);
    previewGroupLayout->setSpacing(10);

    // Header: preview toggle on the right
    m_previewCameraCheck = new QCheckBox(tr("预览摄像头画面"), this);
    m_previewCameraCheck->setChecked(true);
    auto *previewHeader = new QHBoxLayout();
    previewHeader->addStretch();
    previewHeader->addWidget(m_previewCameraCheck);
    previewGroupLayout->addLayout(previewHeader);

    // Device row: camera + microphone + speaker test
    auto *deviceRow = new QHBoxLayout();
    m_cameraDeviceCombo = new QComboBox(this);
    m_cameraDeviceCombo->setPlaceholderText(tr("选择摄像头"));
    m_cameraDeviceCombo->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    m_microphoneDeviceCombo = new QComboBox(this);
    m_microphoneDeviceCombo->setPlaceholderText(tr("选择麦克风"));
    m_microphoneDeviceCombo->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    deviceRow->addWidget(new QLabel(tr("摄像头"), this));
    deviceRow->addWidget(m_cameraDeviceCombo, 1);
    deviceRow->addSpacing(8);
    deviceRow->addWidget(new QLabel(tr("麦克风"), this));
    deviceRow->addWidget(m_microphoneDeviceCombo, 1);
    m_speakerTestButton = new QPushButton(tr("扬声器测试"), this);
    deviceRow->addSpacing(8);
    deviceRow->addWidget(m_speakerTestButton);
    previewGroupLayout->addLayout(deviceRow);

    // Preview video widget + mic level column
    auto *previewRow = new QHBoxLayout();
    m_previewWidget = nullptr;
    m_micLevelBar = new QProgressBar(this);
    m_micLevelBar->setRange(0, 50);
    m_micLevelBar->setTextVisible(false);
    m_micLevelBar->setFixedHeight(10);
    m_micLevelBar->setStyleSheet("QProgressBar { background:#2b2b2b; border-radius:5px; } QProgressBar::chunk { background:#27AE60; border-radius:5px; }");

    m_previewContainer = new QWidget(this);
    m_previewContainer->setObjectName("previewContainer");
    m_previewLayout = new QVBoxLayout(m_previewContainer);
    m_previewLayout->setContentsMargins(0,0,0,0);
    m_previewLayout->setSpacing(6);
    previewRow->addWidget(m_previewContainer, 3);
    previewRow->addSpacing(8);
    auto *micCol = new QVBoxLayout();
    micCol->addWidget(new QLabel(tr("麦克风电平"), this));
    micCol->addWidget(m_micLevelBar);
    micCol->addStretch();
    previewRow->addLayout(micCol, 1);
    previewGroupLayout->addLayout(previewRow);

    // Initialize preview devices and widgets
    initPreviewIfAvailable();

    // Insert preview widget if available
    if (m_previewWidget) {
        m_previewWidget->setMinimumSize(320, 180);
        m_previewWidget->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
        m_previewLayout->addWidget(m_previewWidget);
    } else {
        auto *noDevice = new QLabel(tr("未检测到摄像头设备"), this);
        noDevice->setAlignment(Qt::AlignCenter);
        noDevice->setStyleSheet("color:#999;");
        m_previewLayout->addWidget(noDevice);
    }

    // Preview checkbox toggles camera preview
    connect(m_previewCameraCheck, &QCheckBox::toggled, this, [this](bool checked){
        if (!m_meetingManager) return;
        auto *engine = m_meetingManager->getAudioVideoEngine();
        if (!engine) return;
        engine->setLocalVideoEnabled(checked);
        if (m_previewWidget) m_previewWidget->setVisible(checked);
        if (!m_previewWidget && checked) {
            m_previewWidget = engine->getLocalVideoWidget();
            if (m_previewWidget) {
                m_previewWidget->setMinimumSize(320, 180);
                m_previewWidget->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
                m_previewLayout->addWidget(m_previewWidget);
            }
        }
    });

    // Speaker test button
    connect(m_speakerTestButton, &QPushButton::clicked, this, [this](){
        if (!m_meetingManager) return;
        auto *engine = m_meetingManager->getAudioVideoEngine();
        if (!engine) return;
        if (!m_speakerTesting) {
            if (engine->startSpeakerTest()) {
                m_speakerTesting = true;
                m_speakerTestButton->setText(tr("停止测试"));
            }
        } else {
            engine->stopSpeakerTest();
            m_speakerTesting = false;
            m_speakerTestButton->setText(tr("扬声器测试"));
        }
    });

    mainLayout->addWidget(previewGroup);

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
    // 打开仅限美颜相关的专用面板，避免与主设置页混淆
    auto *parentWin = parentWidget();
    BeautyPreviewDialog *beautyDlg = new BeautyPreviewDialog(parentWin ? parentWin : this);
    beautyDlg->show();
    beautyDlg->raise();
    beautyDlg->activateWindow();
}

void JoinMeetingDialog::initPreviewIfAvailable()
{
    if (!m_meetingManager) return;
    auto *engine = m_meetingManager->getAudioVideoEngine();
    if (!engine) return;

    // Ensure engine is initialized to populate devices and widgets
    engine->initialize();

    // Populate device combos
    const QStringList cams = engine->getVideoDevices();
    m_cameraDeviceCombo->clear();
    m_cameraDeviceCombo->addItems(cams);
    const QStringList mics = engine->getAudioInputDevices();
    m_microphoneDeviceCombo->clear();
    m_microphoneDeviceCombo->addItems(mics);

    // Connect device selection changes
    connect(m_cameraDeviceCombo, &QComboBox::currentTextChanged, this, [engine](const QString &dev){
        engine->setVideoDevice(dev);
        // Restart local video if already running
        engine->startLocalVideo();
    });
    connect(m_microphoneDeviceCombo, &QComboBox::currentTextChanged, this, [engine](const QString &dev){
        engine->setAudioInputDevice(dev);
        engine->startLocalAudio();
    });

    // Prepare preview widget and start local media for preview
    m_previewWidget = engine->getLocalVideoWidget();
    engine->startLocalVideo();

    // Start audio level monitoring for mic bar
    connect(engine, &AudioVideoEngine::localAudioLevelChanged, this, [this](int level){
        if (m_micLevelBar) m_micLevelBar->setValue(level);
    });
    engine->startLocalAudio();
}

void JoinMeetingDialog::cleanupPreview()
{
    if (!m_meetingManager) return;
    auto *engine = m_meetingManager->getAudioVideoEngine();
    if (!engine) return;

    engine->stopLocalVideo();
    engine->stopLocalAudio();
    engine->stopSpeakerTest();

    // Avoid holding stale pointer to a UI-owned video widget
    m_previewWidget = nullptr;
}

void JoinMeetingDialog::closeEvent(QCloseEvent *event)
{
    cleanupPreview();
    QDialog::closeEvent(event);
}