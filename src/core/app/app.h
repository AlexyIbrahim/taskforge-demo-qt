#ifndef APP_H
#define APP_H

#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include "src/constants.h"
#include "src/core/config/config.h"
#include "src/project_specific/navigation/taskforge_navigation.h"
#include "src/core/utils/tfutils.h"
#include "src/core/database/storage_service.h"
#include "src/core/storage/script_storage_manager.h"
#include "src/core/updates/update_manager.h"
#include "src/core/execution/script_orchestrator.h"
#include "src/core/system/autostart_manager.h"
#include "src/core/system/memory_monitor.h"
#include "src/core/ui/system_tray_manager.h"
#include "src/playground.h"
#include "src/script_view_data_model.h"


class App
{
public:
    static App& getInstance();
    static void initialize(QGuiApplication& app, QQmlApplicationEngine& engine);

    App(App const&) = delete;
    void operator=(App const&)  = delete;

    QGuiApplication& app;
    QQmlApplicationEngine& engine;

    StorageService storageService;
    Config config;
    TaskForgeNavigation navigation;
    ScriptStorageManager scriptStorageManager;
    ScriptOrchestrator scriptOrchestrator;
    UpdateManager updateManager;
    AutostartManager autostartManager;
    MemoryMonitor memoryMonitor;
    SystemTrayManager systemTrayManager;

    void setup();
    void initializeDB();
    void migrateDB();
    void cleanup();
    StorageService& getStorageService() { return storageService; }
    
    Q_INVOKABLE QString getBuildType() const {
        #ifdef BUILD_TYPE
            return QString(BUILD_TYPE);
        #else
            return QString("Unknown");
        #endif
    }
private:
    App(QGuiApplication& app, QQmlApplicationEngine& engine);
    ~App();

    static App *instance;

    void setupDB();
    void setupMenu();
    void migrateDatabaseIfNeeded();

    Playground playground;
    Utils utils;
    TFUtils tfUtils;
    ScriptViewDataModel scriptViewDataModel;
    Constants constants;
};

#endif 
