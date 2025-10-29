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
    , m_audioVideoTab(nullptr)
    , m_cameraComboBox(nullptr)
    , m_microphoneComboBox(nullptr)
    , m_speakerComboBox(nullptr)
    , m_micVolumeSlider(nullptr)
    , m_speakerVolumeSlider(nullptr)
    , m_networkTab(nullptr)
    , m_serverUrlEdit(nullptr)
    , m_portSpinBox(nullptr)
    , m_autoConnectCheckBox(nullptr)
    , m_buttonLayout(nullptr)
    , m_okButton(nullptr)
    , m_cancelButton(nullptr)
    , m_applyButton(nullptr)
{
    setAttribute(Qt::WA_DeleteOnClose, true);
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
    themeGroup->setObjectName("themeGroup");
    QVBoxLayout *themeLayout = new QVBoxLayout(themeGroup);
    
    QHBoxLayout *themeSelectLayout = new QHBoxLayout();
    {
        QLabel *themeLabel = new QLabel(tr("主题:"));
        themeLabel->setObjectName("themeLabel");
        themeSelectLayout->addWidget(themeLabel);
    }
    m_themeComboBox = new QComboBox();
    m_themeComboBox->addItem(tr("浅色"), "light");
    m_themeComboBox->addItem(tr("深色"), "dark");
    m_themeComboBox->addItem(tr("跟随系统"), "system");
    themeSelectLayout->addWidget(m_themeComboBox);
    themeSelectLayout->addStretch();
    themeLayout->addLayout(themeSelectLayout);
    
    QHBoxLayout *languageLayout = new QHBoxLayout();
    {
        QLabel *languageLabel = new QLabel(tr("语言:"));
        languageLabel->setObjectName("languageLabel");
        languageLayout->addWidget(languageLabel);
    }
    m_languageComboBox = new QComboBox();
    m_languageComboBox->addItem(tr("中文"), "zh_CN");
    m_languageComboBox->addItem(tr("English"), "en_US");
    languageLayout->addWidget(m_languageComboBox);
    languageLayout->addStretch();
    themeLayout->addLayout(languageLayout);
    
    layout->addWidget(themeGroup);
    
    // Startup settings
    QGroupBox *startupGroup = new QGroupBox(tr("启动"));
    startupGroup->setObjectName("startupGroup");
    QVBoxLayout *startupLayout = new QVBoxLayout(startupGroup);
    
    m_startupCheckBox = new QCheckBox(tr("开机自启动"));
    m_startupCheckBox->setObjectName("startupCheckbox");
    
    startupLayout->addWidget(m_startupCheckBox);
    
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
    cameraGroup->setObjectName("cameraGroup");
    QVBoxLayout *cameraLayout = new QVBoxLayout(cameraGroup);
    
    QHBoxLayout *cameraSelectLayout = new QHBoxLayout();
    {
        QLabel *cameraLabel = new QLabel(tr("摄像头:"));
        cameraLabel->setObjectName("cameraLabel");
        cameraSelectLayout->addWidget(cameraLabel);
    }
    m_cameraComboBox = new QComboBox();
    m_cameraComboBox->addItem(tr("默认摄像头"));
    cameraSelectLayout->addWidget(m_cameraComboBox);
    cameraLayout->addLayout(cameraSelectLayout);
    
    layout->addWidget(cameraGroup);
    
    // Audio settings
    QGroupBox *audioGroup = new QGroupBox(tr("音频"));
    audioGroup->setObjectName("audioGroup");
    QVBoxLayout *audioLayout = new QVBoxLayout(audioGroup);
    
    QHBoxLayout *micLayout = new QHBoxLayout();
    {
        QLabel *micLabel = new QLabel(tr("麦克风:"));
        micLabel->setObjectName("micLabel");
        micLayout->addWidget(micLabel);
    }
    m_microphoneComboBox = new QComboBox();
    m_microphoneComboBox->addItem(tr("默认麦克风"));
    micLayout->addWidget(m_microphoneComboBox);
    audioLayout->addLayout(micLayout);
    
    QHBoxLayout *speakerLayout = new QHBoxLayout();
    {
        QLabel *speakerLabel = new QLabel(tr("扬声器:"));
        speakerLabel->setObjectName("speakerLabel");
        speakerLayout->addWidget(speakerLabel);
    }
    m_speakerComboBox = new QComboBox();
    m_speakerComboBox->addItem(tr("默认扬声器"));
    speakerLayout->addWidget(m_speakerComboBox);
    audioLayout->addLayout(speakerLayout);
    
    QHBoxLayout *micVolumeLayout = new QHBoxLayout();
    {
        QLabel *micVolLabel = new QLabel(tr("麦克风音量:"));
        micVolLabel->setObjectName("micVolumeLabel");
        micVolumeLayout->addWidget(micVolLabel);
    }
    m_micVolumeSlider = new QSlider(Qt::Horizontal);
    m_micVolumeSlider->setRange(0, 100);
    m_micVolumeSlider->setValue(80);
    micVolumeLayout->addWidget(m_micVolumeSlider);
    audioLayout->addLayout(micVolumeLayout);
    
    QHBoxLayout *speakerVolumeLayout = new QHBoxLayout();
    {
        QLabel *spkVolLabel = new QLabel(tr("扬声器音量:"));
        spkVolLabel->setObjectName("speakerVolumeLabel");
        speakerVolumeLayout->addWidget(spkVolLabel);
    }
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
    networkGroup->setObjectName("networkGroup");
    QVBoxLayout *networkLayout = new QVBoxLayout(networkGroup);
    
    // Server URL
    QHBoxLayout *serverUrlLayout = new QHBoxLayout();
    {
        QLabel *serverUrlLabel = new QLabel(tr("服务器地址:"));
        serverUrlLabel->setObjectName("serverUrlLabel");
        serverUrlLayout->addWidget(serverUrlLabel);
    }
    m_serverUrlEdit = new QLineEdit();
    m_serverUrlEdit->setPlaceholderText("ws://localhost:12345");
    m_serverUrlEdit->setText("ws://localhost:12345");
    serverUrlLayout->addWidget(m_serverUrlEdit);
    serverUrlLayout->addStretch();
    networkLayout->addLayout(serverUrlLayout);
    
    QHBoxLayout *portLayout = new QHBoxLayout();
    {
        QLabel *portLabel = new QLabel(tr("服务器端口:"));
        portLabel->setObjectName("portLabel");
        portLayout->addWidget(portLabel);
    }
    m_portSpinBox = new QSpinBox();
    m_portSpinBox->setRange(1024, 65535);
    m_portSpinBox->setValue(12345);
    portLayout->addWidget(m_portSpinBox);
    portLayout->addStretch();
    networkLayout->addLayout(portLayout);
    
    m_autoConnectCheckBox = new QCheckBox(tr("自动连接服务器"));
    m_autoConnectCheckBox->setObjectName("autoConnectCheckbox");
    m_autoConnectCheckBox->setChecked(true);
    networkLayout->addWidget(m_autoConnectCheckBox);
    
    layout->addWidget(networkGroup);
    layout->addStretch();
    
    m_tabWidget->addTab(m_networkTab, tr("网络"));
}

