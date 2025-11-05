#ifndef APPIMAGE_UPDATER_H
#define APPIMAGE_UPDATER_H

#include <QObject>
#include <QString>
#include <QNetworkAccessManager>
#include <QNetworkReply>

#ifdef Q_OS_LINUX

class AppImageUpdater : public QObject
{
    Q_OBJECT
    
public:
    explicit AppImageUpdater(QObject *parent = nullptr);
    ~AppImageUpdater();
    
    void initialize();
    void checkForUpdates();
    void checkForUpdatesInBackground();
    void setAutomaticCheckInterval(int hours);
    
    bool isRunningFromAppImage() const;
    
signals:
    void updateAvailable(const QString& version, const QString& notes);
    void updateCheckComplete(bool updateAvailable);
    void updateCheckFailed(const QString& error);
    
private slots:
    void onReleaseInfoReceived();
    void onNetworkError(QNetworkReply::NetworkError error);
    
private:
    void fetchLatestRelease(bool showUI);
    QString getAppImagePath() const;
    void downloadAndInstallUpdate(const QString& downloadUrl);
    
    QNetworkAccessManager* m_networkManager;
    bool m_isAppImage;
    bool m_showUI;
    QString m_currentVersion;
};

#endif 

#endif 





