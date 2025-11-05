#include "event_manager.h"
#include "src/core/execution/script_orchestrator.h"
#include "src/models/script_model.h"
#include "src/core/utils/logger.h"
#include "src/core/utils.h"
#include "src/core/database/storage_service.h"
#include "src/core/events/listeners/time_listener.h"
#include "src/core/events/listeners/network_listener.h"
#include "src/core/events/listeners/system_listener.h"
#include <QSqlQuery>
#include <QSqlError>
#include <QJsonDocument>
#include <QJsonArray>
#include <QJsonObject>
#include <QTimer>
#include <QUuid>

QObject* EventManager::networkListener() const
{
    return m_networkListener;
}

EventManager& EventManager::instance()
{
    static EventManager instance;
    return instance;
}

EventManager::EventManager(QObject* parent)
    : QObject(parent)
    , m_orchestrator(nullptr)
    , m_timeListener(nullptr)
    , m_networkListener(nullptr)
    , m_systemListener(nullptr)
{
}

EventManager::~EventManager()
{
    if (m_timeListener) {
        m_timeListener->stop();
        delete m_timeListener;
    }
    if (m_networkListener) {
        m_networkListener->stop();
        delete m_networkListener;
    }
    if (m_systemListener) {
        m_systemListener->stop();
        delete m_systemListener;
    }
}

void EventManager::initialize(ScriptOrchestrator* orchestrator)
{
    qLog("EventManager") << "=== INITIALIZE CALLED ===";
    m_orchestrator = orchestrator;
    
    qLog("EventManager") << "About to load triggers from database...";
    loadTriggersFromDatabase();
    qLog("EventManager") << "After loadTriggersFromDatabase(), m_triggers.size() =" << m_triggers.size();
    
    
    qLog("EventManager") << "Creating TimeListener...";
    m_timeListener = new TimeListener(this, this);
    m_timeListener->start();
    
    qLog("EventManager") << "Creating NetworkListener...";
    m_networkListener = new NetworkListener(this, this);
    m_networkListener->start();
    
    qLog("EventManager") << "Creating SystemListener...";
    m_systemListener = new SystemListener(this, this);
    m_systemListener->start();
    
    qLog("EventManager") << "=== INITIALIZATION COMPLETE ===";
    qLog("EventManager") << "Total triggers loaded:" << m_triggers.size();
    qLog("EventManager") << "Time listener started";
    qLog("EventManager") << "Network listener started";
    qLog("EventManager") << "System listener started";
    
    
    QTimer::singleShot(1000, this, [this]() {
        evaluateStartupTriggers();
    });
}

