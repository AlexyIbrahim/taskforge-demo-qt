#ifndef VERSION_H
#define VERSION_H

#include <QString>


#define APP_VERSION_MAJOR 0
#define APP_VERSION_MINOR 0
#define APP_VERSION_PATCH 78
#define APP_VERSION "0.0.78"


#ifndef BUILD_NUMBER
#define BUILD_NUMBER "local"
#endif


#define UPDATE_FEED_URL_MACOS "https://gitlab.com/reddeer-tech/taskforge/-/releases/permalink/latest/downloads/appcast-macos.xml"
#define UPDATE_FEED_URL_WINDOWS "https://gitlab.com/reddeer-tech/taskforge/-/releases/permalink/latest/downloads/appcast-windows.xml"
#define UPDATE_FEED_URL_LINUX "https://gitlab.com/api/v4/projects/reddeer-tech%2Ftaskforge/releases/permalink/latest"


#define GITLAB_REPO_OWNER "reddeer-tech"
#define GITLAB_REPO_NAME "taskforge"
#define GITLAB_REPO_URL "https://gitlab.com/reddeer-tech/taskforge"
#define GITLAB_RELEASES_URL "https://gitlab.com/reddeer-tech/taskforge/-/releases"

namespace AppVersion {
    inline QString getVersionString() {
        return QString(APP_VERSION);
    }
    
    inline QString getFullVersionString() {
        return QString("%1.%2.%3").arg(APP_VERSION_MAJOR).arg(APP_VERSION_MINOR).arg(APP_VERSION_PATCH);
    }
    
    inline QString getBuildString() {
        return QString(BUILD_NUMBER);
    }
    
    inline QString getUpdateFeedUrl() {
#ifdef Q_OS_MACOS
        return QString(UPDATE_FEED_URL_MACOS);
#elif defined(Q_OS_WIN)
        return QString(UPDATE_FEED_URL_WINDOWS);
#elif defined(Q_OS_LINUX)
        return QString(UPDATE_FEED_URL_LINUX);
#else
        return QString();
#endif
    }
}

#endif 

