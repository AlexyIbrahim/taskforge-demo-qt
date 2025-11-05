#include "script_parameter.h"

ScriptParameter::ScriptParameter(const QString& name, const QString& type,
                                 const QString& description, bool required,
                                 const QString& defaultValue, int position,
                                 const QString& displayName)
    : name(name)
    , type(type)
    , description(description)
    , required(required)
    , defaultValue(defaultValue)
    , position(position)
    , displayName(displayName.isEmpty() ? name : displayName)
{
}

QVariantMap ScriptParameter::toMap() const
{
    QVariantMap map;
    map["name"] = name;
    map["type"] = type;
    map["description"] = description;
    map["required"] = required;
    map["default"] = defaultValue;
    map["position"] = position;
    map["display_name"] = displayName;
    return map;
}

ScriptParameter ScriptParameter::fromMap(const QVariantMap& map)
{
    return ScriptParameter(
        map.value("name").toString(),
        map.value("type", "string").toString(),
        map.value("description").toString(),
        map.value("required", false).toBool(),
        map.value("default").toString(),
        map.value("position", 0).toInt(),
        map.value("display_name").toString()
    );
}

bool ScriptParameter::operator==(const ScriptParameter& other) const
{
    return name == other.name &&
           type == other.type &&
           description == other.description &&
           required == other.required &&
           defaultValue == other.defaultValue &&
           position == other.position &&
           displayName == other.displayName;
}

