#ifndef SCRIPTPARAMETER_H
#define SCRIPTPARAMETER_H

#include <QObject>
#include <QString>
#include <QVariantMap>


class ScriptParameter
{
    Q_GADGET
    Q_PROPERTY(QString name MEMBER name)
    Q_PROPERTY(QString type MEMBER type)
    Q_PROPERTY(QString description MEMBER description)
    Q_PROPERTY(bool required MEMBER required)
    Q_PROPERTY(QString defaultValue MEMBER defaultValue)
    Q_PROPERTY(int position MEMBER position)
    Q_PROPERTY(QString displayName MEMBER displayName)

public:
    ScriptParameter() = default;
    ScriptParameter(const QString& name, const QString& type, 
                   const QString& description = QString(),
                   bool required = false,
                   const QString& defaultValue = QString(),
                   int position = 0,
                   const QString& displayName = QString());

    QString name;
    QString type;  
    QString description;
    bool required = false;
    QString defaultValue;
    int position = 0;  
    QString displayName;  

    
    QVariantMap toMap() const;
    static ScriptParameter fromMap(const QVariantMap& map);
    
    
    bool operator==(const ScriptParameter& other) const;
};

Q_DECLARE_METATYPE(ScriptParameter)

#endif 

