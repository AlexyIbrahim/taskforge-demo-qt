#ifndef SECTIONMODEL_H
#define SECTIONMODEL_H

#include "src/core/database/base_model.h"
#include <QString>
#include <QDateTime>

class SectionModel: public BaseModel
{
    Q_OBJECT
    
    Q_PROPERTY(QString name MEMBER name NOTIFY nameChanged)
    Q_PROPERTY(QString createdAt MEMBER createdAt NOTIFY createdAtChanged)

private:

public:
    SectionModel();
    
    static inline const QString tableName = "sections";
    
    QString name;
    QString createdAt;
    
    QList<Definition> getDefinitions() const override {
        QList<Definition> definitions = BaseModel::getDefinitions();
        definitions.append(Definition{"name", "TEXT NOT NULL UNIQUE", "name"});
        definitions.append(Definition{"created_at", "DATETIME DEFAULT CURRENT_TIMESTAMP", "createdAt"});
        return definitions;
    }

signals:
    void nameChanged();
    void createdAtChanged();
};

#endif 

