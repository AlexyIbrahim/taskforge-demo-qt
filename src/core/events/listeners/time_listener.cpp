#include "time_listener.h"
#include "src/core/events/event_manager.h"
#include "src/core/events/event_trigger.h"
#include "src/core/utils/logger.h"

TimeListener::TimeListener(EventManager* eventManager, QObject* parent)
    : QObject(parent)
    , m_eventManager(eventManager)
    , m_checkTimer(new QTimer(this))
{
    
    m_checkTimer->setInterval(1000);
    connect(m_checkTimer, &QTimer::timeout, this, &TimeListener::checkTimeTriggers);
}

TimeListener::~TimeListener()
{
    stop();
}

void TimeListener::start()
{
    if (!m_checkTimer->isActive()) {
        m_checkTimer->start();
        qLog("TimeListener") << "Started time-based trigger monitoring";
    }
}

void TimeListener::stop()
{
    if (m_checkTimer->isActive()) {
        m_checkTimer->stop();
        qLog("TimeListener") << "Stopped time-based trigger monitoring";
    }
}

void TimeListener::checkTimeTriggers()
{
    if (!m_eventManager) {
        return;
    }
    
    QDateTime now = QDateTime::currentDateTime();
    
    
    QList<EventTrigger> timeTriggers = m_eventManager->getTriggersOfType("time_interval");
    
    for (const EventTrigger& trigger : timeTriggers) {
        if (!trigger.enabled()) {
            continue;
        }
        
        QVariantMap config = trigger.config();
        QString intervalType = config.value("interval_type").toString(); 
        int intervalValue = config.value("interval_value", 1).toInt();
        
        if (shouldExecuteTrigger(trigger.id(), intervalType, intervalValue, now)) {
            qLog("TimeListener") << "Time trigger fired:" << trigger.id() << "for script:" << trigger.scriptPath();
            
            
            QVariantMap eventData;
            eventData["interval_type"] = intervalType;
            eventData["interval_value"] = intervalValue;
            eventData["timestamp"] = now.toString(Qt::ISODate);
            
            
            m_eventManager->evaluateTrigger("time_interval", eventData);
            
            
            updateLastExecutionTime(trigger.id(), now);
        }
    }
}

bool TimeListener::shouldExecuteTrigger(const QString& triggerId, const QString& intervalType, int intervalValue, const QDateTime& now)
{
    
    if (!m_lastExecutionTimes.contains(triggerId)) {
        
        m_lastExecutionTimes[triggerId] = now;
        qLog("TimeListener") << "Initialized trigger" << triggerId << "- will fire in" << intervalValue << intervalType;
        return false;
    }
    
    QDateTime lastExecution = m_lastExecutionTimes[triggerId];
    qint64 secondsSinceLastExecution = lastExecution.secsTo(now);
    
    if (intervalType == "second") {
        return secondsSinceLastExecution >= intervalValue;
    }
    else if (intervalType == "minute") {
        return secondsSinceLastExecution >= (intervalValue * 60);
    }
    else if (intervalType == "hour") {
        return secondsSinceLastExecution >= (intervalValue * 3600);
    }
    else if (intervalType == "day") {
        return secondsSinceLastExecution >= (intervalValue * 86400);
    }
    else if (intervalType == "week") {
        return secondsSinceLastExecution >= (intervalValue * 604800);
    }
    else if (intervalType == "month") {
        
        return secondsSinceLastExecution >= (intervalValue * 2592000);
    }
    
    return false;
}

void TimeListener::updateLastExecutionTime(const QString& triggerId, const QDateTime& time)
{
    m_lastExecutionTimes[triggerId] = time;
}

