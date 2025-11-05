#include "settings_service.h"
#include <QVariant>
#include "src/core/utils/logger.h"
#include "src/core/utils.h"
#include <QDir>

SettingsService::SettingsService(): isInitialized(false), settings(nullptr) {
}




SettingsService& SettingsService::Instance(){
    static SettingsService instance;
    if (!instance.isInitialized) {
        instance.setup("settings.ini");
    }
    return instance;
}

void SettingsService::setup(const QString& name) {
    QString settingsPath = QDir(QCoreApplication::applicationDirPath()).filePath(name);
    this->setupRaw(settingsPath);
}

void SettingsService::setupRaw(const QString& path) {
    if (this->isInitialized) {
        return;
    }

    
    
    

    
    QString settingsPath = path;
    qLog() << "Settings path: " << settingsPath;
    this->settings = std::make_unique<QSettings>(settingsPath, QSettings::IniFormat);
    this->isInitialized = true;
}

void SettingsService::saveSettings()
{
    
    this->settings->sync();
}

void SettingsService::saveValue(const QString& key, const QVariant& value)
{
    saveValue(key, value, QString());
}

void SettingsService::saveValue(const QString& key, const QVariant& value, const QString& group) {
    if (!isInitialized) {
        return;
    }
    
    if (!group.isNull() && !group.isEmpty()) {
        this->settings->beginGroup(group);
    }
    this->settings->setValue(key, value);
    if (!group.isNull() && !group.isEmpty()) {
        this->settings->endGroup();
    }
    saveSettings();
}

QVariant SettingsService::getValue(const QString& key) {
    return getValue(key, QVariant(), QString());
}

QVariant SettingsService::getValue(const QString& key, const QVariant& defaultValue) {
    return getValue(key, defaultValue, QString());
}

QVariant SettingsService::getValue(const QString& key, const QVariant& defaultValue, const QString& group)
{
    if (!isInitialized) {
        return QVariant();
    }
    
    if (!group.isNull() && !group.isEmpty()) {
        this->settings->beginGroup(group);
    }
    QVariant value = this->settings->value(key, defaultValue);
    if (!group.isNull() && !group.isEmpty()) {
        this->settings->endGroup();
    }
    return  value;
}

void SettingsService::deleteValue(const QString& key) {
    deleteValue(key, QString());
}

void SettingsService::deleteValue(const QString& key, const QString& group)
{
    if (!isInitialized) {
        return;
    }
    
    if (!group.isNull() && !group.isEmpty()) {
        this->settings->beginGroup(group);
    }
    this->settings->remove(key);
    if (!group.isNull() && !group.isEmpty()) {
        this->settings->endGroup();
    }
    saveSettings();
}

bool SettingsService::hasKeys() {
    if (!isInitialized) {
        return false;
    }
    return this->settings->childKeys().length() > 0;
}

bool SettingsService::hasKey(const QString& key) {
    if (!isInitialized) {
        return false;
    }
    return this->settings->contains(key);
}

QStringList SettingsService::settingsGroups() {
    if (!isInitialized) {
        return QStringList();
    }
    return this->settings->childGroups();
}

void SettingsService::saveSectionState(const QString& section, bool expanded) {
    saveValue("section_" + section, expanded, "section_states");
}

bool SettingsService::getSectionState(const QString& section, bool defaultExpanded) {
    return getValue("section_" + section, defaultExpanded, "section_states").toBool();
}
