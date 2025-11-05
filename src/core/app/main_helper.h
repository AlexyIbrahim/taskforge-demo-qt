#ifndef MAINHELPER_H
#define MAINHELPER_H

#include <QObject>
#include <QDebug>
#include <QQmlApplicationEngine>
#include <QGuiApplication>
#include <QQmlContext>
#include <QQmlEngine>
#include "src/core/utils/tfutils.h"


class MainHelper
{
public:
    MainHelper();

    static QQmlApplicationEngine *engine;

    static void registerEngine(QQmlApplicationEngine *eng) {
        engine = eng;
    }

    static void addImports(QQmlApplicationEngine& engine) {
        engine.addImportPath(QCoreApplication::applicationDirPath() + "/src");
    }

    template<typename T>
    static void registerClassTypes(const char* uri, int major, int minor, const char* qmlName) {
        qmlRegisterType<T>(uri, major, minor, qmlName);
    }

    static void registerSingleton(const char* uri, const char* qmlFilePath, int major, int minor, const char* qmlName) {
        qmlRegisterSingletonType(QUrl(qmlFilePath), uri, major, minor, qmlName);
    }

    
    template<typename T>
    static void registerClass(QQmlApplicationEngine& engine, T* object, const char* name) {
        engine.rootContext()->setContextProperty(name, object);
    }

    template<typename T>
    static void registerClass(T* object, const char* name) {
        engine->rootContext()->setContextProperty(name, object);
    }

    
    template<typename T>
    static void registerClass(QQmlApplicationEngine& engine, T& object, const char* name) {
        engine.rootContext()->setContextProperty(name, QVariant::fromValue(&object));
    }

    template <typename T>
    static T* getContextObjectByName(const QString& name) {
        if (engine) {
            QQmlContext* rootContext = engine->rootContext();
            if (rootContext) {
                QVariant object = rootContext->contextProperty(name);
                if (!object.isNull()) {
                    T* result = qobject_cast<T*>(object.value<QObject*>());
                    if (result) {
                        return result;
                    }
                }
            }
        }
        return nullptr;
    }

    QObject* getContextObjectByName(const QString& name) {
        if (engine) {
            QQmlContext* rootContext = engine->rootContext();
            if (rootContext) {
                QObject* object = rootContext->contextProperty(name).value<QObject*>();
                return object;
            }
        }
        return nullptr;
    }    
};

#endif 
