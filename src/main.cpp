#include <QApplication>
#include <QCommandLineParser>
#include <QStyleFactory>
#include <QDir>
#include <QStandardPaths>

#include "ui/MainWindow.h"
#include "core/Settings.h"
#include "core/Database.h"

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    
    // Application metadata
    app.setApplicationName("MediaStudio");
    app.setApplicationVersion("1.0.0");
    app.setOrganizationName("MediaStudio");
    app.setOrganizationDomain("mediastudio.local");
    
    // Command line parser
    QCommandLineParser parser;
    parser.setApplicationDescription("Cross-Platform Media Organizer");
    parser.addHelpOption();
    parser.addVersionOption();
    
    QCommandLineOption libraryOption(
        QStringList() << "l" << "library",
        "Path to media library folder",
        "path"
    );
    parser.addOption(libraryOption);
    
    parser.process(app);
    
    // Initialize settings
    Settings& settings = Settings::instance();
    
    // Apply theme
    if (settings.theme() == "dark") {
        app.setStyle(QStyleFactory::create("Fusion"));
        
        QPalette darkPalette;
        darkPalette.setColor(QPalette::Window, QColor(30, 30, 30));
        darkPalette.setColor(QPalette::WindowText, Qt::white);
        darkPalette.setColor(QPalette::Base, QColor(25, 25, 25));
        darkPalette.setColor(QPalette::AlternateBase, QColor(35, 35, 35));
        darkPalette.setColor(QPalette::ToolTipBase, QColor(45, 45, 45));
        darkPalette.setColor(QPalette::ToolTipText, Qt::white);
        darkPalette.setColor(QPalette::Text, Qt::white);
        darkPalette.setColor(QPalette::Button, QColor(45, 45, 45));
        darkPalette.setColor(QPalette::ButtonText, Qt::white);
        darkPalette.setColor(QPalette::BrightText, Qt::red);
        darkPalette.setColor(QPalette::Link, QColor(66, 155, 248));
        darkPalette.setColor(QPalette::Highlight, QColor(66, 155, 248));
        darkPalette.setColor(QPalette::HighlightedText, Qt::white);
        darkPalette.setColor(QPalette::Disabled, QPalette::Text, QColor(128, 128, 128));
        darkPalette.setColor(QPalette::Disabled, QPalette::ButtonText, QColor(128, 128, 128));
        
        app.setPalette(darkPalette);
    }
    
    // Ensure data directory exists
    QString dataPath = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    QDir().mkpath(dataPath);
    
    // Initialize database
    Database& db = Database::instance();
    if (!db.initialize(dataPath + "/mediastudio.db")) {
        qCritical() << "Failed to initialize database";
        return 1;
    }
    
    // Create and show main window
    MainWindow mainWindow;
    mainWindow.show();
    
    // Handle command line library path
    if (parser.isSet(libraryOption)) {
        QString libraryPath = parser.value(libraryOption);
        mainWindow.addLibraryFolder(libraryPath);
    }
    
    return app.exec();
}
