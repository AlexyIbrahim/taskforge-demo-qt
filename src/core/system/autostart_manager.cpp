#include "autostart_manager.h"
#include "src/core/utils/logger.h"
#include <QCoreApplication>
#include <QStandardPaths>
#include <QDir>
#include <QFile>
#include <QTextStream>
#include <QFileInfo>

#ifdef Q_OS_MAC
#include <CoreFoundation/CoreFoundation.h>
#include <CoreServices/CoreServices.h>
#endif

#ifdef Q_OS_WIN
#include <windows.h>
#include <QSettings>
#endif

AutostartManager::AutostartManager(QObject* parent)
    : QObject(parent)
    , m_enabled(false)
{
    
    m_enabled = isEnabled();
}

AutostartManager::~AutostartManager()
{
}

bool AutostartManager::isEnabled() const
{
#ifdef Q_OS_MAC
    return isEnabledMacOS();
#elif defined(Q_OS_WIN)
    return isEnabledWindows();
#elif defined(Q_OS_LINUX)
    return isEnabledLinux();
#else
    qWarning() << "Autostart not implemented for this platform";
    return false;
#endif
}

bool AutostartManager::setEnabled(bool enabled)
{
    bool success = false;
    
#ifdef Q_OS_MAC
    success = setEnabledMacOS(enabled);
#elif defined(Q_OS_WIN)
    success = setEnabledWindows(enabled);
#elif defined(Q_OS_LINUX)
    success = setEnabledLinux(enabled);
#else
    qWarning() << "Autostart not implemented for this platform";
    emit error("Autostart not supported on this platform");
    return false;
#endif

    if (success) {
        m_enabled = enabled;
        emit enabledChanged(enabled);
        qLog("AutostartManager") << "Autostart" << (enabled ? "enabled" : "disabled");
    } else {
        emit error("Failed to " + QString(enabled ? "enable" : "disable") + " autostart");
    }
    
    return success;
}

QString AutostartManager::getAutostartPath() const
{
#ifdef Q_OS_MAC
    return getAutostartPathMacOS();
#elif defined(Q_OS_WIN)
    return getAutostartPathWindows();
#elif defined(Q_OS_LINUX)
    return getAutostartPathLinux();
#else
    return QString();
#endif
}


bool AutostartManager::isEnabledMacOS() const
{
    QString plistPath = getAutostartPathMacOS();
    return QFile::exists(plistPath);
}

bool AutostartManager::setEnabledMacOS(bool enabled)
{
    QString plistPath = getAutostartPathMacOS();
    QFileInfo plistInfo(plistPath);
    
    
    QDir plistDir = plistInfo.dir();
    if (!plistDir.exists()) {
        if (!plistDir.mkpath(".")) {
            qWarning() << "Failed to create LaunchAgents directory:" << plistDir.path();
            return false;
        }
    }
    
    if (enabled) {
        
        QString executablePath = getAppExecutablePath();
        QString appName = getAppName();
        QString bundleId = QCoreApplication::organizationName().toLower() + "." + appName;
        
        QString plistContent = QString(
            "<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n"
            "<!DOCTYPE plist PUBLIC \"-//Apple//DTD PLIST 1.0//EN\" \"http://www.apple.com/DTDs/PropertyList-1.0.dtd\">\n"
            "<plist version=\"1.0\">\n"
            "<dict>\n"
            "    <key>Label</key>\n"
            "    <string>%1</string>\n"
            "    <key>ProgramArguments</key>\n"
            "    <array>\n"
            "        <string>%2</string>\n"
            "    </array>\n"
            "    <key>RunAtLoad</key>\n"
            "    <true/>\n"
            "    <key>KeepAlive</key>\n"
            "    <false/>\n"
            "</dict>\n"
            "</plist>\n"
        ).arg(bundleId, executablePath);
        
        QFile plistFile(plistPath);
        if (!plistFile.open(QIODevice::WriteOnly | QIODevice::Text)) {
            qWarning() << "Failed to create plist file:" << plistPath;
            return false;
        }
        
        QTextStream out(&plistFile);
        out << plistContent;
        plistFile.close();
        
        qLog("AutostartManager") << "Created LaunchAgent plist:" << plistPath;
        return true;
    } else {
        
        if (QFile::exists(plistPath)) {
            if (!QFile::remove(plistPath)) {
                qWarning() << "Failed to remove plist file:" << plistPath;
                return false;
            }
            qLog("AutostartManager") << "Removed LaunchAgent plist:" << plistPath;
        }
        return true;
    }
}

