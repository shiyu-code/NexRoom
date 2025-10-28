#include "SettingsDialog.h"
#include "../utils/ThemeManager.h"

#include <QApplication>
#include <QSettings>
#include <QMessageBox>

SettingsDialog::SettingsDialog(QWidget *parent)
    : QDialog(parent)
    , m_mainLayout(nullptr)
    , m_tabWidget(nullptr)
    , m_generalTab(nullptr)
    , m_themeComboBox(nullptr)
    , m_languageComboBox(nullptr)
    , m_startupCheckBox(nullptr)
    , m_trayCheckBox(nullptr)
    , m_audioVideoTab(nullptr)
    , m_cameraComboBox(nullptr)
    , m_microphoneComboBox(nullptr)
    , m_speakerComboBox(nullptr)
    , m_micVolumeSlider(nullptr)
    , m_speakerVolumeSlider(nullptr)
    , m_networkTab(nullptr)
    , m_portSpinBox(nullptr)
    , m_autoConnectCheckBox(nullptr)
    , m_buttonLayout(nullptr)
    , m_okButton(nullptr)
    , m_cancelButton(nullptr)
    , m_applyButton(nullptr)
{
    setWindowTitle(tr("设置"));
    setModal(true);
    resize(500, 400);
    setupUI();
    applyTheme();
    loadSettings();
}

SettingsDialog::~SettingsDialog()
{
}

void SettingsDialog::setupUI()
{
    m_mainLayout = new QVBoxLayout(this);
    
    // Tab widget
    m_tabWidget = new QTabWidget();
    
    setupGeneralTab();
    setupAudioVideoTab();
    setupNetworkTab();
    
    m_mainLayout->addWidget(m_tabWidget);
    
    // Buttons
    m_buttonLayout = new QHBoxLayout();
    m_buttonLayout->addStretch();
    
    m_okButton = new QPushButton(tr("确定"));
    m_cancelButton = new QPushButton(tr("取消"));
    m_applyButton = new QPushButton(tr("应用"));
    
    m_buttonLayout->addWidget(m_okButton);
    m_buttonLayout->addWidget(m_cancelButton);
    m_buttonLayout->addWidget(m_applyButton);
    
    m_mainLayout->addLayout(m_buttonLayout);
    
    // Connect signals
    connect(m_okButton, &QPushButton::clicked, this, &SettingsDialog::onOkClicked);
    connect(m_cancelButton, &QPushButton::clicked, this, &SettingsDialog::onCancelClicked);
    connect(m_applyButton, &QPushButton::clicked, this, &SettingsDialog::onApplyClicked);
}

void SettingsDialog::setupGeneralTab()
{
    m_generalTab = new QWidget();
    QVBoxLayout *layout = new QVBoxLayout(m_generalTab);
    
    // Theme settings
    QGroupBox *themeGroup = new QGroupBox(tr("外观"));
    QVBoxLayout *themeLayout = new QVBoxLayout(themeGroup);
    
    QHBoxLayout *themeSelectLayout = new QHBoxLayout();
    themeSelectLayout->addWidget(new QLabel(tr("主题:")));
    m_themeComboBox = new QComboBox();
    m_themeComboBox->addItem(tr("浅色"), "light");
    m_themeComboBox->addItem(tr("深色"), "dark");
    m_themeComboBox->addItem(tr("跟随系统"), "system");
    themeSelectLayout->addWidget(m_themeComboBox);
    themeSelectLayout->addStretch();
    themeLayout->addLayout(themeSelectLayout);
    
    QHBoxLayout *languageLayout = new QHBoxLayout();
    languageLayout->addWidget(new QLabel(tr("语言:")));
    m_languageComboBox = new QComboBox();
    m_languageComboBox->addItem(tr("中文"), "zh_CN");
    m_languageComboBox->addItem(tr("English"), "en_US");
    languageLayout->addWidget(m_languageComboBox);
    languageLayout->addStretch();
    themeLayout->addLayout(languageLayout);
    
    layout->addWidget(themeGroup);
    
    // Startup settings
    QGroupBox *startupGroup = new QGroupBox(tr("启动"));
    QVBoxLayout *startupLayout = new QVBoxLayout(startupGroup);
    
    m_startupCheckBox = new QCheckBox(tr("开机自启动"));
    m_trayCheckBox = new QCheckBox(tr("最小化到系统托盘"));
    
    startupLayout->addWidget(m_startupCheckBox);
    startupLayout->addWidget(m_trayCheckBox);
    
    layout->addWidget(startupGroup);
    layout->addStretch();
    
    m_tabWidget->addTab(m_generalTab, tr("常规"));
}

