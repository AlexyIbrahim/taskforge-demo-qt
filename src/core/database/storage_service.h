#ifndef STORAGESERVICE_H
#define STORAGESERVICE_H

#include <QSqlDatabase>
#include <QSqlQuery>
#include <QVariant>
#include <QDebug>
#include <QSqlError>
#include <QStandardPaths>
#include <QSqlRecord>
#include "src/core/utils/logger.h"
#include "base_model.h"

class StorageService
{
private:
    QSqlDatabase db;
    bool isInitialized = false;
    QString dbPath = "";
    QString dbName = "";
public:
    StorageService();

    StorageService(const QString &name, bool in_memory = false) {
        QString dbLocation = QStandardPaths::writableLocation(QStandardPaths::HomeLocation);
        initializeDB(dbLocation, name, in_memory);
    }

    StorageService(const QString &path, const QString &name, bool in_memory = false) {
        initializeDB(path, name, in_memory);
    }

    ~StorageService()
    {
        qLog() << "StorageService deconstructor fired";
        close();
    }

    void initializeDB(const QString &path, const QString &name, bool in_memory = false) {
        QString dbLocation;
        if (path.isEmpty()) {
            
            QString appDataPath = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
            dbLocation = appDataPath + "/.data";
        } else {
            dbLocation = path;
        }
        
        if(in_memory)
            dbName = ":memory:";
        else
            dbName = name + ".sqlite";
        
        
        QDir dir;
        if (!dir.exists(dbLocation)) {
            if (!dir.mkpath(dbLocation)) {
                qLog() << "Failed to create database directory:" << dbLocation;
            }
        }
        
        initializeDB(dbLocation + "/" + dbName);
    }

    void initializeDB(const QString &fullPath) {
        db = QSqlDatabase::addDatabase("QSQLITE");

        dbPath = fullPath;
        db.setDatabaseName(dbPath);

        qLog() << "dbPath: " << dbPath;

        if (!db.open()) {
            qLog() << "db not opened";
            return;
        } else {
            qLog() << "db opened";
        }

        isInitialized = true;
    }

    QString getDBPath() {
        return dbPath;
    }

    QString getDBName() {
        return dbName;
    }

    QString getFullDBPath() {
        return QDir(dbPath).filePath(dbName);
    }

    
    
    bool isDbOpen() {
        return db.isOpen();
    }

    bool canPerformChanges() {
        return (isInitialized && isDbOpen());
    }

    
    void close() {
        if (!db.isValid()) {
            return;  
        }
        
        qLog() << "closing db";
        QString connectionName = db.connectionName();
        
        if (db.isOpen()) {
            db.close();
        }
        
        
        db = QSqlDatabase();  
        if (!connectionName.isEmpty()) {
            QSqlDatabase::removeDatabase(connectionName);
        }
        
        isInitialized = false;
    }

    
    bool tableExists(const QString &tableName) {
        return db.tables().contains(tableName);
    }

    
    
    
    
    QStringList getAllTables() {
        return db.tables();
    }

    
    
    
    
    
    bool createTable(const QString& tableName, const QMap<QString, QString>& schema) {
        if (!canPerformChanges()) {
            qDebug() << "Cannot perform database changes";
            return false;
        }

        if (tableExists(tableName)) {
            qLog() << "Table already exists";
            return false;
        }

        qLog() << "Creating table: " << tableName;

        
        QMap<QString, QString> updatedSchema = schema;
        updatedSchema["_id"] = "TEXT PRIMARY KEY";

        QStringList colDefs;
        for(auto it = updatedSchema.begin(); it != updatedSchema.end(); it++)
            colDefs << it.key() + " " + it.value();

        QString sql = QString("CREATE TABLE %1 (%2)").arg(tableName).arg(colDefs.join(","));
        QSqlQuery query(db);

        bool isSuccessful = query.exec(sql);
        return isSuccessful;
    }

    
    
    
    
    
    template <typename T>
    bool createTable(const QString& tableName) {
        static_assert(std::is_base_of<BaseModel, T>::value,
                      "T must be a subclass of BaseModel");

        const T model;

        QMap<QString, QString> schema = model.getSchema();
        return createTable(tableName, schema);
    }

    template <typename T>
    bool createTable() {
        static_assert(std::is_base_of<BaseModel, T>::value,
                      "T must be a subclass of BaseModel");

        const T model;
        const QString& tableName = T::tableName;

        QMap<QString, QString> schema = model.getSchema();
        return createTable(tableName, schema);
    }


    template <typename T>
    bool createTable(const T& model) {
        static_assert(std::is_base_of<BaseModel, T>::value,
                      "T must be a subclass of BaseModel");

        QMap<QString, QString> schema = model.getSchema();
        QString tableName = typeid(model).name(); 

        return createTable(tableName, schema);
    }

    
    bool deleteTable(const QString &tableName) {
        if (!canPerformChanges()) {
            qDebug() << "Cannot perform database changes";
            return false;
        }

        QString sql = QString("DROP TABLE IF EXISTS %1").arg(tableName);
        QSqlQuery query(db);

        bool isSuccessful = query.exec(sql);
        return isSuccessful;
    }

    
    
    
    
