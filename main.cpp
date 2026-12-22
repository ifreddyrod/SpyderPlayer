#include "SpyderVersion.h"
#include "SpyderPlayerApp.h"

#include <QApplication>
#include <QVariant>
#include <QStyleFactory>
#include <QIcon>
#include <QDir>
#include <QFile>
#include "Global.h"
#include "AppData.h"

SpyderPlayerApp *spyderPlayer;
AppData *appData;

static void ConfigureVLCPlugins()
{
    if (!qEnvironmentVariableIsEmpty("VLC_PLUGIN_PATH"))
        return;

    QDir appDir(QCoreApplication::applicationDirPath());

    QString pluginPath;

#if defined(Q_OS_MACOS)
    pluginPath = appDir.absoluteFilePath("../Frameworks/vlc/plugins");
#elif defined(Q_OS_WIN)
    pluginPath = appDir.absoluteFilePath("plugins");
#else
    return;
#endif

    pluginPath = QDir::cleanPath(pluginPath);

    if (QDir(pluginPath).exists())
    {
        qputenv("VLC_PLUGIN_PATH", QFile::encodeName(pluginPath));
        PRINT << "VLC Plugin Path: " << pluginPath;
    }
}

int main(int argc, char *argv[])
{
    //-----------------------------
    // Set Environment Variables
    //-----------------------------
    if (qgetenv("XDG_SESSION_TYPE") == "wayland")
    {
        qputenv("QT_QPA_PLATFORM", "xcb");
    }

    //-----------------------------
    // Load AppData from file
    //-----------------------------
    G_AppDataDirectory = GetUserAppDataDirectory("SpyderPlayer") + "/";
    string appDataPath = G_AppDataDirectory + APPDATA_FILENAME;

    PRINT << "AppData Path: " << appDataPath;

    appData = new AppData(appDataPath);

    //-----------------------------
    // Set App Specific Settings
    //-----------------------------
    // Set Qt application scale factor
    double appScaleFactor = appData->AppScaleFactor_;
    qputenv("QT_SCALE_FACTOR",
            QString::number(appScaleFactor).toStdString().c_str());

    // Enable debug logging to file
    G_LogToFile = appData->EnableFileLogging_;
    if (G_LogToFile)
        qInstallMessageHandler(LogFileOutput);

    //-----------------------------
    // Create QApp Instance
    //-----------------------------
    QApplication app(argc, argv);
    app.setApplicationVersion(QStringLiteral(APP_VERSION));
    app.setProperty("buildNumber", APP_BUILD_NUMBER);
    app.setProperty("gitHash", QStringLiteral(APP_GIT_HASH));
    app.setProperty("gitBranch", QStringLiteral(APP_GIT_BRANCH));
    app.setStyle(QStyleFactory::create("Fusion"));
    app.setWindowIcon(QIcon(":/icons/icons/spider_dark_icon.icns"));

    //-----------------------------
    // Configure VLC Plugins
    //-----------------------------
    ConfigureVLCPlugins();

    //-----------------------------
    // Create Player Instance
    //-----------------------------
    spyderPlayer = new SpyderPlayerApp(nullptr, appData);
    spyderPlayer->show();
    spyderPlayer->OnHSplitterResized(0, 0);

    int appReturn = app.exec();

    return appReturn;
}
