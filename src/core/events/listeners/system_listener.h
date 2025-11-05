#ifndef SYSTEM_LISTENER_H
#define SYSTEM_LISTENER_H

#include <QObject>

class EventManager;

class SystemListener : public QObject
{
    Q_OBJECT
    
public:
    explicit SystemListener(EventManager* eventManager, QObject* parent = nullptr);
    ~SystemListener() override;
    
    void start();
    void stop();
    bool isRunning() const { return m_isRunning; }
    
    
    void onSystemSleep();
    void onSystemWake();
    void onBatteryStatusChanged();
    
private:
    void setupPlatformListeners();
    void cleanupPlatformListeners();
    void onBatteryLow();
    void onBatteryCharging();
    void onBatteryDischarging();
    void onScreenLock();
    void onScreenUnlock();
    void onUserLogin();
    void onUserLogout();
    
    EventManager* m_eventManager;
    bool m_isRunning;
    
#ifdef Q_OS_MAC
    void* m_sleepObserver;
    void* m_wakeObserver;
    void* m_screenLockObserver;
    void* m_screenUnlockObserver;
#endif

#ifdef Q_OS_WIN
    
#endif

#ifdef Q_OS_LINUX
    
#endif
};

#endif 

