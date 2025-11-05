#include "theme_manager.h"
#include <QQmlEngine>
#include <QQmlComponent>
#include <QQmlContext>
#include <QGuiApplication>
#include <QPalette>

ThemeManager* ThemeManager::create(QQmlEngine *engine, QJSEngine *jsEngine)
{
    Q_UNUSED(jsEngine)
    
    ThemeManager* instance = new ThemeManager(engine);
    
    
    QQmlComponent lightComponent(engine, QUrl("qrc:/TaskForge/ui/ThemeLight.qml"));
    if (lightComponent.isReady()) {
        instance->m_lightTheme = lightComponent.create(engine->rootContext());
        if (instance->m_lightTheme) {
            instance->m_lightTheme->setParent(instance);
        }
    }
    
    QQmlComponent darkComponent(engine, QUrl("qrc:/TaskForge/ui/ThemeDark.qml"));
    if (darkComponent.isReady()) {
        instance->m_darkTheme = darkComponent.create(engine->rootContext());
        if (instance->m_darkTheme) {
            instance->m_darkTheme->setParent(instance);
        }
    }
    
    instance->updateTheme();
    instance->detectSystemTheme();
    
    return instance;
}

ThemeManager::ThemeManager(QObject *parent)
    : QObject(parent)
    , m_currentMode(Light)
    , m_currentTheme(nullptr)
    , m_lightTheme(nullptr)
    , m_darkTheme(nullptr)
{
}

void ThemeManager::setCurrentMode(ThemeMode mode)
{
    if (m_currentMode != mode) {
        m_currentMode = mode;
        updateTheme();
        emit currentModeChanged(mode);
    }
}

void ThemeManager::setLightTheme()
{
    setCurrentMode(Light);
}

void ThemeManager::setDarkTheme()
{
    setCurrentMode(Dark);
}

void ThemeManager::toggleTheme()
{
    setCurrentMode(m_currentMode == Light ? Dark : Light);
}

void ThemeManager::detectSystemTheme()
{
    QPalette palette = QGuiApplication::palette();
    QColor windowColor = palette.color(QPalette::Window);
    
    
    bool isDark = windowColor.lightness() < 128;
    
    if (isDark) {
        setDarkTheme();
    } else {
        setLightTheme();
    }
}

void ThemeManager::updateTheme()
{
    QObject* newTheme = nullptr;
    
    if (m_currentMode == Light) {
        newTheme = m_lightTheme;
    } else {
        newTheme = m_darkTheme;
    }
    
    if (m_currentTheme != newTheme) {
        m_currentTheme = newTheme;
        emit currentThemeChanged(newTheme);
    }
}

