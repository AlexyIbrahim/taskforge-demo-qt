#include "app.h"
#include "main_helper.h"
#include "src/core/utils.h"
#include "src/core/database/storage_service.h"
#include "src/core/config/settings_service.h"
#include "src/core/ui/theme_manager.h"
#include "src/helpers/terminal_widget.h"
#include "src/core/events/event_manager.h"
#include "src/models/section_model.h"
#include "src/core/sections/section_service.h"
#include <QDebug>
#include <QSqlDatabase>
#include <QSqlQuery>
#include <QSqlError>
#include "src/playground.h"
#include "src/core/utils/logger.h"
#include <QQmlEngine>
#include <QJSEngine>
#include <QDateTime>

App* App::instance = nullptr;

App::App(QGuiApplication& app, QQmlApplicationEngine& engine) 
    : app(app)
    , engine(engine)
    , storageService("db")
    , config()
    , navigation(engine)
    , systemTrayManager(&app, &engine)
{
    setup();
}

App::~App() {
    delete instance;
}

App& App::getInstance() {
    if(!instance)
        throw std::logic_error("The instance is not initialized");
    return *instance;
}

void App::initialize(QGuiApplication& app, QQmlApplicationEngine& engine) {

    if(instance)
        throw std::logic_error("The instance is already initialized");
    instance = new App(app, engine);
}

void App::setup() {
    QCoreApplication::setOrganizationName("AI");
    QCoreApplication::setApplicationName("TaskForge");
    
    
    migrateDatabaseIfNeeded();

    
    
    MainHelper::registerClassTypes<TerminalWidget>("TaskForge", 1, 0, "TerminalWidget");

    
    MainHelper::addImports(engine);
    
    
    
    qmlRegisterSingletonType<ThemeManager>("TaskForge", 1, 0, "ThemeManager", ThemeManager::create);

    
    
    MainHelper::registerClass<Playground>(&playground, "playground");
    MainHelper::registerClass<Utils>(&utils, "utils");
    MainHelper::registerClass<TFUtils>(engine, &tfUtils, "tfUtils");
    MainHelper::registerClass<ScriptViewDataModel>(&scriptViewDataModel, "scriptViewDataModel");
    MainHelper::registerClass<Constants>(&constants, "constants");
    MainHelper::registerClass<Config>(&config, "config");
    MainHelper::registerClass<TaskForgeNavigation>(&navigation, "navigation");
    MainHelper::registerClass<ScriptStorageManager>(&scriptStorageManager, "scriptStorageManager");
    MainHelper::registerClass<ScriptOrchestrator>(&scriptOrchestrator, "scriptOrchestrator");
    MainHelper::registerClass<UpdateManager>(&updateManager, "updateManager");
    MainHelper::registerClass<AutostartManager>(&autostartManager, "autostartManager");
    MainHelper::registerClass<MemoryMonitor>(&memoryMonitor, "memoryMonitor");
    MainHelper::registerClass<SystemTrayManager>(&systemTrayManager, "systemTrayManager");

    
    

    
    QObject::connect(&app, &QGuiApplication::aboutToQuit, [this]() {
        cleanup();
    });

    
    qLog("App") << "=== STARTING APP SETUP ===";
    setupDB();
    qLog("App") << "Database setup complete";
    
    
    qLog("App") << "About to initialize EventManager...";
    EventManager::instance().initialize(&scriptOrchestrator);
    qLog("App") << "EventManager initialized - DONE";
    
    
    qmlRegisterSingletonType<EventManager>("TaskForge", 1, 0, "EventManager", [](QQmlEngine*, QJSEngine*) -> QObject* {
        return &EventManager::instance();
    });
    
    
    qmlRegisterSingletonType<SectionService>("TaskForge", 1, 0, "SectionService", [](QQmlEngine*, QJSEngine*) -> QObject* {
        return &SectionService::instance();
    });
    
    
    if (!SettingsService::Instance().hasKey("start_at_login")) {
        SettingsService::Instance().saveValue("start_at_login", true);
        autostartManager.setEnabled(true); 
        qLog("App") << "Initialized start_at_login to true (default enabled)";
    } else {
        
        bool startAtLogin = SettingsService::Instance().getValue("start_at_login", true).toBool();
        autostartManager.setEnabled(startAtLogin);
        qLog("App") << "Applied start_at_login setting:" << startAtLogin;
    }
    
    
    updateManager.initialize();
    
    
    
    qLog("App") << "System tray ready (will be shown when QML window is ready)";
}

