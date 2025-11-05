#include "taskforge_navigation.h"
#include "src/core/utils/logger.h"
#include <QFileInfo>

TaskForgeNavigation::TaskForgeNavigation(QQmlApplicationEngine& engine, QObject *parent)
    : BaseNavigation(engine, parent)
    , m_settingsWindow(nullptr)
{
}

void TaskForgeNavigation::navigateToScripts()
{
    navigateToView("ScriptsView");
}

void TaskForgeNavigation::navigateToSettings()
{
    openSettingsWindow();
}

void TaskForgeNavigation::navigateToAddScript()
{
    openAddScriptWindow();
}

void TaskForgeNavigation::navigateToScript(const QString& scriptId)
{
    openScriptWindow(scriptId);
}

void TaskForgeNavigation::openSettingsWindow()
{
    qLog() << "opening settings window from TaskForgeNavigation";
    
    
    if (m_settingsWindow) {
        qLog() << "settings window already open, bringing to front";
        bringSettingsWindowToFront();
        return;
    }
    
    QVariantMap properties;
    properties["title"] = "Settings";
    properties["width"] = 1200;
    properties["height"] = 800;
    
    
    QQmlComponent component(&m_engine, QUrl(getSettingsViewPath()));
    
    if (component.isError()) {
        qLog() << "error creating settings window component:";
        for (const auto &error : component.errors()) {
            qLog() << error.toString();
        }
        return;
    }
    
    m_settingsWindow = component.create();
    if (m_settingsWindow) {
        
        for (auto it = properties.constBegin(); it != properties.constEnd(); ++it) {
            m_settingsWindow->setProperty(it.key().toUtf8().constData(), it.value());
        }
        
        
        QMetaObject::invokeMethod(m_settingsWindow, "show");
        qLog() << "settings window created and shown successfully";
        
        
        connect(m_settingsWindow, &QObject::destroyed, this, [this]() {
            m_settingsWindow = nullptr;
        });
    } else {
        qLog() << "failed to create settings window object";
    }
}

void TaskForgeNavigation::openAddScriptWindow()
{
    qLog() << "opening add script window from TaskForgeNavigation";
    
    QVariantMap properties;
    properties["title"] = "Add Script";
    properties["width"] = 700;
    properties["height"] = 600;
    
    openWindow(getAddScriptViewPath(), properties);
}

void TaskForgeNavigation::openScriptWindow(const QString& scriptId)
{
    qLog() << "opening script window for ID:" << scriptId;
    
    QVariantMap properties;
    properties["title"] = "Script Details";
    properties["scriptId"] = scriptId;
    properties["width"] = 800;
    properties["height"] = 600;
    
    openWindow(getScriptViewPath(), properties);
}

void TaskForgeNavigation::openScriptOutputWindow(const QString& scriptId)
{
    qLog() << "opening script output window for ID:" << scriptId;
    
    QVariantMap properties;
    properties["title"] = "Script Output";
    properties["scriptId"] = scriptId;
    properties["width"] = 900;
    properties["height"] = 700;
    
    openWindow(getScriptOutputViewPath(), properties);
}

void TaskForgeNavigation::showScriptDetails(const QString& scriptId)
{
    qLog() << "showing script details for ID:" << scriptId;
    openScriptWindow(scriptId);
}

void TaskForgeNavigation::editScript(const QString& scriptId)
{
    qLog() << "opening script editor for ID:" << scriptId;
    
    QVariantMap properties;
    properties["title"] = "Edit Script";
    properties["scriptId"] = scriptId;
    properties["mode"] = "edit";
    properties["width"] = 900;
    properties["height"] = 700;
    
    openWindow(getAddScriptViewPath(), properties);
}

void TaskForgeNavigation::duplicateScript(const QString& scriptId)
{
    qLog() << "duplicating script for ID:" << scriptId;
    
    QVariantMap properties;
    properties["title"] = "Duplicate Script";
    properties["scriptId"] = scriptId;
    properties["mode"] = "duplicate";
    properties["width"] = 700;
    properties["height"] = 600;
    
    openWindow(getAddScriptViewPath(), properties);
}

QString TaskForgeNavigation::getScriptViewPath() const
{
    return "qrc:/TaskForge/ui/ScriptView.qml";
}

QString TaskForgeNavigation::getSettingsViewPath() const
{
    return "qrc:/TaskForge/ui/SettingsView.qml";
}

QString TaskForgeNavigation::getAddScriptViewPath() const
{
    return "qrc:/TaskForge/ui/add_script/AddScriptView.qml";
}

QString TaskForgeNavigation::getScriptOutputViewPath() const
{
    return "qrc:/TaskForge/ui/ScriptOutputView.qml";
}

bool TaskForgeNavigation::isSettingsWindowOpen() const
{
    return m_settingsWindow != nullptr;
}

void TaskForgeNavigation::bringSettingsWindowToFront()
{
    if (m_settingsWindow) {
        
        QMetaObject::invokeMethod(m_settingsWindow, "show");
        
        QMetaObject::invokeMethod(m_settingsWindow, "raise");
        QMetaObject::invokeMethod(m_settingsWindow, "requestActivate");
    }
}

