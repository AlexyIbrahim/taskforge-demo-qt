#include "section_service.h"
#include "src/core/utils/logger.h"
#include <QSqlQuery>
#include <QSqlError>
#include <QSqlDatabase>
#include <QDebug>
#include <QUuid>
#include <QDateTime>

QVariantList SectionService::getAllSections() const {
    StorageService& storageService = Utils::getStorageService();
    QList<SectionModel*> sections = storageService.getAll<SectionModel>();
    
    QVariantList result;
    for (SectionModel* section : sections) {
        QVariantMap map = section->toMap();  
        map["name"] = section->name;
        map["created_at"] = section->createdAt;
        result.append(map);
        delete section;  
    }
    
    
    std::sort(result.begin(), result.end(), [](const QVariant& a, const QVariant& b) {
        QVariantMap mapA = a.toMap();
        QVariantMap mapB = b.toMap();
        
        bool aIsDefault = mapA["_id"].toString() == DEFAULT_SECTION_ID;
        bool bIsDefault = mapB["_id"].toString() == DEFAULT_SECTION_ID;
        
        if (aIsDefault && !bIsDefault) return true;
        if (!aIsDefault && bIsDefault) return false;
        
        return mapA["name"].toString().toLower() < mapB["name"].toString().toLower();
    });
    
    return result;
}

QString SectionService::createSection(const QString& name) {
    if (name.trimmed().isEmpty()) {
        qWarning() << "SectionService: Cannot create section with empty name";
        return "";
    }
    
    
    if (sectionNameExists(name)) {
        qWarning() << "SectionService: Section with name" << name << "already exists";
        return "";
    }
    
    SectionModel* section = new SectionModel();
    QVariantMap sectionMap = section->toMap();
    sectionMap["_id"] = QUuid::createUuid().toString();
    section->fromMap(sectionMap);
    section->name = name.trimmed();
    section->createdAt = QDateTime::currentDateTime().toString(Qt::ISODate);
    
    StorageService& storageService = Utils::getStorageService();
    if (storageService.insert(*section)) {
        QVariantMap resultMap = section->toMap();
        QString sectionId = resultMap["_id"].toString();
        qLog("SectionService") << "Created section:" << section->name << "with ID:" << sectionId;
        delete section;
        return sectionId;
    } else {
        qWarning() << "SectionService: Failed to create section:" << name;
        return "";
    }
}

bool SectionService::updateSection(const QString& id, const QString& newName) {
    if (id.isEmpty() || newName.trimmed().isEmpty()) {
        qWarning() << "SectionService: Cannot update section with empty ID or name";
        return false;
    }
    
    
    if (isDefaultSection(id)) {
        qWarning() << "SectionService: Cannot update Default section name";
        return false;
    }
    
    
    if (sectionNameExists(newName, id)) {
        qWarning() << "SectionService: Section with name" << newName << "already exists";
        return false;
    }
    
    StorageService& storageService = Utils::getStorageService();
    QVariantMap sectionMap = storageService.getById(SectionModel::tableName, id);
    
    if (sectionMap.isEmpty() || !sectionMap.contains("_id")) {
        qWarning() << "SectionService: Section not found with ID:" << id;
        return false;
    }
    
    SectionModel* section = new SectionModel();
    section->fromMap(sectionMap);
    
    QString oldName = section->name;
    section->name = newName.trimmed();
    
    
    QSqlDatabase db = QSqlDatabase::database();
    if (!db.isOpen()) {
        qWarning() << "SectionService: Database not open";
        return false;
    }
    
    QSqlQuery query(db);
    query.prepare("UPDATE sections SET name = :name WHERE _id = :_id");
    query.bindValue(":name", section->name);
    query.bindValue(":_id", id);
    
    if (query.exec()) {
        qLog("SectionService") << "Updated section:" << oldName << "->" << section->name;
        delete section;
        return true;
    } else {
        qWarning() << "SectionService: Failed to update section:" << query.lastError().text();
        delete section;
        return false;
    }
}

int SectionService::deleteSection(const QString& id) {
    if (id.isEmpty()) {
        qWarning() << "SectionService: Cannot delete section with empty ID";
        return -1;
    }
    
    
    if (isDefaultSection(id)) {
        qWarning() << "SectionService: Cannot delete Default section";
        return -1;
    }
    
    
    int scriptCount = getScriptCountForSection(id);
    
    
    migrateScriptsToDefault(id);
    
    
    QSqlDatabase db = QSqlDatabase::database();
    if (!db.isOpen()) {
        qWarning() << "SectionService: Database not open";
        return -1;
    }
    
    QSqlQuery query(db);
    query.prepare("DELETE FROM sections WHERE _id = :_id");
    query.bindValue(":_id", id);
    
    if (query.exec()) {
        qLog("SectionService") << "Deleted section with ID:" << id << "(" << scriptCount << "scripts migrated to Default)";
        return scriptCount;
    } else {
        qWarning() << "SectionService: Failed to delete section:" << query.lastError().text();
        return -1;
    }
}

