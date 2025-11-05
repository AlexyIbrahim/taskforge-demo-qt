#ifndef EVENT_MANAGER_H
#define EVENT_MANAGER_H

#include <QObject>
#include <QString>
#include <QMap>
#include <QList>
#include <QtQml/qqmlregistration.h>
#include "event_trigger.h"

class ScriptOrchestrator;
class ScriptModel;
class TimeListener;
class SystemListener;


class NetworkListener;

class EventManager : public QObject
{
    Q_OBJECT
    QML_SINGLETON
    
public:
    static EventManager& instance();
    
    
    void initialize(ScriptOrchestrator* orchestrator);
    void loadTriggersFromDatabase();
    
    
    void registerEventTrigger(const EventTrigger& trigger);
    void unregisterEventTrigger(const QString& scriptPath, const QString& triggerId);
    void updateEventTrigger(const EventTrigger& trigger);
    QList<EventTrigger> getTriggers(const QString& scriptPath) const;
    QList<EventTrigger> getTriggersOfType(const QString& type) const;
    QList<EventTrigger> getAllTriggers() const;
    Q_INVOKABLE int getActiveTriggerCount() const;
    
    
    Q_PROPERTY(QObject* networkListener READ networkListener CONSTANT)
    Q_INVOKABLE QObject* networkListener() const;
    
    
    void evaluateTrigger(const QString& triggerType, const QVariantMap& eventData = QVariantMap());
    void evaluateStartupTriggers();
    
    
    void setTriggerEnabled(const QString& triggerId, bool enabled);
    void enableAllTriggers();
    void disableAllTriggers();
    
signals:
    void triggerRegistered(const QString& triggerId);
    void triggerUnregistered(const QString& triggerId);
    void triggerFired(const QString& triggerId, const QString& scriptPath);
    void triggerError(const QString& triggerId, const QString& error);
    
private:
    explicit EventManager(QObject* parent = nullptr);
    ~EventManager() override;
    EventManager(const EventManager&) = delete;
    EventManager& operator=(const EventManager&) = delete;
    
    
    bool saveTriggerToDatabase(const EventTrigger& trigger);
    bool removeTriggerFromDatabase(const QString& triggerId);
    bool updateTriggerInDatabase(const EventTrigger& trigger);
    
    
    void executeScript(const QString& scriptPath, const EventTrigger& trigger);
    
    
    ScriptOrchestrator* m_orchestrator;
    QMap<QString, EventTrigger> m_triggers;  
    QMap<QString, QList<QString>> m_scriptTriggers;  
    
    
    TimeListener* m_timeListener;
    NetworkListener* m_networkListener;
    SystemListener* m_systemListener;
};

#endif 

