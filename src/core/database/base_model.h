#ifndef BASE_MODEL_H
#define BASE_MODEL_H

#include <QtCore>
#include <QString>
#include <QMap>
#include <QVariant>
#include <QUuid>
#include <QObject>


struct Definition {
    QString dbVarName;
    QString dbVarType;
    QString localVarName;
};

class BaseModel: public QObject
{
    Q_OBJECT
protected:
    QString _id = QUuid::createUuid().toString();;
public:
    virtual ~BaseModel() = default;

    static inline const QString tableName = "base_table";

    
    
    
    
    
    
    
    
    virtual QList<Definition> getDefinitions() const {
        QList<Definition> definitions;
        
        definitions.append(Definition{"_id", "TEXT PRIMARY KEY", "_id"});
        return definitions;
    }

    
    
    virtual QMap<QString, QString> getSchema() const {
        QMap<QString, QString> schema;
        QList<Definition> definitions = getDefinitions();
        for (const Definition &def : definitions) {
            schema[def.dbVarName] = def.dbVarType;
        }
        return schema;
    }

    
    
    
    
    
    
    virtual QMap<QString, QVariant> toMap() const {
        QMap<QString, QVariant> map;
        const QMetaObject *metaobject = metaObject();
        const QMetaObject *parentObject = metaobject->superClass();
        int offset = parentObject ? parentObject->propertyCount() : 0;
        int count = metaobject->propertyCount();

        QList<Definition> definitions = getDefinitions();

        for (int i = offset; i<count; ++i) {
            QMetaProperty metaproperty = metaobject->property(i);
            const char *name = metaproperty.name();

            
            bool found = false;
            Definition defTemp;
            for (const Definition &def : definitions) {
                if (def.localVarName == name) {
                    defTemp = def;
                    found = true;
                    break;
                }
            }
            if (!found) continue;

            QVariant value = property(name);
            map[defTemp.dbVarName] = value;
        }

        
        map["_id"] = _id;

        return map;
    }


    
    virtual void fromMap(const QMap<QString, QVariant> &map) {
        const QMetaObject *metaobject = metaObject();
        const QMetaObject *parentObject = metaobject->superClass();
        int offset = parentObject ? parentObject->propertyCount() : 0;
        int count = metaobject->propertyCount();

        QList<Definition> definitions = getDefinitions();

        for (int i = offset; i<count; ++i) {
            QMetaProperty metaproperty = metaobject->property(i);
            const char *name = metaproperty.name();

            bool found = false;
            Definition defTemp;
            for (const Definition &def : definitions) {
                if (def.localVarName == name) {
                    defTemp = def;
                    found = true;
                    break;
                }
            }
            if (!found) continue;

            if (map.contains(defTemp.dbVarName)) {
                QVariant value = map[defTemp.dbVarName];
                setProperty(name, value);
            }
        }

        
        if (map.contains("_id")) {
            _id = map["_id"].toString();
        }
    }

    
    
    
    
    
    
    
    template <typename T>
    static T fromMapStatic(const QMap<QString, QVariant>& map) {
        T model;
        model.fromMap(map);
        return model;
    }

};


#endif 
