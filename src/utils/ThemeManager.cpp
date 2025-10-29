#include "ThemeManager.h"
#include <QApplication>
#include <QSettings>
#include <QPalette>
#include <QStyleFactory>

ThemeManager& ThemeManager::instance()
{
    static ThemeManager instance;
    return instance;
}

ThemeManager::ThemeManager(QObject *parent)
    : QObject(parent)
    , m_currentTheme(LightTheme)
{
}

void ThemeManager::initialize()
{
    // Load theme preference from settings
    QSettings settings;
    int themeValue = settings.value("appearance/theme", static_cast<int>(LightTheme)).toInt();
    m_currentTheme = static_cast<Theme>(themeValue);
    
    loadThemeColors();
    applyThemeToApplication();
}

void ThemeManager::setTheme(Theme theme)
{
    if (m_currentTheme == theme) {
        return;
    }
    
    m_currentTheme = theme;
    
    // Save theme preference
    QSettings settings;
    settings.setValue("appearance/theme", static_cast<int>(theme));
    
    loadThemeColors();
    applyThemeToApplication();
    
    emit themeChanged(theme);
}

QColor ThemeManager::backgroundColor() const
{
    return (m_currentTheme == LightTheme) ? m_lightColors.background : m_darkColors.background;
}

QColor ThemeManager::foregroundColor() const
{
    return (m_currentTheme == LightTheme) ? m_lightColors.foreground : m_darkColors.foreground;
}

QColor ThemeManager::primaryColor() const
{
    return (m_currentTheme == LightTheme) ? m_lightColors.primary : m_darkColors.primary;
}

QColor ThemeManager::secondaryColor() const
{
    return (m_currentTheme == LightTheme) ? m_lightColors.secondary : m_darkColors.secondary;
}

QColor ThemeManager::accentColor() const
{
    return (m_currentTheme == LightTheme) ? m_lightColors.accent : m_darkColors.accent;
}

QColor ThemeManager::borderColor() const
{
    return (m_currentTheme == LightTheme) ? m_lightColors.border : m_darkColors.border;
}

QColor ThemeManager::hoverColor() const
{
    return (m_currentTheme == LightTheme) ? m_lightColors.hover : m_darkColors.hover;
}

QColor ThemeManager::pressedColor() const
{
    return (m_currentTheme == LightTheme) ? m_lightColors.pressed : m_darkColors.pressed;
}

QColor ThemeManager::textColor() const
{
    return (m_currentTheme == LightTheme) ? m_lightColors.text : m_darkColors.text;
}

QColor ThemeManager::mutedTextColor() const
{
    return (m_currentTheme == LightTheme) ? m_lightColors.mutedText : m_darkColors.mutedText;
}

QString ThemeManager::getMainWindowStyleSheet() const
{
    return QString(R"(
        QMainWindow {
            background-color: %1;
            color: %2;
        }
        
        QWidget#homePage {
            background-color: %1;
        }
        
        QLabel#logoLabel {
            color: %3;
            font-weight: bold;
        }
        
        QLabel#dateLabel {
            color: %2;
            font-weight: 500;
        }
        
        QLabel#timeLabel {
            color: %4;
        }
        
        QFrame#buttonFrame {
            background-color: transparent;
        }
    )").arg(backgroundColor().name())
       .arg(textColor().name())
       .arg(primaryColor().name())
       .arg(mutedTextColor().name());
}

QString ThemeManager::getButtonStyleSheet() const
{
    return QString(R"(
        QPushButton {
            background-color: %1;
            border: none;
            border-radius: 8px;
            color: white;
            font-size: 14px;
            font-weight: bold;
            padding: 8px 16px;
        }
        
        QPushButton:hover {
            background-color: %2;
        }
        
        QPushButton:pressed {
            background-color: %3;
        }
        
        QPushButton:disabled {
            background-color: %4;
            color: %5;
        }
    )").arg(primaryColor().name())
       .arg(hoverColor().name())
       .arg(pressedColor().name())
       .arg(borderColor().name())
       .arg(mutedTextColor().name());
}

QString ThemeManager::getMeetingWidgetStyleSheet() const
{
    return QString(R"(
        QWidget#meetingWidget {
            background-color: %1;
            border-right: 1px solid %2;
        }
        
        QFrame#videoFrame {
            background-color: %3;
            border: 1px solid %2;
            border-radius: 4px;
        }
        
        QLabel#participantName {
            background-color: rgba(0, 0, 0, 0.7);
            color: white;
            padding: 4px 8px;
            border-radius: 4px;
        }
        
        QWidget#controlBar {
            background-color: %3;
            border-top: 1px solid %2;
        }
        
        QPushButton#controlButton {
            background-color: %4;
            border: 1px solid %2;
            border-radius: 20px;
            color: %5;
            font-size: 12px;
            min-width: 40px;
            min-height: 40px;
            max-width: 40px;
            max-height: 40px;
        }
        
        QPushButton#controlButton:hover {
            background-color: %6;
        }
        
        QPushButton#controlButton:pressed {
            background-color: %7;
        }
        
        QPushButton#controlButton:checked {
            background-color: #ff4d4f;
            color: white;
        }
    )").arg(backgroundColor().name())
       .arg(borderColor().name())
       .arg(foregroundColor().name())
       .arg(secondaryColor().name())
       .arg(textColor().name())
       .arg(hoverColor().name())
       .arg(pressedColor().name());
}

