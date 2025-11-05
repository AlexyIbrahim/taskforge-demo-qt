#ifndef SETTINGSSERVICE_H
#define SETTINGSSERVICE_H

#include <QObject>
#include <QDebug>
#include <QSettings>
#include <QGuiApplication>

class SettingsService
{
public:
    SettingsService();
    ~SettingsService() = default;

    static SettingsService& Instance();

    void setup(const QString& name);
    void setupRaw(const QString& path);
    void saveValue(const QString& key, const QVariant& value);
    void saveValue(const QString& key, const QVariant& value, const QString& group);
    QVariant getValue(const QString& key);
    QVariant getValue(const QString& key, const QVariant& defaultValue);
    QVariant getValue(const QString& key, const QVariant& defaultValue, const QString& group);
    void deleteValue(const QString& key);
    void deleteValue(const QString& key, const QString& group);
    bool hasKeys();
    bool hasKey(const QString& key);
    QStringList settingsGroups();
    
    
    void saveSectionState(const QString& section, bool expanded);
    bool getSectionState(const QString& section, bool defaultExpanded = true);

private:
    SettingsService(const SettingsService &) = delete;
    SettingsService & operator=(const SettingsService &) = delete;

    bool isInitialized;

    std::unique_ptr<QSettings> settings;
    void saveSettings();
};

#endif 
