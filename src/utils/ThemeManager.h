#ifndef THEMEMANAGER_H
#define THEMEMANAGER_H

#include <QObject>
#include <QString>
#include <QColor>
#include <QFont>

class ThemeManager : public QObject
{
    Q_OBJECT

public:
    enum Theme {
        LightTheme,
        DarkTheme
    };

    static ThemeManager& instance();
    
    void initialize();
    void setTheme(Theme theme);
    Theme currentTheme() const { return m_currentTheme; }
    
    // Color getters
    QColor backgroundColor() const;
    QColor foregroundColor() const;
    QColor primaryColor() const;
    QColor secondaryColor() const;
    QColor accentColor() const;
    QColor borderColor() const;
    QColor hoverColor() const;
    QColor pressedColor() const;
    QColor textColor() const;
    QColor mutedTextColor() const;
    
    // Style sheet getters
    QString getMainWindowStyleSheet() const;
    QString getButtonStyleSheet() const;
    QString getMeetingWidgetStyleSheet() const;
    QString getChatWidgetStyleSheet() const;
    QString getSideBarMaterialStyleSheet() const;
    
signals:
    void themeChanged(Theme theme);

private:
    explicit ThemeManager(QObject *parent = nullptr);
    ~ThemeManager() = default;
    
    void loadThemeColors();
    void applyThemeToApplication();
    
    Theme m_currentTheme;
    
    // Light theme colors
    struct LightThemeColors {
        QColor background = QColor(245, 245, 245);
        QColor foreground = QColor(255, 255, 255);
        QColor primary = QColor(24, 144, 255);
        QColor secondary = QColor(245, 245, 245);
        QColor accent = QColor(82, 196, 26);
        QColor border = QColor(217, 217, 217);
        QColor hover = QColor(64, 169, 255);
        QColor pressed = QColor(9, 109, 217);
        QColor text = QColor(38, 38, 38);
        QColor mutedText = QColor(140, 140, 140);
    } m_lightColors;
    
    // Dark theme colors
    struct DarkThemeColors {
        QColor background = QColor(45, 45, 48);
        QColor foreground = QColor(60, 60, 60);
        QColor primary = QColor(24, 144, 255);
        QColor secondary = QColor(75, 75, 75);
        QColor accent = QColor(82, 196, 26);
        QColor border = QColor(90, 90, 90);
        QColor hover = QColor(64, 169, 255);
        QColor pressed = QColor(9, 109, 217);
        QColor text = QColor(255, 255, 255);
        QColor mutedText = QColor(180, 180, 180);
    } m_darkColors;
};

#endif // THEMEMANAGER_H