QString ThemeManager::getChatWidgetStyleSheet() const
{
    return QString(R"(
        QWidget#chatWidget {
            background-color: %1;
            border-left: 1px solid %2;
        }
        
        QLabel#chatTitle {
            background-color: %3;
            color: %4;
            padding: 12px;
            font-weight: bold;
            border-bottom: 1px solid %2;
        }
        
        QScrollArea#chatArea {
            background-color: %1;
            border: none;
        }
        
        QWidget#chatContent {
            background-color: %1;
        }
        
        QFrame#messageFrame {
            background-color: %3;
            border: 1px solid %2;
            border-radius: 8px;
            margin: 4px;
            padding: 8px;
        }
        
        QLabel#senderName {
            color: %5;
            font-weight: bold;
            font-size: 12px;
        }
        
        QLabel#messageText {
            color: %4;
            font-size: 13px;
        }
        
        QLabel#messageTime {
            color: %6;
            font-size: 11px;
        }
        
        QLineEdit#messageInput {
            background-color: %3;
            border: 1px solid %2;
            border-radius: 4px;
            padding: 8px;
            color: %4;
            font-size: 13px;
        }
        
        QLineEdit#messageInput:focus {
            border-color: %5;
        }
        
        QPushButton#sendButton {
            background-color: %5;
            border: none;
            border-radius: 4px;
            color: white;
            font-weight: bold;
            padding: 8px 16px;
        }
        
        QPushButton#sendButton:hover {
            background-color: %7;
        }
        
        QPushButton#sendButton:pressed {
            background-color: %8;
        }
    )").arg(backgroundColor().name())
       .arg(borderColor().name())
       .arg(foregroundColor().name())
       .arg(textColor().name())
       .arg(primaryColor().name())
       .arg(mutedTextColor().name())
       .arg(hoverColor().name())
       .arg(pressedColor().name());
}

QString ThemeManager::getSideBarMaterialStyleSheet() const
{
    const QColor bg = foregroundColor();
    const QColor txt = textColor();
    const QColor accent = primaryColor();
    const QColor hoverC = hoverColor();
    const QColor pressedC = pressedColor();

    auto rgba = [](const QColor &c, double a) {
        return QString("rgba(%1, %2, %3, %4)")
            .arg(c.red()).arg(c.green()).arg(c.blue()).arg(a, 0, 'f', 2);
    };

    return QString(R"(
        QWidget#sideBar {
            background-color: %1;
            border-right: 1px solid %2;
        }

        QPushButton#sideBarNavButton {
            background-color: transparent;
            border: none;
            border-radius: 10px;
            color: %3;
            font-size: 13px;
            font-weight: 500;
            padding: 10px 12px;
            text-align: left;
        }

        QPushButton#sideBarNavButton:hover {
            background-color: %4;
        }

        QPushButton#sideBarNavButton:pressed {
            background-color: %5;
        }

        QPushButton#sideBarNavButton:checked {
            background-color: %6;
            color: %7;
            font-weight: 600;
            border-left: 3px solid %7;
        }
    )")
        .arg(bg.name())
        .arg(borderColor().name())
        .arg(txt.name())
        .arg(rgba(hoverC, 0.12))
        .arg(rgba(pressedC, 0.14))
        .arg(rgba(accent, 0.16))
        .arg(accent.name());
}

void ThemeManager::loadThemeColors()
{
    // Colors are already initialized in the struct definitions
    // This method can be used to load custom colors from settings if needed
}

void ThemeManager::applyThemeToApplication()
{
    QApplication *app = qobject_cast<QApplication*>(QApplication::instance());
    if (!app) {
        return;
    }
    
    // Set application palette
    QPalette palette;
    
    if (m_currentTheme == DarkTheme) {
        palette.setColor(QPalette::Window, m_darkColors.background);
        palette.setColor(QPalette::WindowText, m_darkColors.text);
        palette.setColor(QPalette::Base, m_darkColors.foreground);
        palette.setColor(QPalette::AlternateBase, m_darkColors.secondary);
        palette.setColor(QPalette::ToolTipBase, m_darkColors.foreground);
        palette.setColor(QPalette::ToolTipText, m_darkColors.text);
        palette.setColor(QPalette::Text, m_darkColors.text);
        palette.setColor(QPalette::Button, m_darkColors.secondary);
        palette.setColor(QPalette::ButtonText, m_darkColors.text);
        palette.setColor(QPalette::BrightText, Qt::red);
        palette.setColor(QPalette::Link, m_darkColors.primary);
        palette.setColor(QPalette::Highlight, m_darkColors.primary);
        palette.setColor(QPalette::HighlightedText, Qt::white);
    } else {
        palette.setColor(QPalette::Window, m_lightColors.background);
        palette.setColor(QPalette::WindowText, m_lightColors.text);
        palette.setColor(QPalette::Base, m_lightColors.foreground);
        palette.setColor(QPalette::AlternateBase, m_lightColors.secondary);
        palette.setColor(QPalette::ToolTipBase, m_lightColors.foreground);
        palette.setColor(QPalette::ToolTipText, m_lightColors.text);
        palette.setColor(QPalette::Text, m_lightColors.text);
        palette.setColor(QPalette::Button, m_lightColors.secondary);
        palette.setColor(QPalette::ButtonText, m_lightColors.text);
        palette.setColor(QPalette::BrightText, Qt::red);
        palette.setColor(QPalette::Link, m_lightColors.primary);
        palette.setColor(QPalette::Highlight, m_lightColors.primary);
        palette.setColor(QPalette::HighlightedText, Qt::white);
    }
    
    app->setPalette(palette);
}