void SettingsDialog::applyTheme()
{
    // Apply current theme to settings content (embedded mode aware)
    const auto &tm = ThemeManager::instance();
    const QString baseWidgetStyle = QString(
        "QWidget { background-color: %1; color: %2; }"
    ).arg(tm.backgroundColor().name())
     .arg(tm.textColor().name());

    const QString tabStyle = QString(
        "QTabWidget::pane { background-color: %1; }\n"
        "QTabBar { background-color: %1; }\n"
        "QTabBar::tab { background-color: %1; color: %2; padding: 6px 12px; }\n"
        "QTabBar::tab:selected { border-bottom: 2px solid %3; }\n"
        "QTabBar::tab:!selected { border-bottom: 2px solid transparent; }\n"
        "QGroupBox { color: %2; }\n"
        "QLabel { color: %2; }\n"
        "QCheckBox { color: %2; }\n"
        "QComboBox { color: %2; }\n"
        "QSpinBox { color: %2; }\n"
        "QSlider { color: %2; }"
    ).arg(tm.backgroundColor().name())
     .arg(tm.textColor().name())
     .arg(tm.foregroundColor().name());

    if (m_tabWidget) m_tabWidget->setStyleSheet(tabStyle);
    if (m_generalTab) m_generalTab->setStyleSheet(baseWidgetStyle);
    if (m_audioVideoTab) m_audioVideoTab->setStyleSheet(baseWidgetStyle);
    if (m_networkTab) m_networkTab->setStyleSheet(baseWidgetStyle);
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
    
    // Load language setting and apply to dialog texts
    QString locale = settings.value("language", "zh_CN").toString();
    if (m_languageComboBox) {
        int langIndex = m_languageComboBox->findData(locale);
        if (langIndex >= 0) m_languageComboBox->setCurrentIndex(langIndex);
    }
    applyLanguage(locale);
    
    // Load other settings
    m_startupCheckBox->setChecked(settings.value("startup", false).toBool());
    m_micVolumeSlider->setValue(settings.value("micVolume", 80).toInt());
    m_speakerVolumeSlider->setValue(settings.value("speakerVolume", 80).toInt());
    // Load server URL and port (port derived from URL if available)
    const QString serverUrl = settings.value("network/serverUrl", "ws://localhost:12345").toString();
    if (m_serverUrlEdit) m_serverUrlEdit->setText(serverUrl);
    int port = 12345;
    const int idx = serverUrl.lastIndexOf(':');
    if (idx != -1) {
        bool ok = false;
        const int p = serverUrl.mid(idx + 1).toInt(&ok);
        if (ok) port = p;
    } else {
        port = settings.value("serverPort", 12345).toInt();
    }
    m_portSpinBox->setValue(port);
    m_autoConnectCheckBox->setChecked(settings.value("autoConnect", true).toBool());
}

