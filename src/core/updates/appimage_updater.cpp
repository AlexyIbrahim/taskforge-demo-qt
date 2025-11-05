#include "appimage_updater.h"

#ifdef Q_OS_LINUX

#include "src/core/app/version.h"
#include <QDebug>
#include <QProcess>
#include <QFile>
#include <QFileInfo>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QMessageBox>
#include <QCoreApplication>

AppImageUpdater::AppImageUpdater(QObject *parent)
    : QObject(parent)
    , m_networkManager(new QNetworkAccessManager(this))
    , m_isAppImage(false)
    , m_showUI(false)
    , m_currentVersion(APP_VERSION)
{
}

AppImageUpdater::~AppImageUpdater()
{
}

void AppImageUpdater::initialize()
{
    qDebug() << "AppImageUpdater: Initializing";
    
    m_isAppImage = isRunningFromAppImage();
    
    if (m_isAppImage) {
        qDebug() << "AppImageUpdater: Running from AppImage:" << getAppImagePath();
    } else {
        qDebug() << "AppImageUpdater: Not running from AppImage, updates disabled";
    }
}

bool AppImageUpdater::isRunningFromAppImage() const
{
    QString appImagePath = getAppImagePath();
    return !appImagePath.isEmpty() && QFile::exists(appImagePath);
}

QString AppImageUpdater::getAppImagePath() const
{
    return qEnvironmentVariable("APPIMAGE");
}

void AppImageUpdater::checkForUpdates()
{
    qDebug() << "AppImageUpdater: Checking for updates (with UI)";
    
    if (!m_isAppImage) {
        qWarning() << "AppImageUpdater: Not running from AppImage";
        emit updateCheckFailed("Not running from AppImage");
        return;
    }
    
    fetchLatestRelease(true);
}

void AppImageUpdater::checkForUpdatesInBackground()
{
    qDebug() << "AppImageUpdater: Checking for updates (background)";
    
    if (!m_isAppImage) {
        return;
    }
    
    fetchLatestRelease(false);
}

void AppImageUpdater::setAutomaticCheckInterval(int hours)
{
    qDebug() << "AppImageUpdater: Set check interval to" << hours << "hours";
    
}

void AppImageUpdater::fetchLatestRelease(bool showUI)
{
    m_showUI = showUI;
    
    QString url = QString(UPDATE_FEED_URL_LINUX);
    QNetworkRequest request(url);
    request.setHeader(QNetworkRequest::UserAgentHeader, "TaskForge/" + m_currentVersion);
    
    QNetworkReply* reply = m_networkManager->get(request);
    connect(reply, &QNetworkReply::finished, this, &AppImageUpdater::onReleaseInfoReceived);
    connect(reply, QOverload<QNetworkReply::NetworkError>::of(&QNetworkReply::errorOccurred), 
            this, &AppImageUpdater::onNetworkError);
    
    qDebug() << "AppImageUpdater: Fetching latest release from" << url;
}

void AppImageUpdater::onReleaseInfoReceived()
{
    QNetworkReply* reply = qobject_cast<QNetworkReply*>(sender());
    if (!reply) {
        return;
    }
    
    reply->deleteLater();
    
    if (reply->error() != QNetworkReply::NoError) {
        qWarning() << "AppImageUpdater: Network error:" << reply->errorString();
        emit updateCheckFailed(reply->errorString());
        return;
    }
    
    QByteArray data = reply->readAll();
    QJsonDocument doc = QJsonDocument::fromJson(data);
    
    if (!doc.isObject()) {
        qWarning() << "AppImageUpdater: Invalid JSON response";
        emit updateCheckFailed("Invalid response from server");
        return;
    }
    
    QJsonObject release = doc.object();
    QString latestVersion = release["tag_name"].toString().remove("v");
    QString releaseNotes = release["body"].toString();
    QString publishedAt = release["published_at"].toString();
    
    qDebug() << "AppImageUpdater: Latest version:" << latestVersion << "Current:" << m_currentVersion;
    
    
    if (latestVersion > m_currentVersion) {
        
        QJsonArray assets = release["assets"].toArray();
        QString appImageUrl;
        
        for (const QJsonValue& asset : assets) {
            QString name = asset.toObject()["name"].toString();
            if (name.endsWith(".AppImage")) {
                appImageUrl = asset.toObject()["browser_download_url"].toString();
                break;
            }
        }
        
        if (!appImageUrl.isEmpty()) {
            qDebug() << "AppImageUpdater: Update available:" << latestVersion;
            emit updateAvailable(latestVersion, releaseNotes);
            
            if (m_showUI) {
                
                QMessageBox msgBox;
                msgBox.setWindowTitle("Update Available");
                msgBox.setText(QString("A new version of TaskForge is available: %1").arg(latestVersion));
                msgBox.setInformativeText("Would you like to download and install it?");
                msgBox.setDetailedText(releaseNotes);
                msgBox.setStandardButtons(QMessageBox::Yes | QMessageBox::No);
                msgBox.setDefaultButton(QMessageBox::Yes);
                
                if (msgBox.exec() == QMessageBox::Yes) {
                    downloadAndInstallUpdate(appImageUrl);
                }
            }
            
            emit updateCheckComplete(true);
        } else {
            qWarning() << "AppImageUpdater: No AppImage asset found in release";
            emit updateCheckFailed("No AppImage found in release");
        }
    } else {
        qDebug() << "AppImageUpdater: Already up to date";
        
        if (m_showUI) {
            QMessageBox::information(nullptr, "No Updates", 
                "You are already running the latest version of TaskForge.");
        }
        
        emit updateCheckComplete(false);
    }
}

void AppImageUpdater::onNetworkError(QNetworkReply::NetworkError error)
{
    QNetworkReply* reply = qobject_cast<QNetworkReply*>(sender());
    if (reply) {
        qWarning() << "AppImageUpdater: Network error:" << error << reply->errorString();
        emit updateCheckFailed(reply->errorString());
    }
}

void AppImageUpdater::downloadAndInstallUpdate(const QString& downloadUrl)
{
    qDebug() << "AppImageUpdater: Downloading update from" << downloadUrl;
    
    
    QProcess process;
    process.start("appimageupdatetool", QStringList() << getAppImagePath());
    
    if (process.waitForStarted()) {
        qDebug() << "AppImageUpdater: Started appimageupdatetool";
        
        
        
        QMessageBox::information(nullptr, "Update", 
            "The update is being downloaded. The application will restart after the update is complete.");
        
        QCoreApplication::quit();
    } else {
        qWarning() << "AppImageUpdater: appimageupdatetool not found, opening download URL";
        
        
        QProcess::startDetached("xdg-open", QStringList() << downloadUrl);
        
        QMessageBox::information(nullptr, "Update", 
            "Please download the new version from your browser and replace the current AppImage.");
    }
}

#endif 





