#include "update_manager.h"
#include "src/core/app/version.h"
#include "src/core/config/settings_service.h"
#include <QDebug>

#ifdef Q_OS_MACOS
#include "sparkle_updater.h"
#elif defined(Q_OS_WIN)
#include "winsparkle_updater.h"
#elif defined(Q_OS_LINUX)
#include "appimage_updater.h"
#endif

UpdateManager::UpdateManager(QObject *parent)
    : QObject(parent)
    , m_autoCheckEnabled(true)
    , m_checkInterval(24)  
    , m_isChecking(false)
    , m_latestVersion("")
    , m_checkTimer(new QTimer(this))
    , m_platformUpdater(nullptr)
{
    loadSettings();
    
    connect(m_checkTimer, &QTimer::timeout, this, &UpdateManager::performScheduledCheck);
}

UpdateManager::~UpdateManager()
{
    stopScheduledChecks();
    
#ifdef Q_OS_MACOS
    if (m_platformUpdater) {
        delete static_cast<SparkleUpdater*>(m_platformUpdater);
    }
#elif defined(Q_OS_WIN)
    if (m_platformUpdater) {
        delete static_cast<WinSparkleUpdater*>(m_platformUpdater);
    }
#elif defined(Q_OS_LINUX)
    if (m_platformUpdater) {
        delete static_cast<AppImageUpdater*>(m_platformUpdater);
    }
#endif
}

void UpdateManager::initialize()
{
    qDebug() << "UpdateManager: Initializing platform-specific updater";
    
#ifdef Q_OS_MACOS
    m_platformUpdater = new SparkleUpdater(this);
    auto* updater = static_cast<SparkleUpdater*>(m_platformUpdater);
    updater->initialize();
    
    connect(updater, &SparkleUpdater::updateAvailable, this, &UpdateManager::updateAvailable);
    connect(updater, &SparkleUpdater::updateCheckComplete, this, &UpdateManager::updateCheckComplete);
    connect(updater, &SparkleUpdater::updateCheckFailed, this, &UpdateManager::updateCheckFailed);
    
#elif defined(Q_OS_WIN)
    m_platformUpdater = new WinSparkleUpdater(this);
    auto* updater = static_cast<WinSparkleUpdater*>(m_platformUpdater);
    updater->initialize();
    
    connect(updater, &WinSparkleUpdater::updateAvailable, this, &UpdateManager::updateAvailable);
    connect(updater, &WinSparkleUpdater::updateCheckComplete, this, &UpdateManager::updateCheckComplete);
    connect(updater, &WinSparkleUpdater::updateCheckFailed, this, &UpdateManager::updateCheckFailed);
    
#elif defined(Q_OS_LINUX)
    m_platformUpdater = new AppImageUpdater(this);
    auto* updater = static_cast<AppImageUpdater*>(m_platformUpdater);
    updater->initialize();
    
    connect(updater, &AppImageUpdater::updateAvailable, this, &UpdateManager::updateAvailable);
    connect(updater, &AppImageUpdater::updateCheckComplete, this, &UpdateManager::updateCheckComplete);
    connect(updater, &AppImageUpdater::updateCheckFailed, this, &UpdateManager::updateCheckFailed);
#else
    qWarning() << "UpdateManager: Platform not supported for auto-updates";
#endif
    
    if (m_autoCheckEnabled) {
        startScheduledChecks();
        
        
        QTimer::singleShot(5000, this, &UpdateManager::checkForUpdatesInBackground);
    }
}

QString UpdateManager::currentVersion() const
{
    return AppVersion::getVersionString();
}

bool UpdateManager::autoCheckEnabled() const
{
    return m_autoCheckEnabled;
}

int UpdateManager::checkInterval() const
{
    return m_checkInterval;
}

bool UpdateManager::isChecking() const
{
    return m_isChecking;
}

QString UpdateManager::latestVersion() const
{
    return m_latestVersion;
}

