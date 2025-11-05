#include "system_tray_manager.h"
#include "src/core/utils/logger.h"
#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <QWindow>
#include <QQuickWindow>
#include <QTimer>
#include <QPixmap>
#include <QColor>

SystemTrayManager::SystemTrayManager(QGuiApplication* app, QQmlApplicationEngine* engine, QObject* parent)
    : QObject(parent)
    , m_app(app)
    , m_engine(engine)
    , m_trayIcon(nullptr)
    , m_contextMenu(nullptr)
    , m_showAction(nullptr)
    , m_settingsAction(nullptr)
    , m_quitAction(nullptr)
    , m_runScriptMenu(nullptr)
    , m_runningScriptsCount(0)
{
}

SystemTrayManager::~SystemTrayManager()
{
    if (m_trayIcon) {
        m_trayIcon->hide();
        delete m_trayIcon;
    }
    if (m_contextMenu) {
        delete m_contextMenu;
    }
}



void SystemTrayManager::show()
{
    
    if (!QSystemTrayIcon::isSystemTrayAvailable()) {
        qWarning() << "System tray is not available on this system";
        return;
    }
    
    
    if (!m_trayIcon) {
        createTrayIcon();

        
        connect(m_trayIcon, &QSystemTrayIcon::activated, this, &SystemTrayManager::onTrayIconActivated);

        qLog("SystemTrayManager") << "Tray icon created";
    }

    if (m_trayIcon && !m_trayIcon->isVisible()) {
        m_trayIcon->show();
        emit trayIconVisibleChanged(true);
        qLog("SystemTrayManager") << "Tray icon shown";
    }
}

void SystemTrayManager::hide()
{
    if (m_trayIcon && m_trayIcon->isVisible()) {
        m_trayIcon->hide();
        emit trayIconVisibleChanged(false);
        qLog("SystemTrayManager") << "Tray icon hidden";
    }
}

bool SystemTrayManager::isTrayIconVisible() const
{
    return m_trayIcon && m_trayIcon->isVisible();
}

void SystemTrayManager::setTrayIconVisible(bool visible)
{
    if (visible) {
        show();
    } else {
        hide();
    }
}

void SystemTrayManager::updateRunningScriptsCount(int count)
{
    m_runningScriptsCount = count;
    updateTooltip();
}

void SystemTrayManager::createTrayIcon()
{
    m_trayIcon = new QSystemTrayIcon(this);
    
    
    QIcon icon = QIcon::fromTheme("application-x-executable");
    if (icon.isNull()) {
        
        QPixmap pixmap(32, 32);
        pixmap.fill(QColor("#2196F3"));
        icon = QIcon(pixmap);
    }
    
    m_trayIcon->setIcon(icon);
    updateTooltip();
}

void SystemTrayManager::createContextMenu()
{
    
    if (!qApp) {
        qWarning() << "QApplication not available, cannot create context menu";
        return;
    }
    
    m_contextMenu = new QMenu();
    
    
    m_showAction = new QAction("Show Main Window", this);
    connect(m_showAction, &QAction::triggered, this, &SystemTrayManager::onShowMainWindow);
    m_contextMenu->addAction(m_showAction);
    
    m_contextMenu->addSeparator();
    
    
    m_runScriptMenu = new QMenu("Run Script", m_contextMenu);
    m_contextMenu->addMenu(m_runScriptMenu);
    
    
    QAction* noScriptsAction = new QAction("No scripts available", m_runScriptMenu);
    noScriptsAction->setEnabled(false);
    m_runScriptMenu->addAction(noScriptsAction);
    
    m_contextMenu->addSeparator();
    
    
    m_settingsAction = new QAction("Preferences...", this);
    connect(m_settingsAction, &QAction::triggered, this, &SystemTrayManager::onOpenSettings);
    m_contextMenu->addAction(m_settingsAction);
    
    m_contextMenu->addSeparator();
    
    
    m_quitAction = new QAction("Quit", this);
    connect(m_quitAction, &QAction::triggered, this, &SystemTrayManager::onQuitApplication);
    m_contextMenu->addAction(m_quitAction);
    
    m_trayIcon->setContextMenu(m_contextMenu);
}

void SystemTrayManager::updateTooltip()
{
    QString tooltip = "TaskForge";
    
    if (m_runningScriptsCount > 0) {
        tooltip += QString(" - %1 script%2 running").arg(m_runningScriptsCount).arg(m_runningScriptsCount == 1 ? "" : "s");
    }
    
    if (m_trayIcon) {
        m_trayIcon->setToolTip(tooltip);
    }
}

void SystemTrayManager::onTrayIconActivated(QSystemTrayIcon::ActivationReason reason)
{
    switch (reason) {
        case QSystemTrayIcon::Trigger:
        case QSystemTrayIcon::DoubleClick:
            
            onShowMainWindow();
            break;
        case QSystemTrayIcon::Context:
            
            if (!m_contextMenu) {
                createContextMenu();
                qLog("SystemTrayManager") << "Context menu created on-demand";
            }
            break;
        case QSystemTrayIcon::MiddleClick:
            qLog("SystemTrayManager") << "Tray icon middle-clicked";
            break;
        default:
            break;
    }
}

void SystemTrayManager::onShowMainWindow()
{
    qLog("SystemTrayManager") << "Show main window requested from tray";
    
    
    if (m_engine) {
        QList<QObject*> rootObjects = m_engine->rootObjects();
        for (QObject* obj : rootObjects) {
            QQuickWindow* window = qobject_cast<QQuickWindow*>(obj);
            if (window) {
                window->show();
                window->raise();
                window->requestActivate();
                qLog("SystemTrayManager") << "Main window shown and activated";
                return;
            }
        }
    }
    
    emit showMainWindow();
}

void SystemTrayManager::onOpenSettings()
{
    qLog("SystemTrayManager") << "Settings requested from tray";
    emit openSettings();
}

void SystemTrayManager::onQuitApplication()
{
    qLog("SystemTrayManager") << "Quit requested from tray";
    
    
    if (m_trayIcon) {
        m_trayIcon->showMessage(
            "TaskForge",
            "Quitting application...",
            QSystemTrayIcon::Information,
            1000
        );
    }
    
    emit quitApplication();
    
    
    QTimer::singleShot(500, m_app, &QGuiApplication::quit);
}

