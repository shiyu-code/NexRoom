#include <QApplication>
#include <QStyleFactory>
#include <QDir>
#include <QStandardPaths>
#include <QTranslator>
#include <QLibraryInfo>
#include <QLocale>
#include <QSplashScreen>
#include <QPixmap>
#include <QTimer>
#include <QByteArray>

#ifdef _WIN32
#ifdef _DEBUG
#include <windows.h>
#include <cstdio>
#endif
#endif

#include "ui/MainWindow.h"
#include "utils/ThemeManager.h"

int main(int argc, char *argv[])
{
    // In Debug on Windows, allocate a console and force Qt to log to stderr
#ifdef _WIN32
#ifdef _DEBUG
    AllocConsole();
    FILE* fp;
    freopen_s(&fp, "CONOUT$", "w", stdout);
    freopen_s(&fp, "CONOUT$", "w", stderr);
    // Ensure no buffering so logs appear immediately
    setvbuf(stdout, nullptr, _IONBF, 0);
    setvbuf(stderr, nullptr, _IONBF, 0);
    qputenv("QT_FORCE_STDERR_LOGGING", QByteArray("1"));
#endif
#endif

    // Enable high DPI scaling
    QApplication::setAttribute(Qt::AA_EnableHighDpiScaling);
    QApplication::setAttribute(Qt::AA_UseHighDpiPixmaps);
    
    QApplication app(argc, argv);
    // Prevent app from quitting when splash window closes before main window shows
    app.setQuitOnLastWindowClosed(false);
    
    // Set application properties
    app.setApplicationName("NexRoom");
    app.setApplicationVersion("1.0.0");
    app.setApplicationDisplayName("NexRoom - 视频会议");
    app.setOrganizationName("NexRoom Team");
    app.setOrganizationDomain("nexroom.com");
    
    QIcon appIconSvg(":/icons/app_icon.svg");
    if (!appIconSvg.isNull()) {
        app.setWindowIcon(appIconSvg);
    } else {
        app.setWindowIcon(QIcon(":/icons/app_icon.png"));
    }
    
    // Create application data directory
    QString appDataPath = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    QDir().mkpath(appDataPath);
    
    // Initialize theme manager
    ThemeManager::instance().initialize();
    
    // Setup internationalization
    QTranslator translator;
    QTranslator qtTranslator;
    
    QString locale = QLocale::system().name();
    
    // Load Qt translations
    if (qtTranslator.load("qt_" + locale, QLibraryInfo::location(QLibraryInfo::TranslationsPath))) {
        app.installTranslator(&qtTranslator);
    }
    
    // Load application translations
    if (translator.load("nexroom_" + locale, ":/translations")) {
        app.installTranslator(&translator);
    }
    
    // Create splash screen
    QPixmap splashPixmap(":/images/splash.png");
    if (splashPixmap.isNull()) {
        // Create a simple splash screen if image is not available
        splashPixmap = QPixmap(400, 300);
        splashPixmap.fill(QColor(45, 45, 48));
    }
    
    QSplashScreen splash(splashPixmap);
    splash.show();
    splash.showMessage(QObject::tr("正在启动 NexRoom..."), Qt::AlignBottom | Qt::AlignCenter, Qt::white);
    
    app.processEvents();
    
    // Initialize main window
    MainWindow window;
    
    // 立即结束闪屏并显示主窗口，避免因无窗口导致退出
    splash.finish(&window);
    window.show();
    window.raise();
    window.activateWindow();
    
    return app.exec();
}