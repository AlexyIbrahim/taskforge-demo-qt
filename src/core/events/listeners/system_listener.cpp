#include "system_listener.h"
#include "src/core/events/event_manager.h"
#include "src/core/utils/logger.h"
#include <QVariantMap>
#include <QDateTime>

#ifdef Q_OS_MAC
#include <CoreFoundation/CoreFoundation.h>
#include <IOKit/IOKitLib.h>
#include <IOKit/IOMessage.h>
#include <IOKit/pwr_mgt/IOPMLib.h>
#include <IOKit/ps/IOPowerSources.h>
#include <IOKit/ps/IOPSKeys.h>
#endif

SystemListener::SystemListener(EventManager* eventManager, QObject* parent)
    : QObject(parent)
    , m_eventManager(eventManager)
    , m_isRunning(false)
#ifdef Q_OS_MAC
    , m_sleepObserver(nullptr)
    , m_wakeObserver(nullptr)
    , m_screenLockObserver(nullptr)
    , m_screenUnlockObserver(nullptr)
#endif
{
}

SystemListener::~SystemListener()
{
    stop();
}

void SystemListener::start()
{
    if (m_isRunning) {
        qWarning() << "SystemListener is already running";
        return;
    }
    
    setupPlatformListeners();
    m_isRunning = true;
    
    qLog("SystemListener") << "Started system event monitoring";
}

void SystemListener::stop()
{
    if (!m_isRunning) {
        return;
    }
    
    cleanupPlatformListeners();
    m_isRunning = false;
    
    qLog("SystemListener") << "Stopped system event monitoring";
}

void SystemListener::onSystemSleep()
{
    qLog("SystemListener") << "System going to sleep";
    
    QVariantMap eventData;
    eventData["timestamp"] = QDateTime::currentDateTime().toString(Qt::ISODate);
    eventData["event"] = "system_sleep";
    eventData["mode"] = "sleep";
    
    m_eventManager->evaluateTrigger("system", eventData);
    
    m_eventManager->evaluateTrigger("system_sleep", eventData);
}

void SystemListener::onSystemWake()
{
    qLog("SystemListener") << "System woke up";
    
    QVariantMap eventData;
    eventData["timestamp"] = QDateTime::currentDateTime().toString(Qt::ISODate);
    eventData["event"] = "system_wake";
    eventData["mode"] = "wake";
    
    m_eventManager->evaluateTrigger("system", eventData);
    
    m_eventManager->evaluateTrigger("system_wake", eventData);
}

void SystemListener::onBatteryStatusChanged()
{
    
    
    qLog("SystemListener") << "Battery status changed";
}

void SystemListener::onBatteryLow()
{
    qLog("SystemListener") << "Battery low";
    
    QVariantMap eventData;
    eventData["timestamp"] = QDateTime::currentDateTime().toString(Qt::ISODate);
    eventData["event"] = "battery_low";
    eventData["mode"] = "low";
    
    m_eventManager->evaluateTrigger("battery", eventData);
    
    m_eventManager->evaluateTrigger("battery_low", eventData);
}

void SystemListener::onBatteryCharging()
{
    qLog("SystemListener") << "Battery charging";
    
    QVariantMap eventData;
    eventData["timestamp"] = QDateTime::currentDateTime().toString(Qt::ISODate);
    eventData["event"] = "battery_charging";
    eventData["mode"] = "charging";
    
    m_eventManager->evaluateTrigger("battery", eventData);
    
    m_eventManager->evaluateTrigger("battery_charging", eventData);
}

void SystemListener::onBatteryDischarging()
{
    qLog("SystemListener") << "Battery discharging";
    
    QVariantMap eventData;
    eventData["timestamp"] = QDateTime::currentDateTime().toString(Qt::ISODate);
    eventData["event"] = "battery_discharging";
    
    m_eventManager->evaluateTrigger("battery_discharging", eventData);
}

void SystemListener::onScreenLock()
{
    qLog("SystemListener") << "Screen locked";
    
    QVariantMap eventData;
    eventData["timestamp"] = QDateTime::currentDateTime().toString(Qt::ISODate);
    eventData["event"] = "screen_lock";
    eventData["mode"] = "lock";
    
    m_eventManager->evaluateTrigger("screen", eventData);
    
    m_eventManager->evaluateTrigger("screen_lock", eventData);
}

