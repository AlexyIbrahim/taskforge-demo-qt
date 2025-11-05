#include "config.h"
#include "QtCore/qdir.h"

Config::Config(QObject *parent)
    : QObject{parent}, instance()
{
    const QString& name = "config.ini";
    QString path = QDir(QCoreApplication::applicationDirPath()).filePath(name);
    instance.setupRaw(path);

    
    if(!QFile::exists(path)) {
        this->initDefaultValues();
    }

    this->isInitialized = true;
}

void Config::initDefaultValues() {
    if (this->isInitialized) {
        return;
    }

    
    instance.saveValue("isDebug", true);
}


bool Config::getIsDebug()
{
    return instance.getValue("isDebug", false).toBool();
}
