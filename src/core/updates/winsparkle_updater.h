#ifndef WINSPARKLE_UPDATER_H
#define WINSPARKLE_UPDATER_H

#include <QObject>
#include <QString>

#ifdef Q_OS_WIN

class WinSparkleUpdater : public QObject
{
    Q_OBJECT
    
public:
    explicit WinSparkleUpdater(QObject *parent = nullptr);
    ~WinSparkleUpdater();
    
    void initialize();
    void checkForUpdates();
    void checkForUpdatesInBackground();
    void setAutomaticCheckInterval(int hours);
    
signals:
    void updateAvailable(const QString& version, const QString& notes);
    void updateCheckComplete(bool updateAvailable);
    void updateCheckFailed(const QString& error);
    
private:
    bool m_initialized;
};

#endif 

#endif 





