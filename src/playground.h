#ifndef PLAYGROUND_H
#define PLAYGROUND_H

#include <QObject>
#include "src/core/database/storage_service.h"
#include "src/core/utils.h"
#include "src/helpers/process/legacy/ansible_process.h"
#include "src/helpers/process/base/process_manager.h"
#include "src/helpers/process/legacy/shell_process.h"
#include "src/models/script_model.h"

class Playground : public QObject
{
    Q_OBJECT
public:
    explicit Playground(QObject *parent = nullptr);

    static void testDB() {
        StorageService& storageService = Utils::getStorageService();

        
        
        
        
        

        
        

        
        
        
        
        
        

        

        
        
        

        storageService.createTable<ScriptModel>();


        std::unique_ptr<ScriptModel> scriptModel = std::make_unique<ScriptModel>();


        
        QMap<QString, QString> schema = scriptModel->getSchema();
        QString schemaStr;
        for (auto it = schema.begin(); it != schema.end(); ++it) {
            schemaStr += QString("%1: %2, ").arg(it.key(), it.value());
        }
        qLog() << "schema" << schemaStr;

        scriptModel->path = "/dummy/path";
        scriptModel->alias = "Dummy Alias";
        scriptModel->language = "Dummy Language";
        scriptModel->launchCommand = "Dummy Launch Command";
        scriptModel->image = "Dummy Image";

        
        QVariantMap scriptMap = scriptModel->toMap();
        QString scriptMapStr;
        for (auto it = scriptMap.begin(); it != scriptMap.end(); ++it) {
            scriptMapStr += QString("%1: %2, ").arg(it.key(), it.value().toString());
        }
        qLog() << "scriptModel toMap" << scriptMapStr;

        QList<ScriptModel*> result = storageService.getAll<ScriptModel>("scripts");
        if (!result.isEmpty()) {
            QVariantMap resultMap = result.first()->toMap();
            QString resultMapStr;
            for (auto it = resultMap.begin(); it != resultMap.end(); ++it) {
                resultMapStr += QString("%1: %2, ").arg(it.key(), it.value().toString());
            }
            qLog() << "result" << resultMapStr;
        }

        
        
    }

    static void testSettings() {
        QString appDir = Utils::getQApp().applicationDirPath();
        qInfo() << "App dir: " << appDir;

        
        

        
        
        
        
    }

    static void logStuff() {
        
        
        
    }

    static void testProcess() {
        ProcessManager processManager;
        
        processManager.setWorkingDirectory("/tmp/test");
        
        
        


        
        
        
        
        
        
        
        
        
        

        
        
        
        
        
        

        
        
        
        
        
        
        
        
        
        

        
        
        
        
        
        
        
        
        
        
        
        
        
        
        
        
        

        
        

        
        
        
        
        
        
        
        
        
        
        
        

        
        
        
        

        
        
        


        
        
        

        AnsibleProcess ansible;
        try {
            QString output2 = ansible.runPlaybook("/tmp/test/testplaybook.yml", QStringList() << "--tags" << "tag3" << "--extra-vars" << "block_var='block var :)'");
            qLog() << "output2" << output2;
        } catch (const std::exception& e) {
            qLog() << "Error:" << e.what();
        }


        
        
        
        
        
        
        
        
        
        
        
        

        
        
        
        
        

        
        
        
        
        
        
        
        
        

        
        
        

        
        
        
        
        

        
        

        
        
        

        
        
        
        
        
        
        
        

    }

    static void play() {
        qInfo() << "🛝Playing...";

        
        
        
        
        
        
        
        
        

        


        

        
        
        
        

        
        
        
        
        
        
        
        
    }
signals:
};

#endif 
