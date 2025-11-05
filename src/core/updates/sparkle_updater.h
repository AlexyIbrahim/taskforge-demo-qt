#ifndef SPARKLE_UPDATER_H
#define SPARKLE_UPDATER_H

#include <QObject>
#include <QString>

#ifdef Q_OS_MACOS

class SparkleUpdater : public QObject
{
    Q_OBJECT
    
public:
    explicit SparkleUpdater(QObject *parent = nullptr);
    ~SparkleUpdater();
    
    void initialize();
    void checkForUpdates();
    void checkForUpdatesInBackground();
    void setAutomaticCheckInterval(int hours);
    
signals:
    void updateAvailable(const QString& version, const QString& notes);
    void updateCheckComplete(bool updateAvailable);
    void updateCheckFailed(const QString& error);
    
private:
    void* m_updater;  
    void* m_updaterDelegate;  
};

#endif 

#endif 