void EventManager::loadTriggersFromDatabase()
{
    m_triggers.clear();
    m_scriptTriggers.clear();
    
    qLog("EventManager") << "Loading triggers from database...";
    
    try {
        QSqlQuery query;
        query.prepare("SELECT path, event_triggers FROM scripts WHERE event_triggers IS NOT NULL AND event_triggers != ''");
        
        if (!query.exec()) {
            qWarning() << "Failed to load triggers from database:" << query.lastError().text();
            return;
        }
        
        int scriptCount = 0;
        int triggerCount = 0;
        
        while (query.next()) {
            QString scriptPath = query.value("path").toString();
            QString triggersJson = query.value("event_triggers").toString();
            
            scriptCount++;
            qLog("EventManager") << "Script" << scriptPath << "has triggers:" << triggersJson;
            
            
            QJsonDocument doc = QJsonDocument::fromJson(triggersJson.toUtf8());
            if (!doc.isArray()) {
                qWarning() << "Invalid triggers JSON for script:" << scriptPath;
                continue;
            }
            
            QJsonArray triggersArray = doc.array();
            for (const QJsonValue& triggerValue : triggersArray) {
                if (!triggerValue.isObject()) continue;
                
                QJsonObject triggerObj = triggerValue.toObject();
                
                EventTrigger trigger;
                QString triggerId = QUuid::createUuid().toString();
                trigger.setId(triggerId);
                trigger.setScriptPath(scriptPath);
                
                QString oldTriggerType = triggerObj["trigger_type"].toString();
                QJsonObject configObj = triggerObj["config"].toObject();
                
                
                QString newTriggerType = oldTriggerType;
                if (oldTriggerType == "network_connect" || oldTriggerType == "network_disconnect") {
                    newTriggerType = "network";
                    if (!configObj.contains("mode")) {
                        configObj["mode"] = (oldTriggerType == "network_connect") ? "connect" : "disconnect";
                    }
                } else if (oldTriggerType == "system_sleep" || oldTriggerType == "system_wake") {
                    newTriggerType = "system";
                    if (!configObj.contains("mode")) {
                        configObj["mode"] = (oldTriggerType == "system_sleep") ? "sleep" : "wake";
                    }
                } else if (oldTriggerType == "battery_low" || oldTriggerType == "battery_charging") {
                    newTriggerType = "battery";
                    if (!configObj.contains("mode")) {
                        configObj["mode"] = (oldTriggerType == "battery_low") ? "low" : "charging";
                    }
                } else if (oldTriggerType == "screen_lock" || oldTriggerType == "screen_unlock") {
                    newTriggerType = "screen";
                    if (!configObj.contains("mode")) {
                        configObj["mode"] = (oldTriggerType == "screen_lock") ? "lock" : "unlock";
                    }
                }
                
                trigger.setType(newTriggerType);
                trigger.setEnabled(triggerObj["enabled"].toBool());
                
                
                QJsonDocument configDoc(configObj);
                trigger.setConfigFromJsonString(QString::fromUtf8(configDoc.toJson(QJsonDocument::Compact)));
                
                qLog("EventManager") << "  - Trigger" << triggerId << "type:" << trigger.type() 
                                     << "enabled:" << trigger.enabled() << "config:" << trigger.configToJsonString();
                
                if (trigger.isValid() && trigger.enabled()) {
                    m_triggers[trigger.id()] = trigger;
                    m_scriptTriggers[trigger.scriptPath()].append(trigger.id());
                    triggerCount++;
                    qLog("EventManager") << "    ✓ Registered trigger:" << trigger.type();
                } else {
                    qLog("EventManager") << "    ✗ Skipped (invalid or disabled)";
                }
            }
        }
        
        qLog("EventManager") << "Loaded" << triggerCount << "enabled triggers from" << scriptCount << "scripts";
    } catch (const std::exception& e) {
        qWarning() << "Error loading triggers from database:" << e.what();
    }
}

void EventManager::registerEventTrigger(const EventTrigger& trigger)
{
    if (!trigger.isValid()) {
        qWarning() << "Cannot register invalid trigger";
        return;
    }
    
    
    if (!saveTriggerToDatabase(trigger)) {
        emit triggerError(trigger.id(), "Failed to save trigger to database");
        return;
    }
    
    
    m_triggers[trigger.id()] = trigger;
    m_scriptTriggers[trigger.scriptPath()].append(trigger.id());
    
    qLog("EventManager") << "Registered trigger:" << trigger.id() << "for script:" << trigger.scriptPath();
    emit triggerRegistered(trigger.id());
}

void EventManager::unregisterEventTrigger(const QString& scriptPath, const QString& triggerId)
{
    if (!m_triggers.contains(triggerId)) {
        qWarning() << "Trigger not found:" << triggerId;
        return;
    }
    
    
    if (!removeTriggerFromDatabase(triggerId)) {
        emit triggerError(triggerId, "Failed to remove trigger from database");
        return;
    }
    
    
    m_triggers.remove(triggerId);
    m_scriptTriggers[scriptPath].removeAll(triggerId);
    
    qLog("EventManager") << "Unregistered trigger:" << triggerId;
    emit triggerUnregistered(triggerId);
}

void EventManager::updateEventTrigger(const EventTrigger& trigger)
{
    if (!trigger.isValid() || !m_triggers.contains(trigger.id())) {
        qWarning() << "Cannot update invalid or non-existent trigger:" << trigger.id();
        return;
    }
    
    
    if (!updateTriggerInDatabase(trigger)) {
        emit triggerError(trigger.id(), "Failed to update trigger in database");
        return;
    }
    
    
    m_triggers[trigger.id()] = trigger;
    
    qLog("EventManager") << "Updated trigger:" << trigger.id();
}

QList<EventTrigger> EventManager::getTriggers(const QString& scriptPath) const
{
    QList<EventTrigger> result;
    
    if (m_scriptTriggers.contains(scriptPath)) {
        for (const QString& triggerId : m_scriptTriggers[scriptPath]) {
            if (m_triggers.contains(triggerId)) {
                result.append(m_triggers[triggerId]);
            }
        }
    }
    
    return result;
}

QList<EventTrigger> EventManager::getTriggersOfType(const QString& type) const
{
    QList<EventTrigger> result;
    
    for (const EventTrigger& trigger : m_triggers.values()) {
        if (trigger.type() == type) {
            result.append(trigger);
        }
    }
    
    return result;
}

