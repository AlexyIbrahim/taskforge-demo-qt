#ifndef BASE_NAVIGATION_H
#define BASE_NAVIGATION_H

#include <QObject>
#include <QQmlApplicationEngine>
#include <QQmlComponent>
#include <QStack>
#include <QString>
#include <QVariantMap>

class BaseNavigation : public QObject
{
    Q_OBJECT

public:
    explicit BaseNavigation(QQmlApplicationEngine& engine, QObject *parent = nullptr);
    
    
    Q_INVOKABLE void navigateToView(const QString& viewName, const QVariantMap& contextProperties = QVariantMap());
    Q_INVOKABLE void navigateBack();
    Q_INVOKABLE void display(const QString& qmlFile, const QVariantMap& contextProperties = QVariantMap());
    
    
    Q_INVOKABLE void openWindow(const QString& qmlPath, const QVariantMap& properties = QVariantMap());
    
    
    Q_INVOKABLE QString getCurrentView() const;
    Q_INVOKABLE bool canGoBack() const;
    Q_INVOKABLE QStack<QString> getNavigationStack() const;
    
signals:
    void viewChanged(const QString& viewName);
    void navigationStackChanged();
    void windowOpened(const QString& windowName);

protected:
    QQmlApplicationEngine& m_engine;
    QStack<QString> m_navigationStack;
    QString m_currentView;
    
    void setContextProperties(const QVariantMap& properties);
    void addToNavigationStack(const QString& viewName);
};

#endif 