    bool insert(const QString &tableName, const QMap<QString, QVariant> &data) {
        if (!canPerformChanges()) {
            qDebug() << "Cannot perform database changes";
            return false;
        }

        QStringList placeholders;
        for(const auto &key : data.keys())
            placeholders << ":" + key;

        QString sql = QString("INSERT INTO %1 (%2) VALUES (%3)")
                          .arg(tableName)
                          .arg(data.keys().join(","))
                          .arg(placeholders.join(","));

        QSqlQuery query(db);
        query.prepare(sql);

        for(const QString &key : data.keys()) {
            query.bindValue(":" + key, data[key]);
        }

        bool isSuccessful = query.exec();
        if(!isSuccessful)
            qDebug() << "Insert Error: " << query.lastError();

        return isSuccessful;
    }

    
    template <typename T>
    bool insert(const QString &tableName, const T& model) {
        static_assert(std::is_base_of<BaseModel, T>::value,
                      "T must be a subclass of BaseModel");

        return insert(tableName, model.toMap());
    }

    template <typename T>
    bool insert(const T& model) {
        static_assert(std::is_base_of<BaseModel, T>::value,
                      "T must be a subclass of BaseModel");

        const QString& tableName = T::tableName;
        return insert(tableName, model.toMap());
    }

    
    
    
    
    
    
    
    
    bool upsert(const QString &tableName, const QMap<QString, QVariant> &data, const QString &id) {
        if (!canPerformChanges()) {
            qDebug() << "Cannot perform database changes";
            return false;
        }

        insert(tableName, data);

        QString sql = QString("UPDATE %1 SET %2 WHERE id=%3").arg(tableName).arg(data.keys().value(0) + " = " + data.values().value(0).toString()).arg(id);
        QSqlQuery query(db);

        bool isSuccessful = query.exec(sql);
        return isSuccessful;
    }

    
    
    
    
    
    bool deleteRecord(const QString &tableName, const QString &id) {
        if (!canPerformChanges()) {
            qDebug() << "Cannot perform database changes";
            return false;
        }

        QString sql = QString("DELETE FROM %1 WHERE id=%2").arg(tableName).arg(id);
        QSqlQuery query(db);

        bool isSuccessful = query.exec(sql);
        return isSuccessful;
    }

    
    QList<QVariantMap> getAll(const QString &tableName) {
        if (!canPerformChanges()) {
            qDebug() << "Cannot perform database changes";
            return QList<QVariantMap>();
        }

        QString sql = QString("SELECT * FROM %1").arg(tableName);
        QSqlQuery query(db);

        bool isSuccessful = query.exec(sql);
        if(!isSuccessful)
            qDebug() << "Select Error: " << query.lastError();

        QList<QVariantMap> result;
        while(query.next()) {
            QVariantMap row;
            for(int i = 0; i < query.record().count(); i++)
                row[query.record().fieldName(i)] = query.value(i);
            result << row;
        }

        return result;
    }

    
    template <typename T>
    QList<T*> getAll(const QString &tableName) {
        static_assert(std::is_base_of<BaseModel, T>::value,
                      "T must be a subclass of BaseModel");

        QList<QVariantMap> records = getAll(tableName);
        QList<T*> models;

        for (const QVariantMap &record : records) {
            T* model = new T();
            model->fromMap(record);
            models.append(model);
        }

        return models;
    }

    template <typename T>
    QList<T*> getAll() {
        static_assert(std::is_base_of<BaseModel, T>::value,
                      "T must be a subclass of BaseModel");

        const QString& tableName = T::tableName;
        return getAll<T>(tableName);
    }


    
    
    
    
    QVariantMap getById(const QString &tableName, const QString &id) {
        if (!canPerformChanges()) {
            qDebug() << "Cannot perform database changes";
            return QVariantMap();
        }

        QString sql = QString("SELECT * FROM %1 WHERE _id=:id").arg(tableName);
        QSqlQuery query(db);
        query.prepare(sql);
        query.bindValue(":id", id);

        bool isSuccessful = query.exec();
        if(!isSuccessful)
            qDebug() << "Select Error: " << query.lastError();

        QVariantMap result;
        if(query.next()) {
            for(int i = 0; i < query.record().count(); i++)
                result[query.record().fieldName(i)] = query.value(i);
        }

        return result;
    }

    
    template <typename T>
    T getModelById(const QString &tableName, const QString &id) {
        static_assert(std::is_base_of<BaseModel, T>::value,
                      "T must be a subclass of BaseModel");

        T model;
        QVariantMap map = getById(tableName, id);

        if (!map.empty()) {
            model.fromMap(map);
        }

        return model;
    }
};

#endif 
