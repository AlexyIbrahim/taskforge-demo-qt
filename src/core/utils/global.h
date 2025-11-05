#ifndef GLOBAL_H
#define GLOBAL_H

#include <QObject>
#include <QMetaProperty>
#include <QVariant>
#include <QString>
#include "src/core/utils/logger.h"

QString prettyStr(const QObject* object) {
    QString result;
    const QMetaObject* metaobject = object->metaObject();
    result += QString("Class Name: %1\n").arg(metaobject->className());
    int count = metaobject->propertyCount();
    for (int i = 0; i < count; ++i) {
        QMetaProperty metaproperty = metaobject->property(i);
        const char* name = metaproperty.name();
        QVariant value = object->property(name);
        result += QString("  %1: %2\n").arg(name).arg(value.toString());
    }
    return result;
}

QString prettyStr(const QObject& object) {
    return prettyStr(&object);
}

void printPretty(const QObject* object) {
    qLog() << prettyStr(object);
}

void prettyPrint(const QObject* object) {
    printPretty(object);
}

void printPretty(const QObject& object){
    printPretty(&object);
}

void prettyPrint(const QObject& object) {
    printPretty(object);
}

#endif 
