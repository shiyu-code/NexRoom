#ifndef SETTINGSDIALOG_H
#define SETTINGSDIALOG_H

#include <QDialog>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QTabWidget>
#include <QLabel>
#include <QComboBox>
#include <QCheckBox>
#include <QSlider>
#include <QPushButton>
#include <QGroupBox>
#include <QSpinBox>

class SettingsDialog : public QDialog
{
    Q_OBJECT

public:
    explicit SettingsDialog(QWidget *parent = nullptr);
    ~SettingsDialog();

public:
    // Jump to Audio/Video tab for quick access from other dialogs
    void showAudioVideoTab();

private slots:
    void onOkClicked();
    void onCancelClicked();
    void onApplyClicked();

private:
    void setupUI();
    void setupGeneralTab();
    void setupAudioVideoTab();
    void setupNetworkTab();
    void applyTheme();
    void loadSettings();
    void saveSettings();

    // UI Components
    QVBoxLayout *m_mainLayout;
    QTabWidget *m_tabWidget;
    
    // General tab
    QWidget *m_generalTab;
    QComboBox *m_themeComboBox;
    QComboBox *m_languageComboBox;
    QCheckBox *m_startupCheckBox;
    QCheckBox *m_trayCheckBox;
    
    // Audio/Video tab
    QWidget *m_audioVideoTab;
    QComboBox *m_cameraComboBox;
    QComboBox *m_microphoneComboBox;
    QComboBox *m_speakerComboBox;
    QSlider *m_micVolumeSlider;
    QSlider *m_speakerVolumeSlider;
    
    // Network tab
    QWidget *m_networkTab;
    QSpinBox *m_portSpinBox;
    QCheckBox *m_autoConnectCheckBox;
    
    // Buttons
    QHBoxLayout *m_buttonLayout;
    QPushButton *m_okButton;
    QPushButton *m_cancelButton;
    QPushButton *m_applyButton;
};

#endif // SETTINGSDIALOG_H