void SettingsDialog::setupAudioVideoTab()
{
    m_audioVideoTab = new QWidget();
    QVBoxLayout *layout = new QVBoxLayout(m_audioVideoTab);
    
    // Camera settings
    QGroupBox *cameraGroup = new QGroupBox(tr("摄像头"));
    QVBoxLayout *cameraLayout = new QVBoxLayout(cameraGroup);
    
    QHBoxLayout *cameraSelectLayout = new QHBoxLayout();
    cameraSelectLayout->addWidget(new QLabel(tr("摄像头:")));
    m_cameraComboBox = new QComboBox();
    m_cameraComboBox->addItem(tr("默认摄像头"));
    cameraSelectLayout->addWidget(m_cameraComboBox);
    cameraLayout->addLayout(cameraSelectLayout);
    
    layout->addWidget(cameraGroup);
    
    // Audio settings
    QGroupBox *audioGroup = new QGroupBox(tr("音频"));
    QVBoxLayout *audioLayout = new QVBoxLayout(audioGroup);
    
    QHBoxLayout *micLayout = new QHBoxLayout();
    micLayout->addWidget(new QLabel(tr("麦克风:")));
    m_microphoneComboBox = new QComboBox();
    m_microphoneComboBox->addItem(tr("默认麦克风"));
    micLayout->addWidget(m_microphoneComboBox);
    audioLayout->addLayout(micLayout);
    
    QHBoxLayout *speakerLayout = new QHBoxLayout();
    speakerLayout->addWidget(new QLabel(tr("扬声器:")));
    m_speakerComboBox = new QComboBox();
    m_speakerComboBox->addItem(tr("默认扬声器"));
    speakerLayout->addWidget(m_speakerComboBox);
    audioLayout->addLayout(speakerLayout);
    
    QHBoxLayout *micVolumeLayout = new QHBoxLayout();
    micVolumeLayout->addWidget(new QLabel(tr("麦克风音量:")));
    m_micVolumeSlider = new QSlider(Qt::Horizontal);
    m_micVolumeSlider->setRange(0, 100);
    m_micVolumeSlider->setValue(80);
    micVolumeLayout->addWidget(m_micVolumeSlider);
    audioLayout->addLayout(micVolumeLayout);
    
    QHBoxLayout *speakerVolumeLayout = new QHBoxLayout();
    speakerVolumeLayout->addWidget(new QLabel(tr("扬声器音量:")));
    m_speakerVolumeSlider = new QSlider(Qt::Horizontal);
    m_speakerVolumeSlider->setRange(0, 100);
    m_speakerVolumeSlider->setValue(80);
    speakerVolumeLayout->addWidget(m_speakerVolumeSlider);
    audioLayout->addLayout(speakerVolumeLayout);
    
    layout->addWidget(audioGroup);
    layout->addStretch();
    
    m_tabWidget->addTab(m_audioVideoTab, tr("音视频"));
}

void SettingsDialog::setupNetworkTab()
{
    m_networkTab = new QWidget();
    QVBoxLayout *layout = new QVBoxLayout(m_networkTab);
    
    QGroupBox *networkGroup = new QGroupBox(tr("网络设置"));
    QVBoxLayout *networkLayout = new QVBoxLayout(networkGroup);
    
    QHBoxLayout *portLayout = new QHBoxLayout();
    portLayout->addWidget(new QLabel(tr("服务器端口:")));
    m_portSpinBox = new QSpinBox();
    m_portSpinBox->setRange(1024, 65535);
    m_portSpinBox->setValue(12345);
    portLayout->addWidget(m_portSpinBox);
    portLayout->addStretch();
    networkLayout->addLayout(portLayout);
    
    m_autoConnectCheckBox = new QCheckBox(tr("自动连接服务器"));
    m_autoConnectCheckBox->setChecked(true);
    networkLayout->addWidget(m_autoConnectCheckBox);
    
    layout->addWidget(networkGroup);
    layout->addStretch();
    
    m_tabWidget->addTab(m_networkTab, tr("网络"));
}

void SettingsDialog::applyTheme()
{
    // Apply current theme to dialog
    setStyleSheet(ThemeManager::instance().getMainWindowStyleSheet());
}

void SettingsDialog::loadSettings()
{
    QSettings settings;
    
    // Load theme setting
    QString theme = settings.value("theme", "system").toString();
    int themeIndex = m_themeComboBox->findData(theme);
    if (themeIndex >= 0) {
        m_themeComboBox->setCurrentIndex(themeIndex);
    }
    
    // Load other settings
    m_startupCheckBox->setChecked(settings.value("startup", false).toBool());
    m_trayCheckBox->setChecked(settings.value("minimizeToTray", true).toBool());
    m_micVolumeSlider->setValue(settings.value("micVolume", 80).toInt());
    m_speakerVolumeSlider->setValue(settings.value("speakerVolume", 80).toInt());
    m_portSpinBox->setValue(settings.value("serverPort", 12345).toInt());
    m_autoConnectCheckBox->setChecked(settings.value("autoConnect", true).toBool());
}

void SettingsDialog::saveSettings()
{
    QSettings settings;
    
    // Save theme setting
    QString theme = m_themeComboBox->currentData().toString();
    settings.setValue("theme", theme);
    
    // Save other settings
    settings.setValue("startup", m_startupCheckBox->isChecked());
    settings.setValue("minimizeToTray", m_trayCheckBox->isChecked());
    settings.setValue("micVolume", m_micVolumeSlider->value());
    settings.setValue("speakerVolume", m_speakerVolumeSlider->value());
    settings.setValue("serverPort", m_portSpinBox->value());
    settings.setValue("autoConnect", m_autoConnectCheckBox->isChecked());
    
    // Apply theme change
    ThemeManager::Theme selectedTheme = ThemeManager::LightTheme;
    if (theme == "dark") {
        selectedTheme = ThemeManager::DarkTheme;
    } else if (theme == "light") {
        selectedTheme = ThemeManager::LightTheme;
    } else {
        // Fallback for "system" or unknown values
        selectedTheme = ThemeManager::LightTheme;
    }
    ThemeManager::instance().setTheme(selectedTheme);
}

void SettingsDialog::onOkClicked()
{
    saveSettings();
    accept();
}

void SettingsDialog::onCancelClicked()
{
    reject();
}

void SettingsDialog::onApplyClicked()
{
    saveSettings();
}

void SettingsDialog::showAudioVideoTab()
{
    if (m_tabWidget && m_audioVideoTab) {
        m_tabWidget->setCurrentWidget(m_audioVideoTab);
        this->show();
        this->raise();
        this->activateWindow();
    }
}