void SystemListener::onScreenUnlock()
{
    qLog("SystemListener") << "Screen unlocked";
    
    QVariantMap eventData;
    eventData["timestamp"] = QDateTime::currentDateTime().toString(Qt::ISODate);
    eventData["event"] = "screen_unlock";
    eventData["mode"] = "unlock";
    
    m_eventManager->evaluateTrigger("screen", eventData);
    
    m_eventManager->evaluateTrigger("screen_unlock", eventData);
}

void SystemListener::onUserLogin()
{
    qLog("SystemListener") << "User logged in";
    
    QVariantMap eventData;
    eventData["timestamp"] = QDateTime::currentDateTime().toString(Qt::ISODate);
    eventData["event"] = "user_login";
    
    m_eventManager->evaluateTrigger("user_login", eventData);
}

void SystemListener::onUserLogout()
{
    qLog("SystemListener") << "User logging out";
    
    QVariantMap eventData;
    eventData["timestamp"] = QDateTime::currentDateTime().toString(Qt::ISODate);
    eventData["event"] = "user_logout";
    
    m_eventManager->evaluateTrigger("user_logout", eventData);
}

#ifdef Q_OS_MAC


static void sleepCallback(void* refcon, io_service_t service, natural_t messageType, void* messageArgument)
{
    Q_UNUSED(service);
    
    SystemListener* listener = static_cast<SystemListener*>(refcon);
    quintptr portValue = listener->property("_rootPort").value<quintptr>();
    io_connect_t port = static_cast<io_connect_t>(portValue);
    
    switch (messageType) {
        case kIOMessageCanSystemSleep:
            
            IOAllowPowerChange(port, reinterpret_cast<intptr_t>(messageArgument));
            break;
            
        case kIOMessageSystemWillSleep:
            listener->onSystemSleep();
            IOAllowPowerChange(port, reinterpret_cast<intptr_t>(messageArgument));
            break;
            
        case kIOMessageSystemHasPoweredOn:
            listener->onSystemWake();
            break;
            
        default:
            break;
    }
}

void SystemListener::setupPlatformListeners()
{
    qLog("SystemListener") << "Setting up macOS system event listeners";
    
    
    IONotificationPortRef notifyPortRef;
    io_object_t notifierObject;
    io_connect_t root_port;
    
    root_port = IORegisterForSystemPower(this, &notifyPortRef, sleepCallback, &notifierObject);
    
    if (root_port == 0) {
        qWarning() << "Failed to register for system power notifications";
    } else {
        
        setProperty("_rootPort", QVariant::fromValue<quintptr>(static_cast<quintptr>(root_port)));
        
        CFRunLoopAddSource(CFRunLoopGetCurrent(),
                          IONotificationPortGetRunLoopSource(notifyPortRef),
                          kCFRunLoopCommonModes);
        qLog("SystemListener") << "Registered for sleep/wake notifications";
    }
    
    
    qLog("SystemListener") << "Screen lock/unlock detection: Requires NSDistributedNotificationCenter (TODO)";
    qLog("SystemListener") << "Battery events: Requires IOPSNotificationCreateRunLoopSource (TODO)";
}

void SystemListener::cleanupPlatformListeners()
{
    qLog("SystemListener") << "Cleaning up macOS system event listeners";
    
}

#elif defined(Q_OS_WIN)

void SystemListener::setupPlatformListeners()
{
    qLog("SystemListener") << "Windows system event listeners not yet implemented";
    
    
    
}

void SystemListener::cleanupPlatformListeners()
{
    qLog("SystemListener") << "Cleaning up Windows system event listeners";
}

#elif defined(Q_OS_LINUX)

void SystemListener::setupPlatformListeners()
{
    qLog("SystemListener") << "Linux system event listeners not yet implemented";
    
    
    
}

void SystemListener::cleanupPlatformListeners()
{
    qLog("SystemListener") << "Cleaning up Linux system event listeners";
}

#else

void SystemListener::setupPlatformListeners()
{
    qWarning() << "System event listeners not supported on this platform";
}

void SystemListener::cleanupPlatformListeners()
{
}

#endif