QList<EventTrigger> EventManager::getAllTriggers() const
{
    return m_triggers.values();
}

int EventManager::getActiveTriggerCount() const
{
    int count = 0;
    for (const EventTrigger& trigger : m_triggers.values()) {
        if (trigger.enabled()) {
            count++;
        }
    }
    return count;
}

void EventManager::evaluateTrigger(const QString& triggerType, const QVariantMap& eventData)
{
    qLog("EventManager") << "Evaluating triggers for event type:" << triggerType;
    
    QList<EventTrigger> matchingTriggers = getTriggersOfType(triggerType);
    
    for (const EventTrigger& trigger : matchingTriggers) {
        if (!trigger.enabled()) {
            continue;
        }
        
        
        bool shouldFire = true;
        QVariantMap config = trigger.config();
        
        
        if (triggerType == "network") {
            
            QString triggerMode = config.value("mode").toString();
            QString eventMode = eventData.value("mode").toString();
            if (!triggerMode.isEmpty() && !eventMode.isEmpty()) {
                shouldFire = (triggerMode == eventMode);
            }
            
            
            if (shouldFire) {
                QString filterSsid = config.value("ssid").toString();
                if (!filterSsid.isEmpty()) {
                    QString eventSsid = eventData.value("ssid").toString();
                    shouldFire = (filterSsid == eventSsid);
                }
            }
        } else if (triggerType == "system") {
            
            QString triggerMode = config.value("mode").toString();
            QString eventMode = eventData.value("mode").toString();
            if (!triggerMode.isEmpty() && !eventMode.isEmpty()) {
                shouldFire = (triggerMode == eventMode);
            }
        } else if (triggerType == "battery") {
            
            QString triggerMode = config.value("mode").toString();
            QString eventMode = eventData.value("mode").toString();
            if (!triggerMode.isEmpty() && !eventMode.isEmpty()) {
                shouldFire = (triggerMode == eventMode);
            }
        } else if (triggerType == "screen") {
            
            QString triggerMode = config.value("mode").toString();
            QString eventMode = eventData.value("mode").toString();
            if (!triggerMode.isEmpty() && !eventMode.isEmpty()) {
                shouldFire = (triggerMode == eventMode);
            }
        }
        
        else if (triggerType == "wifi_connect" || triggerType == "wifi_disconnect" || 
                 triggerType == "network_connect" || triggerType == "network_disconnect") {
            QString filterSsid = config.value("ssid").toString();
            if (!filterSsid.isEmpty()) {
                QString eventSsid = eventData.value("ssid").toString();
                shouldFire = (filterSsid == eventSsid);
            }
        }
        
        if (shouldFire) {
            qLog("EventManager") << "Firing trigger:" << trigger.id() << "for script:" << trigger.scriptPath();
            emit triggerFired(trigger.id(), trigger.scriptPath());
            executeScript(trigger.scriptPath(), trigger);
        }
    }
}

void EventManager::evaluateStartupTriggers()
{
    qLog("EventManager") << "Evaluating startup triggers";
    
    QList<EventTrigger> startupTriggers = getTriggersOfType("startup");
    
    if (startupTriggers.isEmpty()) {
        qLog("EventManager") << "No startup triggers found";
        return;
    }
    
    qLog("EventManager") << "Found" << startupTriggers.size() << "startup trigger(s)";
    
    
    QVariantMap eventData;
    eventData["timestamp"] = QDateTime::currentDateTime().toString(Qt::ISODate);
    eventData["event"] = "app_startup";
    
    
    evaluateTrigger("startup", eventData);
}

void EventManager::setTriggerEnabled(const QString& triggerId, bool enabled)
{
    if (!m_triggers.contains(triggerId)) {
        qWarning() << "Trigger not found:" << triggerId;
        return;
    }
    
    EventTrigger trigger = m_triggers[triggerId];
    trigger.setEnabled(enabled);
    updateEventTrigger(trigger);
}

void EventManager::enableAllTriggers()
{
    for (auto it = m_triggers.begin(); it != m_triggers.end(); ++it) {
        EventTrigger trigger = it.value();
        trigger.setEnabled(true);
        updateEventTrigger(trigger);
    }
}

void EventManager::disableAllTriggers()
{
    for (auto it = m_triggers.begin(); it != m_triggers.end(); ++it) {
        EventTrigger trigger = it.value();
        trigger.setEnabled(false);
        updateEventTrigger(trigger);
    }
}

