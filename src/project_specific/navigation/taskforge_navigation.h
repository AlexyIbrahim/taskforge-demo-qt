#ifndef TASKFORGE_NAVIGATION_H
#define TASKFORGE_NAVIGATION_H

#include "src/core/navigation/base_navigation.h"
#include <QString>

class TaskForgeNavigation : public BaseNavigation
{
    Q_OBJECT

public:
    explicit TaskForgeNavigation(QQmlApplicationEngine& engine, QObject *parent = nullptr);
    
    
    Q_INVOKABLE void navigateToScripts();
    Q_INVOKABLE void navigateToSettings();
    Q_INVOKABLE void navigateToAddScript();
    Q_INVOKABLE void navigateToScript(const QString& scriptId);
    
    
    Q_INVOKABLE void openSettingsWindow();
    Q_INVOKABLE void openAddScriptWindow();
    Q_INVOKABLE void openScriptWindow(const QString& scriptId);
    Q_INVOKABLE void openScriptOutputWindow(const QString& scriptId);
    
    
    Q_INVOKABLE bool isSettingsWindowOpen() const;
    Q_INVOKABLE void bringSettingsWindowToFront();
    
    
    Q_INVOKABLE void showScriptDetails(const QString& scriptId);
    Q_INVOKABLE void editScript(const QString& scriptId);
    Q_INVOKABLE void duplicateScript(const QString& scriptId);

private:
    QString getScriptViewPath() const;
    QString getSettingsViewPath() const;
    QString getAddScriptViewPath() const;
    QString getScriptOutputViewPath() const;
    
    QObject* m_settingsWindow;
};

#endif 

