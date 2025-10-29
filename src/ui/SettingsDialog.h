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
#include <QLineEdit>

class SettingsDialog : public QDialog
{
    Q_OBJECT

public:
    explicit SettingsDialog(QWidget *parent = nullptr);
    ~SettingsDialog();

public:
    // Jump to Audio/Video tab for quick access from other dialogs
    void showAudioVideoTab();

    // Detach the tab content for embedding into another widget (no dialog buttons)
    // Returns the tab widget reparented to the provided parent and wires auto-save
    QWidget* detachContentForEmbed(QWidget* parent);

    // Apply language to all settings tabs and visible texts
    void applyLanguage(const QString &locale);

    // Apply current theme to settings UI (used when embedded in MainWindow)
    void applyTheme();

signals:
    void languageChanged(const QString &locale);
    void networkSettingsApplied(const QString &serverUrl);

private slots:
    void onOkClicked();
    void onCancelClicked();
    void onApplyClicked();

private:
    void setupUI();
    void setupGeneralTab();
    void setupAudioVideoTab();
    void setupNetworkTab();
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
    
    
    // Audio/Video tab
    QWidget *m_audioVideoTab;
    QComboBox *m_cameraComboBox;
    QComboBox *m_microphoneComboBox;
    QComboBox *m_speakerComboBox;
    QSlider *m_micVolumeSlider;
    QSlider *m_speakerVolumeSlider;
    
    // Network tab
    QWidget *m_networkTab;
    QLineEdit *m_serverUrlEdit;
    QSpinBox *m_portSpinBox;
    QCheckBox *m_autoConnectCheckBox;
    
    // Buttons
    QHBoxLayout *m_buttonLayout;
    QPushButton *m_okButton;
    QPushButton *m_cancelButton;
    QPushButton *m_applyButton;
};

#endif // SETTINGSDIALOG_H