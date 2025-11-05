import TaskForge 1.0
import QtQuick 6.2
import QtQuick.Controls 6.2
import QtQuick.Layouts 1.15
import "helpers"
import "components"
import "add_script"

Window {
    width: 1300
    height: 900
    minimumWidth: 900
    minimumHeight: 700

    visible: true
    title: "TaskForge"
    
    
    SystemPalette {
        id: systemPalette
        colorGroup: SystemPalette.Active
    }
    
    
    
    Timer {
        interval: 2000 
        repeat: true
        running: true
        onTriggered: {
            var isDark = false
            
            
            if (Qt.application.colorScheme !== undefined && Qt.application.colorScheme !== null) {
                isDark = Qt.application.colorScheme === Qt.ColorScheme.Dark
            } else {
                
                isDark = systemPalette.window.hsvValue < 0.5
            }
            
            var isCurrentlyDark = ThemeManager.currentMode === ThemeManager.Dark
            
            if (isDark !== isCurrentlyDark) {
                ThemeManager.updateThemeFromSystem()
            }
        }
    }
    
    
    Shortcut {
        sequence: StandardKey.Preferences
        onActivated: {
            navigation.navigateToSettings()
        }
    }

    Shortcut {
        sequence: StandardKey.New
        onActivated: {
            console.log("[App.qml] Cmd+N shortcut activated")
            console.log("[App.qml] mainLoader.item:", mainLoader.item ? "exists" : "null")
            if (mainLoader.item) {
                console.log("[App.qml] mainLoader.item.scriptReviewForm:", mainLoader.item.scriptReviewForm ? "exists" : "null")
                if (mainLoader.item.scriptReviewForm) {
                    console.log("[App.qml] Calling loadBlankTask()")
                    mainLoader.item.scriptReviewForm.loadBlankTask()
                } else {
                    console.log("[App.qml] ERROR: scriptReviewForm not accessible")
                }
            } else {
                console.log("[App.qml] ERROR: mainLoader.item is null")
            }
        }
    }

    Shortcut {
        sequence: StandardKey.Quit
        onActivated: {
            Qt.quit()
        }
    }
    
    MenuBar {
        id: menuBar

        Menu {
            id: fileMenu
            title: "File"

            MenuItem {
                text: "New Script" + "\t" + "⌘N"
                onTriggered: function() {
                    console.log("[App.qml] File > New Script menu item clicked")
                    console.log("[App.qml] mainLoader.item:", mainLoader.item ? "exists" : "null")
                    if (mainLoader.item) {
                        console.log("[App.qml] mainLoader.item.scriptReviewForm:", mainLoader.item.scriptReviewForm ? "exists" : "null")
                        if (mainLoader.item.scriptReviewForm) {
                            console.log("[App.qml] Calling loadBlankTask()")
                            mainLoader.item.scriptReviewForm.loadBlankTask()
                        } else {
                            console.log("[App.qml] ERROR: scriptReviewForm not accessible")
                        }
                    } else {
                        console.log("[App.qml] ERROR: mainLoader.item is null")
                    }
                }
            }

            MenuItem {
                text: "Quit" + "\t" + "⌘Q"
                onTriggered: function() {
                    Qt.quit()
                }
            }
        }

        Menu {
            id: scriptMenu
            title: "Script"

            MenuItem {
                text: "Stop All Scripts"
                onTriggered: function() {
                    scriptOrchestrator.stopAllScripts()
                }
            }
        }

        Menu {
            id: helpMenu
            title: "Help"

            MenuItem {
                text: "Check for Updates"
                onTriggered: function() {
                    updateManager.checkForUpdates()
                }
            }

            MenuItem {
                text: "About"
                onTriggered: function() {
                    aboutDialog.open()
                }
            }
        }

        
        
        
    }

    Loader {
        id: mainLoader
        anchors.fill: parent
        source: "ScriptsView.qml"
        
        Connections {
            target: navigation
            function onViewChanged(viewName) {
                console.log("View changed to:", viewName)
                if (viewName === "ScriptsView") {
                    mainLoader.source = "ScriptsView.qml"
                } else if (viewName === "AddScriptView") {
                    mainLoader.source = "add_script/AddScriptView.qml"
                } else if (viewName === "ScriptView") {
                    mainLoader.source = "ScriptView.qml"
                }
            }
        }
        
    }

    
    Popup {
        id: aboutDialog
        width: 400
        height: 300
        modal: true
        anchors.centerIn: Overlay.overlay
        closePolicy: Popup.CloseOnEscape | Popup.CloseOnPressOutside

        background: Rectangle {
            color: ThemeManager.currentTheme.cardBackground
            border.color: ThemeManager.currentTheme.borderColor
            border.width: 1
            radius: ThemeManager.currentTheme.radiusMd || 8
        }

        ColumnLayout {
            anchors.fill: parent
            anchors.margins: 24
            spacing: 16

            Text {
                text: "TaskForge"
                font.pixelSize: 24
                font.bold: true
                color: ThemeManager.currentTheme.textColor
                Layout.alignment: Qt.AlignHCenter
            }

            Text {
                text: "Version " + updateManager.currentVersion
                font.pixelSize: 14
                color: ThemeManager.currentTheme.secondaryTextColor
                Layout.alignment: Qt.AlignHCenter
            }

            Item {
                Layout.fillHeight: true
            }

            Text {
                text: "A cross-platform script manager\nfor organizing and executing scripts"
                font.pixelSize: 12
                color: ThemeManager.currentTheme.textColor
                horizontalAlignment: Text.AlignHCenter
                Layout.fillWidth: true
            }

            Item {
                Layout.preferredHeight: 8
            }

            AIButton {
                text: "Close"
                Layout.alignment: Qt.AlignHCenter
                Layout.preferredWidth: 100
                onClicked: {
                    aboutDialog.close()
                }
            }
        }
    }

    Component.onCompleted: {
        console.log("App window loaded successfully")
        
        
        Qt.callLater(function() {
            systemTrayManager.show()
        })
    }
}

