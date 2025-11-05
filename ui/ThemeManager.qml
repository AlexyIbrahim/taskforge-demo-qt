pragma Singleton
import QtQuick 2.15
import QtQuick.Controls 2.15

QtObject {
    id: themeManager
    
    
    property string currentMode: "light" 
    
    
    property QtObject lightTheme: ThemeLight {}
    property QtObject darkTheme: ThemeDark {}
    
    
    property QtObject currentTheme: lightTheme
    
    
    function setLightTheme() {
        console.log("ThemeManager: setLightTheme() called")
        currentMode = "light"
        currentTheme = lightTheme
        console.log("ThemeManager: currentMode set to:", currentMode, "currentTheme set to lightTheme")
    }
    
    function setDarkTheme() {
        console.log("ThemeManager: setDarkTheme() called")
        currentMode = "dark"
        currentTheme = darkTheme
        console.log("ThemeManager: currentMode set to:", currentMode, "currentTheme set to darkTheme")
    }
    
    function toggleTheme() {
        if (currentMode === "light") {
            setDarkTheme()
        } else {
            setLightTheme()
        }
    }
    
    
    property var systemPalette: SystemPalette { }
    
    
    function detectSystemTheme() {
        
        var isDark = systemPalette.window.hslLightness < 0.5
        
        console.log("ThemeManager: detectSystemTheme() - isDark:", isDark, "hslLightness:", systemPalette.window.hslLightness)
        
        if (isDark) {
            console.log("ThemeManager: Setting dark theme")
            setDarkTheme()
        } else {
            console.log("ThemeManager: Setting light theme")
            setLightTheme()
        }
    }
    
    
    function updateThemeFromSystem() {
        detectSystemTheme()
    }
    
    
    Component.onCompleted: {
        detectSystemTheme()
    }
}
