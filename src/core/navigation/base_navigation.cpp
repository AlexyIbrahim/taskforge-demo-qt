#include "base_navigation.h"
#include "src/core/utils/logger.h"
#include <QQmlContext>
#include <QDebug>

BaseNavigation::BaseNavigation(QQmlApplicationEngine& engine, QObject *parent)
    : QObject{parent}
    , m_engine(engine)
    , m_currentView("")
{
}

void BaseNavigation::navigateToView(const QString& viewName, const QVariantMap& contextProperties)
{
    qLog() << "Navigating to view:" << viewName;
    
    
    addToNavigationStack(viewName);
    
    m_currentView = viewName;
    
    
    setContextProperties(contextProperties);
    
    
    emit viewChanged(viewName);
    emit navigationStackChanged();
}

void BaseNavigation::navigateBack()
{
    if (m_navigationStack.size() > 1) {
        m_navigationStack.pop(); 
        QString previousView = m_navigationStack.top();
        navigateToView(previousView);
    }
}

void BaseNavigation::display(const QString& qmlFile, const QVariantMap& contextProperties)
{
    qLog() << "Displaying" << qmlFile;
    
    
    setContextProperties(contextProperties);
    
    
    
    QString qrcPath = QString("qrc:/TaskForge/%1").arg(qmlFile);
    m_engine.load(QUrl(qrcPath));
}

void BaseNavigation::openWindow(const QString& qmlPath, const QVariantMap& properties)
{
    qLog() << "Opening window:" << qmlPath;
    
    
    QQmlComponent component(&m_engine, QUrl(qmlPath));
    
    if (component.isError()) {
        qLog() << "Error creating window component:";
        for (const auto &error : component.errors()) {
            qLog() << error.toString();
        }
        return;
    }
    
    QObject* window = component.create();
    if (window) {
        
        for (auto it = properties.constBegin(); it != properties.constEnd(); ++it) {
            window->setProperty(it.key().toUtf8().constData(), it.value());
        }
        
        
        QMetaObject::invokeMethod(window, "show");
        qLog() << "Window created and shown successfully";
        emit windowOpened(QFileInfo(qmlPath).baseName());
    } else {
        qLog() << "Failed to create window object";
    }
}

QString BaseNavigation::getCurrentView() const
{
    return m_currentView;
}

bool BaseNavigation::canGoBack() const
{
    return m_navigationStack.size() > 1;
}

QStack<QString> BaseNavigation::getNavigationStack() const
{
    return m_navigationStack;
}

void BaseNavigation::setContextProperties(const QVariantMap& properties)
{
    QQmlContext* context = m_engine.rootContext();
    for (auto it = properties.constBegin(); it != properties.constEnd(); ++it) {
        context->setContextProperty(it.key(), it.value());
    }
}

void BaseNavigation::addToNavigationStack(const QString& viewName)
{
    if (m_currentView != viewName) {
        if (!m_navigationStack.isEmpty() && m_navigationStack.top() != m_currentView) {
            m_navigationStack.push(m_currentView);
        }
        m_navigationStack.push(viewName);
    }
}