QString SectionService::getSectionId(const QString& name) const {
    StorageService& storageService = Utils::getStorageService();
    QList<SectionModel*> sections = storageService.getAll<SectionModel>();
    
    for (SectionModel* section : sections) {
        if (section->name.compare(name, Qt::CaseInsensitive) == 0) {
            QVariantMap sectionMap = section->toMap();
            QString id = sectionMap["_id"].toString();
            delete section;  
            
            for (SectionModel* s : sections) {
                if (s != section) delete s;
            }
            return id;
        }
    }
    
    
    for (SectionModel* section : sections) {
        delete section;
    }
    
    return "";
}

QString SectionService::getSectionName(const QString& id) const {
    if (id.isEmpty()) {
        return "";
    }
    
    StorageService& storageService = Utils::getStorageService();
    QVariantMap sectionMap = storageService.getById(SectionModel::tableName, id);
    
    if (!sectionMap.isEmpty() && sectionMap.contains("_id")) {
        SectionModel* section = new SectionModel();
        section->fromMap(sectionMap);
        QString name = section->name;
        delete section;
        return name;
    }
    
    return "";
}

int SectionService::getScriptCountForSection(const QString& sectionId) const {
    if (sectionId.isEmpty()) {
        return 0;
    }
    
    QSqlDatabase db = QSqlDatabase::database();
    if (!db.isOpen()) {
        return 0;
    }
    
    QSqlQuery query(db);
    query.prepare("SELECT COUNT(*) FROM scripts WHERE section_id = :section_id");
    query.bindValue(":section_id", sectionId);
    
    if (query.exec() && query.next()) {
        return query.value(0).toInt();
    }
    
    return 0;
}

void SectionService::ensureDefaultSection() {
    StorageService& storageService = Utils::getStorageService();
    
    
    QVariantMap defaultSectionMap = storageService.getById(SectionModel::tableName, DEFAULT_SECTION_ID);
    
    if (!defaultSectionMap.isEmpty() && defaultSectionMap.contains("_id")) {
        
        return;
    }
    
    
    SectionModel* section = new SectionModel();
    QVariantMap sectionMap = section->toMap();
    sectionMap["_id"] = QString(DEFAULT_SECTION_ID);
    section->fromMap(sectionMap);
    section->name = "Default";
    section->createdAt = QDateTime::currentDateTime().toString(Qt::ISODate);
    
    if (storageService.insert(*section)) {
        qLog("SectionService") << "Created Default section";
    } else {
        qWarning() << "SectionService: Failed to create Default section";
    }
    delete section;
}

bool SectionService::sectionNameExists(const QString& name, const QString& excludeId) const {
    StorageService& storageService = Utils::getStorageService();
    QList<SectionModel*> sections = storageService.getAll<SectionModel>();
    
    for (SectionModel* section : sections) {
        bool nameMatches = section->name.compare(name, Qt::CaseInsensitive) == 0;
        QVariantMap sectionMap = section->toMap();
        bool isExcluded = !excludeId.isEmpty() && sectionMap["_id"].toString() == excludeId;
        
        if (nameMatches && !isExcluded) {
            
            for (SectionModel* s : sections) {
                delete s;
            }
            return true;
        }
    }
    
    
    for (SectionModel* section : sections) {
        delete section;
    }
    
    return false;
}

void SectionService::migrateScriptsToDefault(const QString& oldSectionId) {
    if (oldSectionId.isEmpty()) {
        return;
    }
    
    QSqlDatabase db = QSqlDatabase::database();
    if (!db.isOpen()) {
        qWarning() << "SectionService: Database not open, cannot migrate scripts";
        return;
    }
    
    QSqlQuery query(db);
    query.prepare("UPDATE scripts SET section_id = :default_id WHERE section_id = :old_id");
    query.bindValue(":default_id", DEFAULT_SECTION_ID);
    query.bindValue(":old_id", oldSectionId);
    
    if (query.exec()) {
        int rowsAffected = query.numRowsAffected();
        qLog("SectionService") << "Migrated" << rowsAffected << "scripts to Default section";
    } else {
        qWarning() << "SectionService: Failed to migrate scripts:" << query.lastError().text();
    }
}

