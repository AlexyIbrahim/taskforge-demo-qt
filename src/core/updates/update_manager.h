#ifndef UPDATE_MANAGER_H
#define UPDATE_MANAGER_H

#include <QObject>
#include <QString>
#include <QTimer>

class UpdateManager : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QString currentVersion READ currentVersion CONSTANT)
    Q_PROPERTY(bool autoCheckEnabled READ autoCheckEnabled WRITE setAutoCheckEnabled NOTIFY autoCheckEnabledChanged)
    Q_PROPERTY(int checkInterval READ checkInterval WRITE setCheckInterval NOTIFY checkIntervalChanged)
    Q_PROPERTY(bool isChecking READ isChecking NOTIFY isCheckingChanged)
    Q_PROPERTY(QString latestVersion READ latestVersion NOTIFY latestVersionChanged)
    
public:
    explicit UpdateManager(QObject *parent = nullptr);
    ~UpdateManager();
    
    
    QString currentVersion() const;
    bool autoCheckEnabled() const;
    int checkInterval() const;  
    bool isChecking() const;
    QString latestVersion() const;
    
    
    void setAutoCheckEnabled(bool enabled);
    void setCheckInterval(int hours);
    
    
    void initialize();
    
    Q_INVOKABLE void checkForUpdates();
    Q_INVOKABLE void checkForUpdatesInBackground();
    Q_INVOKABLE QString getUpdateCheckIntervalText() const;
    
signals:
    void autoCheckEnabledChanged();
    void checkIntervalChanged();
    void isCheckingChanged();
    void latestVersionChanged();
    void updateAvailable(const QString& version, const QString& notes);
    void updateCheckComplete(bool updateAvailable);
    void updateCheckFailed(const QString& error);
    
private slots:
    void performScheduledCheck();
    
private:
    void loadSettings();
    void saveSettings();
    void startScheduledChecks();
    void stopScheduledChecks();
    
    bool m_autoCheckEnabled;
    int m_checkInterval;  
    bool m_isChecking;
    QString m_latestVersion;
    QTimer* m_checkTimer;
    
    
    void* m_platformUpdater;  
};

#endif 