void App::setupDB() {
    bool isDBInitialized = SettingsService::Instance().getValue("db_initialized", false).toBool();
    qLog("App") << "db initialized: " << isDBInitialized;
    if (isDBInitialized) {
        
        migrateDB();
        return;
    }

    initializeDB();

    SettingsService::Instance().saveValue("db_initialized", true);
    SettingsService::Instance().saveValue("db_version", 2); 
    qInfo() << "Done creating tables";

}

void App::initializeDB() {
    
    
    auto createTables = [&]() {
        storageService.createTable<ScriptModel>();
    };

    createTables();
}

void App::migrateDB() {
    int currentVersion = SettingsService::Instance().getValue("db_version", 1).toInt();
    qLog("App") << "Current database version:" << currentVersion;
    
    
    StorageService& storageService = this->storageService;
    
    
    if (currentVersion < 2) {
        qLog("App") << "Migrating database from version 1 to 2...";
        
        
        QSqlDatabase db = QSqlDatabase::database();
        if (!db.isOpen()) {
            qLog("App") << "Database is not open, cannot migrate";
            return;
        }
        
        QSqlQuery query(db);
        
        
        
        QStringList migrations = {
            "ALTER TABLE scripts ADD COLUMN parameter_style TEXT DEFAULT NULL",
            "ALTER TABLE scripts ADD COLUMN kill_timeout INTEGER DEFAULT 5000",
            "ALTER TABLE scripts ADD COLUMN launch_mode TEXT DEFAULT 'auto'",
            "ALTER TABLE scripts ADD COLUMN script_entry_mode TEXT DEFAULT 'direct'",
            "ALTER TABLE scripts ADD COLUMN original_file_path TEXT DEFAULT NULL",
            "ALTER TABLE scripts ADD COLUMN script_slug TEXT DEFAULT NULL",
            "ALTER TABLE scripts ADD COLUMN marketplace_id TEXT DEFAULT NULL",
            "ALTER TABLE scripts ADD COLUMN is_locked INTEGER DEFAULT 0",
            "ALTER TABLE scripts ADD COLUMN is_public INTEGER DEFAULT 1",
            "ALTER TABLE scripts ADD COLUMN auto_open_output INTEGER DEFAULT 1",
            "ALTER TABLE scripts ADD COLUMN event_triggers TEXT DEFAULT NULL"
        };
        
        for (const QString& migration : migrations) {
            if (!query.exec(migration)) {
                
                qLog("App") << "Migration warning:" << query.lastError().text();
                qLog("App") << "Query:" << migration;
            } else {
                qLog("App") << "Successfully executed:" << migration;
            }
        }
        
        
        SettingsService::Instance().saveValue("db_version", 2);
        qLog("App") << "Database migrated to version 2";
    }
    
    
    if (currentVersion < 3) {
        qLog("App") << "Migrating database from version 2 to 3...";
        
        QSqlDatabase db = QSqlDatabase::database();
        if (!db.isOpen()) {
            qLog("App") << "Database is not open, cannot migrate";
            return;
        }
        
        QSqlQuery query(db);
        
        
        QString migration = "ALTER TABLE scripts ADD COLUMN section TEXT DEFAULT 'Default'";
        
        if (!query.exec(migration)) {
            
            qLog("App") << "Migration warning:" << query.lastError().text();
            qLog("App") << "Query:" << migration;
        } else {
            qLog("App") << "Successfully executed:" << migration;
        }
        
        
        SettingsService::Instance().saveValue("db_version", 3);
        qLog("App") << "Database migrated to version 3";
    }
    
    
    if (currentVersion < 4) {
        qLog("App") << "Migrating database from version 3 to 4...";
        
        QSqlDatabase db = QSqlDatabase::database();
        if (!db.isOpen()) {
            qLog("App") << "Database is not open, cannot migrate";
            return;
        }
        
        QSqlQuery query(db);
        
        
        QString createTableQuery = R"(
            CREATE TABLE IF NOT EXISTS event_triggers (
                id TEXT PRIMARY KEY,
                script_path TEXT NOT NULL,
                trigger_type TEXT NOT NULL,
                enabled INTEGER DEFAULT 1,
                config TEXT,
                created_at DATETIME DEFAULT CURRENT_TIMESTAMP,
                FOREIGN KEY (script_path) REFERENCES scripts(path)
            )
        )";
        
        if (!query.exec(createTableQuery)) {
            qLog("App") << "Failed to create event_triggers table:" << query.lastError().text();
        } else {
            qLog("App") << "Successfully created event_triggers table";
        }
        
        
        QStringList indexQueries = {
            "CREATE INDEX IF NOT EXISTS idx_triggers_script ON event_triggers(script_path)",
            "CREATE INDEX IF NOT EXISTS idx_triggers_type ON event_triggers(trigger_type)"
        };
        
        for (const QString& indexQuery : indexQueries) {
            if (!query.exec(indexQuery)) {
                qLog("App") << "Index creation warning:" << query.lastError().text();
            } else {
                qLog("App") << "Successfully created index";
            }
        }
        
        
        SettingsService::Instance().saveValue("db_version", 4);
        qLog("App") << "Database migrated to version 4";
    }
    
    
    if (currentVersion < 5) {
        qLog("App") << "Migrating database from version 4 to 5...";
        
        QSqlDatabase db = QSqlDatabase::database();
        if (!db.isOpen()) {
            qLog("App") << "Database is not open, cannot migrate";
            return;
        }
        
        QSqlQuery query(db);
        
        
        if (!storageService.tableExists("sections")) {
            storageService.createTable<SectionModel>();
            qLog("App") << "Created sections table";
        }
        
        
        QVariantMap defaultSectionMap = storageService.getById(SectionModel::tableName, "00000000-0000-0000-0000-000000000000");
        if (defaultSectionMap.isEmpty() || !defaultSectionMap.contains("_id")) {
            SectionModel* defaultSection = new SectionModel();
            QVariantMap sectionMap = defaultSection->toMap();
            sectionMap["_id"] = QString("00000000-0000-0000-0000-000000000000");
            defaultSection->fromMap(sectionMap);
            defaultSection->name = "Default";
            defaultSection->createdAt = QDateTime::currentDateTime().toString(Qt::ISODate);
            
            if (storageService.insert(*defaultSection)) {
                qLog("App") << "Created Default section";
            } else {
                qWarning() << "Failed to create Default section";
            }
            delete defaultSection;
        }
        
        
        QString addColumnQuery = "ALTER TABLE scripts ADD COLUMN section_id TEXT";
        if (!query.exec(addColumnQuery)) {
            
            qLog("App") << "Migration warning (section_id column):" << query.lastError().text();
        } else {
            qLog("App") << "Successfully added section_id column to scripts table";
        }
        
        
        QString defaultSectionId = "00000000-0000-0000-0000-000000000000";
        QString migrateQuery = QString("UPDATE scripts SET section_id = '%1' WHERE section_id IS NULL OR section_id = ''").arg(defaultSectionId);
        if (!query.exec(migrateQuery)) {
            qLog("App") << "Migration warning (script migration):" << query.lastError().text();
        } else {
            int rowsAffected = query.numRowsAffected();
            qLog("App") << "Successfully migrated" << rowsAffected << "scripts to Default section";
        }
        
        
        SettingsService::Instance().saveValue("db_version", 5);
        qLog("App") << "Database migrated to version 5";
    }
}

void App::cleanup() {
    qLog("App") << "Application shutting down, stopping all scripts...";
    scriptOrchestrator.stopAllScripts();
}

void App::setupMenu() {

















}

void App::migrateDatabaseIfNeeded() {
    QString oldDbPath = QDir::homePath() + "/dump/db.sqlite";
    QString newDbDir = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation) + "/.data";
    QString newDbPath = newDbDir + "/db.sqlite";
    
    
    if (QFile::exists(oldDbPath) && !QFile::exists(newDbPath)) {
        qLog() << "🔄 Migrating database from" << oldDbPath << "to" << newDbPath;
        
        
        QDir dir;
        if (!dir.exists(newDbDir)) {
            dir.mkpath(newDbDir);
        }
        
        
        if (QFile::copy(oldDbPath, newDbPath)) {
            qLog() << "✅ Database migrated successfully to hidden folder";
            qLog() << "💡 Old database still exists at" << oldDbPath << "(safe to delete manually)";
        } else {
            qLog() << "⚠️ Failed to migrate database - will create new one";
        }
    }
}
