#ifndef SYSTEM_TRAY_MANAGER_H
#define SYSTEM_TRAY_MANAGER_H

#include <QObject>
#include <QSystemTrayIcon>
#include <QMenu>
#include <QAction>

class QGuiApplication;
class QQmlApplicationEngine;

class SystemTrayManager : public QObject
{
    Q_OBJECT
    Q_PROPERTY(bool trayIconVisible READ isTrayIconVisible WRITE setTrayIconVisible NOTIFY trayIconVisibleChanged)
    
public:
    explicit SystemTrayManager(QGuiApplication* app, QQmlApplicationEngine* engine, QObject* parent = nullptr);
    ~SystemTrayManager() override;
    
    
    Q_INVOKABLE void show();
    Q_INVOKABLE void hide();
    Q_INVOKABLE bool isTrayIconVisible() const;
    Q_INVOKABLE void setTrayIconVisible(bool visible);
    
    
    Q_INVOKABLE void updateRunningScriptsCount(int count);
    
signals:
    void trayIconVisibleChanged(bool visible);
    void showMainWindow();
    void openSettings();
    void quitApplication();
    
private slots:
    void onTrayIconActivated(QSystemTrayIcon::ActivationReason reason);
    void onShowMainWindow();
    void onOpenSettings();
    void onQuitApplication();
    
private:
    void createTrayIcon();
    void createContextMenu();
    void updateTooltip();
    
    QGuiApplication* m_app;
    QQmlApplicationEngine* m_engine;
    QSystemTrayIcon* m_trayIcon;
    QMenu* m_contextMenu;
    
    
    QAction* m_showAction;
    QAction* m_settingsAction;
    QAction* m_quitAction;
    QMenu* m_runScriptMenu;
    
    int m_runningScriptsCount;
};

#endif 