void UpdateManager::setAutoCheckEnabled(bool enabled)
{
    if (m_autoCheckEnabled != enabled) {
        m_autoCheckEnabled = enabled;
        saveSettings();
        emit autoCheckEnabledChanged();
        
        if (enabled) {
            startScheduledChecks();
        } else {
            stopScheduledChecks();
        }
    }
}

void UpdateManager::setCheckInterval(int hours)
{
    if (m_checkInterval != hours && hours > 0) {
        m_checkInterval = hours;
        saveSettings();
        emit checkIntervalChanged();
        
        if (m_autoCheckEnabled) {
            stopScheduledChecks();
            startScheduledChecks();
        }
    }
}

void UpdateManager::checkForUpdates()
{
    qDebug() << "UpdateManager: Manual update check requested";
    
    if (m_isChecking) {
        qWarning() << "UpdateManager: Update check already in progress";
        return;
    }
    
    m_isChecking = true;
    emit isCheckingChanged();
    
#ifdef Q_OS_MACOS
    if (m_platformUpdater) {
        static_cast<SparkleUpdater*>(m_platformUpdater)->checkForUpdates();
    }
#elif defined(Q_OS_WIN)
    if (m_platformUpdater) {
        static_cast<WinSparkleUpdater*>(m_platformUpdater)->checkForUpdates();
    }
#elif defined(Q_OS_LINUX)
    if (m_platformUpdater) {
        static_cast<AppImageUpdater*>(m_platformUpdater)->checkForUpdates();
    }
#else
    qWarning() << "UpdateManager: Platform not supported";
    m_isChecking = false;
    emit isCheckingChanged();
    emit updateCheckFailed("Platform not supported for auto-updates");
#endif
}

void UpdateManager::checkForUpdatesInBackground()
{
    qDebug() << "UpdateManager: Background update check";
    
    if (m_isChecking) {
        return;
    }
    
    m_isChecking = true;
    emit isCheckingChanged();
    
#ifdef Q_OS_MACOS
    if (m_platformUpdater) {
        static_cast<SparkleUpdater*>(m_platformUpdater)->checkForUpdatesInBackground();
    }
#elif defined(Q_OS_WIN)
    if (m_platformUpdater) {
        static_cast<WinSparkleUpdater*>(m_platformUpdater)->checkForUpdatesInBackground();
    }
#elif defined(Q_OS_LINUX)
    if (m_platformUpdater) {
        static_cast<AppImageUpdater*>(m_platformUpdater)->checkForUpdatesInBackground();
    }
#endif
    
    m_isChecking = false;
    emit isCheckingChanged();
}

QString UpdateManager::getUpdateCheckIntervalText() const
{
    switch (m_checkInterval) {
        case 1: return "Hourly";
        case 6: return "Every 6 hours";
        case 12: return "Every 12 hours";
        case 24: return "Daily";
        case 168: return "Weekly";
        default: return QString("%1 hours").arg(m_checkInterval);
    }
}

void UpdateManager::performScheduledCheck()
{
    if (m_autoCheckEnabled) {
        qDebug() << "UpdateManager: Performing scheduled update check";
        checkForUpdatesInBackground();
    }
}

void UpdateManager::loadSettings()
{
    m_autoCheckEnabled = SettingsService::Instance().getValue("updates/auto_check_enabled", true).toBool();
    m_checkInterval = SettingsService::Instance().getValue("updates/check_interval", 24).toInt();
}

void UpdateManager::saveSettings()
{
    SettingsService::Instance().saveValue("updates/auto_check_enabled", m_autoCheckEnabled);
    SettingsService::Instance().saveValue("updates/check_interval", m_checkInterval);
}

void UpdateManager::startScheduledChecks()
{
    if (m_checkInterval > 0) {
        int intervalMs = m_checkInterval * 60 * 60 * 1000;  
        m_checkTimer->start(intervalMs);
        qDebug() << "UpdateManager: Started scheduled checks every" << m_checkInterval << "hours";
    }
}

void UpdateManager::stopScheduledChecks()
{
    m_checkTimer->stop();
    qDebug() << "UpdateManager: Stopped scheduled checks";
}