bool EventManager::saveTriggerToDatabase(const EventTrigger& trigger)
{
    try {
        QSqlQuery query;
        query.prepare("INSERT INTO event_triggers (id, script_path, trigger_type, enabled, config) "
                     "VALUES (:id, :script_path, :trigger_type, :enabled, :config)");
        query.bindValue(":id", trigger.id());
        query.bindValue(":script_path", trigger.scriptPath());
        query.bindValue(":trigger_type", trigger.type());
        query.bindValue(":enabled", trigger.enabled() ? 1 : 0);
        query.bindValue(":config", trigger.configToJsonString());
        
        if (!query.exec()) {
            qWarning() << "Failed to save trigger to database:" << query.lastError().text();
            return false;
        }
        
        return true;
    } catch (const std::exception& e) {
        qWarning() << "Error saving trigger to database:" << e.what();
        return false;
    }
}

bool EventManager::removeTriggerFromDatabase(const QString& triggerId)
{
    try {
        QSqlQuery query;
        query.prepare("DELETE FROM event_triggers WHERE id = :id");
        query.bindValue(":id", triggerId);
        
        if (!query.exec()) {
            qWarning() << "Failed to remove trigger from database:" << query.lastError().text();
            return false;
        }
        
        return true;
    } catch (const std::exception& e) {
        qWarning() << "Error removing trigger from database:" << e.what();
        return false;
    }
}

bool EventManager::updateTriggerInDatabase(const EventTrigger& trigger)
{
    try {
        QSqlQuery query;
        query.prepare("UPDATE event_triggers SET script_path = :script_path, trigger_type = :trigger_type, "
                     "enabled = :enabled, config = :config WHERE id = :id");
        query.bindValue(":id", trigger.id());
        query.bindValue(":script_path", trigger.scriptPath());
        query.bindValue(":trigger_type", trigger.type());
        query.bindValue(":enabled", trigger.enabled() ? 1 : 0);
        query.bindValue(":config", trigger.configToJsonString());
        
        if (!query.exec()) {
            qWarning() << "Failed to update trigger in database:" << query.lastError().text();
            return false;
        }
        
        return true;
    } catch (const std::exception& e) {
        qWarning() << "Error updating trigger in database:" << e.what();
        return false;
    }
}

void EventManager::executeScript(const QString& scriptPath, const EventTrigger& trigger)
{
    if (!m_orchestrator) {
        qWarning() << "Orchestrator not initialized";
        emit triggerError(trigger.id(), "Orchestrator not initialized");
        return;
    }
    
    
    try {
        StorageService& storageService = Utils::getStorageService();
        ScriptModel* scriptModel = new ScriptModel();
        
        
        QSqlQuery query;
        query.prepare("SELECT * FROM scripts WHERE path = :path");
        query.bindValue(":path", scriptPath);
        
        if (!query.exec() || !query.next()) {
            qWarning() << "Script not found:" << scriptPath;
            emit triggerError(trigger.id(), "Script not found: " + scriptPath);
            delete scriptModel;
            return;
        }
        
        
        scriptModel->path = query.value("path").toString();
        scriptModel->alias = query.value("alias").toString();
        scriptModel->language = query.value("language").toString();
        scriptModel->launchCommand = query.value("launch_command").toString();
        scriptModel->launchMode = query.value("launch_mode").toString();
        scriptModel->scriptType = query.value("script_type").toString();
        scriptModel->scriptContent = query.value("script_content").toString();
        scriptModel->interpreterPath = query.value("interpreter_path").toString();
        scriptModel->interpreterVersion = query.value("interpreter_version").toString();
        scriptModel->parameters = query.value("parameters").toString();
        scriptModel->parameterStyle = query.value("parameter_style").toString();
        scriptModel->originalFilePath = query.value("original_file_path").toString();
        scriptModel->scriptEntryMode = query.value("script_entry_mode").toString();
        
        
        bool hasParameters = scriptModel->hasParameters();
        
        if (hasParameters) {
            
            
            qLog("EventManager") << "Script has parameters, executing with defaults";
        }
        
        
        m_orchestrator->startScript(scriptModel, true);
        
    } catch (const std::exception& e) {
        qWarning() << "Error executing script from trigger:" << e.what();
        emit triggerError(trigger.id(), QString("Error executing script: %1").arg(e.what()));
    }
}

