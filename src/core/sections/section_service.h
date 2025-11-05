#ifndef SECTIONSERVICE_H
#define SECTIONSERVICE_H

#include <QObject>
#include <QtQml/qqmlregistration.h>
#include <QString>
#include <QVariantList>
#include <QVariantMap>
#include "src/models/section_model.h"
#include "src/core/database/storage_service.h"
#include "src/core/utils.h"

class SectionService : public QObject
{
    Q_OBJECT
    QML_SINGLETON
    
    
    static constexpr const char* DEFAULT_SECTION_ID = "00000000-0000-0000-0000-000000000000";

public:
    static SectionService& instance() {
        static SectionService instance;
        return instance;
    }
    
    
    Q_INVOKABLE QVariantList getAllSections() const;
    Q_INVOKABLE QString createSection(const QString& name);
    Q_INVOKABLE bool updateSection(const QString& id, const QString& newName);
    Q_INVOKABLE int deleteSection(const QString& id);  
    Q_INVOKABLE QString getSectionId(const QString& name) const;
    Q_INVOKABLE QString getDefaultSectionId() const { return QString(DEFAULT_SECTION_ID); }
    Q_INVOKABLE QString getSectionName(const QString& id) const;
    Q_INVOKABLE int getScriptCountForSection(const QString& sectionId) const;
    
    
    void ensureDefaultSection();
    
    
    bool isDefaultSection(const QString& id) const { return id == DEFAULT_SECTION_ID; }

private:
    SectionService() = default;
    ~SectionService() = default;
    SectionService(const SectionService&) = delete;
    SectionService& operator=(const SectionService&) = delete;
    
    bool sectionNameExists(const QString& name, const QString& excludeId = "") const;
    void migrateScriptsToDefault(const QString& oldSectionId);
};

#endif 