void SettingsDialog::saveSettings()
{
    QSettings settings;
    
    // Save theme setting
    QString theme = m_themeComboBox->currentData().toString();
    settings.setValue("theme", theme);
    
    // Save language setting
    QString locale = m_languageComboBox ? m_languageComboBox->currentData().toString() : QString("zh_CN");
    QString prevLocale = settings.value("language", "zh_CN").toString();
    settings.setValue("language", locale);
    
    // Save other settings
    settings.setValue("startup", m_startupCheckBox->isChecked());
    settings.setValue("micVolume", m_micVolumeSlider->value());
    settings.setValue("speakerVolume", m_speakerVolumeSlider->value());
    // Persist network settings
    const QString prevUrl = settings.value("network/serverUrl", "ws://localhost:12345").toString();
    const QString url = m_serverUrlEdit ? m_serverUrlEdit->text().trimmed() : prevUrl;
    settings.setValue("network/serverUrl", url);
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

    // Apply language change and notify listeners
    if (locale != prevLocale) {
        applyLanguage(locale);
        emit languageChanged(locale);
    }

    // Notify network settings applied when server URL changed
    if (url != prevUrl) {
        emit networkSettingsApplied(url);
    }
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

QWidget* SettingsDialog::detachContentForEmbed(QWidget* parent)
{
    // Ensure UI is built
    if (!m_tabWidget) {
        setupUI();
        applyTheme();
        loadSettings();
    }

    // Hide and detach dialog buttons from layout to avoid showing them in embedded view
    if (m_buttonLayout) {
        if (m_okButton) m_okButton->hide();
        if (m_cancelButton) m_cancelButton->hide();
        if (m_applyButton) m_applyButton->hide();
        m_mainLayout->removeItem(m_buttonLayout);
    }

    // Reparent the tab widget to target parent for embedding
    if (m_tabWidget) {
        m_tabWidget->setParent(parent);
        m_tabWidget->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    }

    // Wire auto-save on control changes to persist preferences seamlessly in embedded mode
    // Theme change
    if (m_themeComboBox) {
        QObject::connect(m_themeComboBox, QOverload<int>::of(&QComboBox::currentIndexChanged), this, [this](int){ this->saveSettings(); });
    }
    // Language change (immediate save + apply)
    if (m_languageComboBox) {
        QObject::connect(m_languageComboBox, QOverload<int>::of(&QComboBox::currentIndexChanged), this, [this](int){ this->saveSettings(); });
    }
    // Startup/tray options
    if (m_startupCheckBox) {
        QObject::connect(m_startupCheckBox, &QCheckBox::toggled, this, [this](bool){ this->saveSettings(); });
    }
    // 托盘选项已移除
    // Audio sliders
    if (m_micVolumeSlider) {
        QObject::connect(m_micVolumeSlider, &QSlider::valueChanged, this, [this](int){ this->saveSettings(); });
    }
    if (m_speakerVolumeSlider) {
        QObject::connect(m_speakerVolumeSlider, &QSlider::valueChanged, this, [this](int){ this->saveSettings(); });
    }
    // Network settings
    if (m_portSpinBox) {
        QObject::connect(m_portSpinBox, QOverload<int>::of(&QSpinBox::valueChanged), this, [this](int){ this->saveSettings(); });
    }
    if (m_autoConnectCheckBox) {
        QObject::connect(m_autoConnectCheckBox, &QCheckBox::toggled, this, [this](bool){ this->saveSettings(); });
    }
    if (m_serverUrlEdit) {
        QObject::connect(m_serverUrlEdit, &QLineEdit::textEdited, this, [this](const QString &){ this->saveSettings(); });
    }

    return m_tabWidget;
}

void SettingsDialog::applyLanguage(const QString &locale)
{
    const bool zh = locale.startsWith("zh");
    if (m_tabWidget) {
        m_tabWidget->setTabText(0, zh ? tr("常规") : tr("General"));
        m_tabWidget->setTabText(1, zh ? tr("音视频") : tr("Audio & Video"));
        m_tabWidget->setTabText(2, zh ? tr("网络") : tr("Network"));
    }
    // Update theme option texts
    if (m_themeComboBox) {
        int lightIdx = m_themeComboBox->findData("light");
        int darkIdx = m_themeComboBox->findData("dark");
        int sysIdx = m_themeComboBox->findData("system");
        if (lightIdx >= 0) m_themeComboBox->setItemText(lightIdx, zh ? tr("浅色") : tr("Light"));
        if (darkIdx >= 0) m_themeComboBox->setItemText(darkIdx, zh ? tr("深色") : tr("Dark"));
        if (sysIdx >= 0) m_themeComboBox->setItemText(sysIdx, zh ? tr("跟随系统") : tr("System"));
    }
    if (auto themeGroup = this->findChild<QGroupBox*>("themeGroup")) {
        themeGroup->setTitle(zh ? tr("外观") : tr("Appearance"));
    }
    if (auto themeLabel = this->findChild<QLabel*>("themeLabel")) {
        themeLabel->setText(zh ? tr("主题:") : tr("Theme:"));
    }
    if (auto languageLabel = this->findChild<QLabel*>("languageLabel")) {
        languageLabel->setText(zh ? tr("语言:") : tr("Language:"));
    }
    if (auto startupGroup = this->findChild<QGroupBox*>("startupGroup")) {
        startupGroup->setTitle(zh ? tr("启动") : tr("Startup"));
    }
    if (auto cb = this->findChild<QCheckBox*>("startupCheckbox")) {
        cb->setText(zh ? tr("开机自启动") : tr("Launch at startup"));
    }
    // 托盘选项已移除
    if (auto cameraGroup = this->findChild<QGroupBox*>("cameraGroup")) {
        cameraGroup->setTitle(zh ? tr("摄像头") : tr("Camera"));
    }
    if (auto cameraLabel = this->findChild<QLabel*>("cameraLabel")) {
        cameraLabel->setText(zh ? tr("摄像头:") : tr("Camera:"));
    }
    if (auto audioGroup = this->findChild<QGroupBox*>("audioGroup")) {
        audioGroup->setTitle(zh ? tr("音频") : tr("Audio"));
    }
    if (auto micLabel = this->findChild<QLabel*>("micLabel")) {
        micLabel->setText(zh ? tr("麦克风:") : tr("Microphone:"));
    }
    if (auto speakerLabel = this->findChild<QLabel*>("speakerLabel")) {
        speakerLabel->setText(zh ? tr("扬声器:") : tr("Speaker:"));
    }
    if (auto micVolLabel = this->findChild<QLabel*>("micVolumeLabel")) {
        micVolLabel->setText(zh ? tr("麦克风音量:") : tr("Mic Volume:"));
    }
    if (auto spkVolLabel = this->findChild<QLabel*>("speakerVolumeLabel")) {
        spkVolLabel->setText(zh ? tr("扬声器音量:") : tr("Speaker Volume:"));
    }
    if (auto networkGroup = this->findChild<QGroupBox*>("networkGroup")) {
        networkGroup->setTitle(zh ? tr("网络设置") : tr("Network Settings"));
    }
    if (auto serverUrlLabel = this->findChild<QLabel*>("serverUrlLabel")) {
        serverUrlLabel->setText(zh ? tr("服务器地址:") : tr("Server URL:"));
    }
    if (auto portLabel = this->findChild<QLabel*>("portLabel")) {
        portLabel->setText(zh ? tr("服务器端口:") : tr("Server Port:"));
    }
    if (auto autoConnect = this->findChild<QCheckBox*>("autoConnectCheckbox")) {
        autoConnect->setText(zh ? tr("自动连接服务器") : tr("Auto connect to server"));
    }
}