QString AutostartManager::getAutostartPathMacOS() const
{
    QString homeDir = QDir::homePath();
    QString appName = getAppName();
    QString bundleId = QCoreApplication::organizationName().toLower() + "." + appName;
    return homeDir + "/Library/LaunchAgents/" + bundleId + ".plist";
}


bool AutostartManager::isEnabledWindows() const
{
#ifdef Q_OS_WIN
    QSettings settings("HKEY_CURRENT_USER\\Software\\Microsoft\\Windows\\CurrentVersion\\Run", QSettings::NativeFormat);
    QString appName = getAppName();
    return settings.contains(appName);
#else
    return false;
#endif
}

bool AutostartManager::setEnabledWindows(bool enabled)
{
#ifdef Q_OS_WIN
    QSettings settings("HKEY_CURRENT_USER\\Software\\Microsoft\\Windows\\CurrentVersion\\Run", QSettings::NativeFormat);
    QString appName = getAppName();
    
    if (enabled) {
        QString executablePath = getAppExecutablePath();
        
        QString quotedPath = "\"" + QDir::toNativeSeparators(executablePath) + "\"";
        settings.setValue(appName, quotedPath);
        qLog("AutostartManager") << "Added to Windows registry Run key";
        return true;
    } else {
        settings.remove(appName);
        qLog("AutostartManager") << "Removed from Windows registry Run key";
        return true;
    }
#else
    return false;
#endif
}

QString AutostartManager::getAutostartPathWindows() const
{
    return "HKEY_CURRENT_USER\\Software\\Microsoft\\Windows\\CurrentVersion\\Run";
}


bool AutostartManager::isEnabledLinux() const
{
    QString desktopFilePath = getAutostartPathLinux();
    return QFile::exists(desktopFilePath);
}

bool AutostartManager::setEnabledLinux(bool enabled)
{
    QString desktopFilePath = getAutostartPathLinux();
    QFileInfo desktopInfo(desktopFilePath);
    
    
    QDir autostartDir = desktopInfo.dir();
    if (!autostartDir.exists()) {
        if (!autostartDir.mkpath(".")) {
            qWarning() << "Failed to create autostart directory:" << autostartDir.path();
            return false;
        }
    }
    
    if (enabled) {
        
        QString executablePath = getAppExecutablePath();
        QString appName = getAppName();
        
        QString desktopContent = QString(
            "[Desktop Entry]\n"
            "Type=Application\n"
            "Name=%1\n"
            "Exec=%2\n"
            "Terminal=false\n"
            "X-GNOME-Autostart-enabled=true\n"
        ).arg(appName, executablePath);
        
        QFile desktopFile(desktopFilePath);
        if (!desktopFile.open(QIODevice::WriteOnly | QIODevice::Text)) {
            qWarning() << "Failed to create .desktop file:" << desktopFilePath;
            return false;
        }
        
        QTextStream out(&desktopFile);
        out << desktopContent;
        desktopFile.close();
        
        
        desktopFile.setPermissions(QFile::ReadOwner | QFile::WriteOwner | QFile::ExeOwner |
                                   QFile::ReadGroup | QFile::ExeGroup |
                                   QFile::ReadOther | QFile::ExeOther);
        
        qLog("AutostartManager") << "Created autostart .desktop file:" << desktopFilePath;
        return true;
    } else {
        
        if (QFile::exists(desktopFilePath)) {
            if (!QFile::remove(desktopFilePath)) {
                qWarning() << "Failed to remove .desktop file:" << desktopFilePath;
                return false;
            }
            qLog("AutostartManager") << "Removed autostart .desktop file:" << desktopFilePath;
        }
        return true;
    }
}

QString AutostartManager::getAutostartPathLinux() const
{
    QString configHome = qEnvironmentVariable("XDG_CONFIG_HOME");
    if (configHome.isEmpty()) {
        configHome = QDir::homePath() + "/.config";
    }
    QString appName = getAppName();
    return configHome + "/autostart/" + appName + ".desktop";
}

QString AutostartManager::getAppExecutablePath() const
{
    QString path = QCoreApplication::applicationFilePath();
    
#ifdef Q_OS_MAC
    
    if (path.contains(".app/Contents/MacOS/")) {
        
        int appIndex = path.indexOf(".app/Contents/MacOS/");
        if (appIndex != -1) {
            path = path.left(appIndex + 4); 
            
            path = "/usr/bin/open -a " + path;
        }
    }
#endif
    
    return path;
}

QString AutostartManager::getAppName() const
{
    QString appName = QCoreApplication::applicationName();
    if (appName.isEmpty()) {
        appName = "TaskForge";
    }
    return appName;
}

