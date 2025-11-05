#include "winsparkle_updater.h"

#ifdef Q_OS_WIN

#include "src/core/app/version.h"
#include <QDebug>
#include <QCoreApplication>


#ifndef CI_BUILD
#include <winsparkle.h>
#endif

static WinSparkleUpdater* g_updaterInstance = nullptr;


static void win_sparkle_can_shutdown_callback()
{
    qDebug() << "WinSparkle: Can shutdown callback";
    if (g_updaterInstance) {
        QCoreApplication::quit();
    }
}

static void win_sparkle_shutdown_request_callback()
{
    qDebug() << "WinSparkle: Shutdown request callback";
    if (g_updaterInstance) {
        QCoreApplication::quit();
    }
}

static void win_sparkle_update_cancelled_callback()
{
    qDebug() << "WinSparkle: Update cancelled";
    if (g_updaterInstance) {
        emit g_updaterInstance->updateCheckComplete(false);
    }
}

static void win_sparkle_update_skipped_callback()
{
    qDebug() << "WinSparkle: Update skipped";
    if (g_updaterInstance) {
        emit g_updaterInstance->updateCheckComplete(false);
    }
}

static void win_sparkle_update_postponed_callback()
{
    qDebug() << "WinSparkle: Update postponed";
    if (g_updaterInstance) {
        emit g_updaterInstance->updateCheckComplete(true);
    }
}

static void win_sparkle_did_not_find_update_callback()
{
    qDebug() << "WinSparkle: No update found";
    if (g_updaterInstance) {
        emit g_updaterInstance->updateCheckComplete(false);
    }
}

static void win_sparkle_did_find_update_callback()
{
    qDebug() << "WinSparkle: Update found";
    if (g_updaterInstance) {
        emit g_updaterInstance->updateAvailable("", "");  
    }
}

static void win_sparkle_error_callback()
{
    qDebug() << "WinSparkle: Error occurred";
    if (g_updaterInstance) {
        emit g_updaterInstance->updateCheckFailed("Update check failed");
    }
}

WinSparkleUpdater::WinSparkleUpdater(QObject *parent)
    : QObject(parent)
    , m_initialized(false)
{
    g_updaterInstance = this;
}

WinSparkleUpdater::~WinSparkleUpdater()
{
    if (m_initialized) {
#ifndef CI_BUILD
        win_sparkle_cleanup();
#endif
    }
    g_updaterInstance = nullptr;
}

void WinSparkleUpdater::initialize()
{
    qDebug() << "WinSparkleUpdater: Initializing WinSparkle";
    
#ifndef CI_BUILD
    
    win_sparkle_set_app_details(
        L"Reddeer Tech",
        L"TaskForge",
        L"" APP_VERSION
    );
    
    
    QString feedUrl = QString(UPDATE_FEED_URL_WINDOWS);
    win_sparkle_set_appcast_url(feedUrl.toUtf8().constData());
    
    
    win_sparkle_set_can_shutdown_callback(win_sparkle_can_shutdown_callback);
    win_sparkle_set_shutdown_request_callback(win_sparkle_shutdown_request_callback);
    win_sparkle_set_update_cancelled_callback(win_sparkle_update_cancelled_callback);
    win_sparkle_set_update_skipped_callback(win_sparkle_update_skipped_callback);
    win_sparkle_set_update_postponed_callback(win_sparkle_update_postponed_callback);
    win_sparkle_set_did_not_find_update_callback(win_sparkle_did_not_find_update_callback);
    win_sparkle_set_did_find_update_callback(win_sparkle_did_find_update_callback);
    win_sparkle_set_error_callback(win_sparkle_error_callback);
    
    
    win_sparkle_set_automatic_check_for_updates(1);
    
    
    win_sparkle_init();
    
    qDebug() << "WinSparkleUpdater: Initialized successfully with feed URL:" << feedUrl;
#else
    qDebug() << "WinSparkleUpdater: Disabled in CI build";
#endif
    
    m_initialized = true;
}

void WinSparkleUpdater::checkForUpdates()
{
    qDebug() << "WinSparkleUpdater: Checking for updates (with UI)";
    
    if (!m_initialized) {
        qWarning() << "WinSparkleUpdater: Not initialized";
        emit updateCheckFailed("Updater not initialized");
        return;
    }
    
#ifndef CI_BUILD
    win_sparkle_check_update_with_ui();
#else
    qDebug() << "WinSparkleUpdater: Update check disabled in CI build";
#endif
}

void WinSparkleUpdater::checkForUpdatesInBackground()
{
    qDebug() << "WinSparkleUpdater: Checking for updates (background)";
    
    if (!m_initialized) {
        qWarning() << "WinSparkleUpdater: Not initialized";
        return;
    }
    
#ifndef CI_BUILD
    win_sparkle_check_update_without_ui();
#else
    qDebug() << "WinSparkleUpdater: Background update check disabled in CI build";
#endif
}

void WinSparkleUpdater::setAutomaticCheckInterval(int hours)
{
    if (!m_initialized) {
        return;
    }
    
#ifndef CI_BUILD
    int seconds = hours * 3600;
    win_sparkle_set_update_check_interval(seconds);
    
    qDebug() << "WinSparkleUpdater: Set check interval to" << hours << "hours";
#else
    qDebug() << "WinSparkleUpdater: Check interval setting disabled in CI build";
#endif
}

#endif 

