#ifndef AUTOSTART_MANAGER_H
#define AUTOSTART_MANAGER_H

#include <QObject>
#include <QString>

class AutostartManager : public QObject
{
    Q_OBJECT
    Q_PROPERTY(bool enabled READ isEnabled WRITE setEnabled NOTIFY enabledChanged)
    
public:
    explicit AutostartManager(QObject* parent = nullptr);
    ~AutostartManager() override;
    
    
    Q_INVOKABLE bool isEnabled() const;
    
    
    Q_INVOKABLE bool setEnabled(bool enabled);
    
    
    Q_INVOKABLE QString getAutostartPath() const;
    
signals:
    void enabledChanged(bool enabled);
    void error(const QString& message);
    
private:
    bool m_enabled;
    
    
    bool isEnabledMacOS() const;
    bool setEnabledMacOS(bool enabled);
    QString getAutostartPathMacOS() const;
    
    bool isEnabledWindows() const;
    bool setEnabledWindows(bool enabled);
    QString getAutostartPathWindows() const;
    
    bool isEnabledLinux() const;
    bool setEnabledLinux(bool enabled);
    QString getAutostartPathLinux() const;
    
    
    QString getAppExecutablePath() const;
    QString getAppName() const;
};

#endif 

