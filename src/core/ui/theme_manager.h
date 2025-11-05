#ifndef THEME_MANAGER_H
#define THEME_MANAGER_H

#include <QObject>
#include <QColor>
#include <QtQml/qqmlregistration.h>
#include <QtQml/qqmlengine.h>
#include <QtQml/qjsengine.h>

class ThemeManager : public QObject
{
    Q_OBJECT
    QML_SINGLETON
    
public:
    static ThemeManager* create(QQmlEngine *engine, QJSEngine *jsEngine);
    
    enum ThemeMode {
        Light = 0,
        Dark = 1
    };
    Q_ENUM(ThemeMode)
    
    explicit ThemeManager(QObject *parent = nullptr);
    
    
    Q_PROPERTY(ThemeMode currentMode READ currentMode WRITE setCurrentMode NOTIFY currentModeChanged)
    Q_PROPERTY(QObject* currentTheme READ currentTheme NOTIFY currentThemeChanged)
    Q_PROPERTY(QObject* lightTheme READ lightTheme CONSTANT)
    Q_PROPERTY(QObject* darkTheme READ darkTheme CONSTANT)
    
    ThemeMode currentMode() const { return m_currentMode; }
    void setCurrentMode(ThemeMode mode);
    
    QObject* currentTheme() const { return m_currentTheme; }
    QObject* lightTheme() const { return m_lightTheme; }
    QObject* darkTheme() const { return m_darkTheme; }
    
    
    Q_INVOKABLE void setLightTheme();
    Q_INVOKABLE void setDarkTheme();
    Q_INVOKABLE void toggleTheme();
    Q_INVOKABLE void detectSystemTheme();
    Q_INVOKABLE void updateThemeFromSystem() { detectSystemTheme(); }  
    
signals:
    void currentModeChanged(ThemeMode mode);
    void currentThemeChanged(QObject* theme);
    
private:
    ThemeMode m_currentMode;
    QObject* m_currentTheme;
    QObject* m_lightTheme;
    QObject* m_darkTheme;
    
    void initializeThemes();
    void updateTheme();
};

#endif 

