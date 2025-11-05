import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import TaskForge

Rectangle {
    id: root
    color: ThemeManager.currentTheme.backgroundColor
    
    implicitHeight: mainLayout.implicitHeight + 40
    
    ColumnLayout {
        id: mainLayout
        anchors.fill: parent
        anchors.margins: 20
        spacing: 20
        
        
        RowLayout {
            Layout.fillWidth: true
            spacing: 12
            
            AILabel {
                text: "Software Updates"
                variant: "heading"
            }
            
            Item {
                Layout.fillWidth: true
            }
            
            AILabel {
                text: "v" + updateManager.currentVersion
                variant: "caption"
                color: ThemeManager.currentTheme.secondaryTextColor
            }
        }
        
        Rectangle {
            Layout.fillWidth: true
            height: 1
            color: ThemeManager.currentTheme.borderColor
        }
        
        
        RowLayout {
            Layout.fillWidth: true
            spacing: 12
            
            AICheckBox {
                id: autoCheckCheckbox
                checked: updateManager.autoCheckEnabled
                onCheckedChanged: {
                    if (updateManager.autoCheckEnabled !== checked) {
                        updateManager.autoCheckEnabled = checked
                    }
                }
            }
            
            AILabel {
                text: "Automatically check for updates"
                variant: "body"
            }
            
            Item {
                Layout.fillWidth: true
            }
        }
        
        
        RowLayout {
            Layout.fillWidth: true
            spacing: 12
            visible: autoCheckCheckbox.checked
            
            AILabel {
                text: "Check interval:"
                variant: "body"
                Layout.preferredWidth: 120
            }
            
            AIComboBox {
                id: intervalComboBox
                Layout.preferredWidth: 200
                
                model: [
                    { text: "Hourly", value: 1 },
                    { text: "Every 6 hours", value: 6 },
                    { text: "Every 12 hours", value: 12 },
                    { text: "Daily", value: 24 },
                    { text: "Weekly", value: 168 }
                ]
                
                textRole: "text"
                
                Component.onCompleted: {
                    
                    var currentInterval = updateManager.checkInterval
                    for (var i = 0; i < model.length; i++) {
                        if (model[i].value === currentInterval) {
                            currentIndex = i
                            break
                        }
                    }
                }
                
                onActivated: function(index) {
                    if (index >= 0 && index < model.length) {
                        updateManager.checkInterval = model[index].value
                    }
                }
            }
            
            Item {
                Layout.fillWidth: true
            }
        }
        
        Rectangle {
            Layout.fillWidth: true
            height: 1
            color: ThemeManager.currentTheme.borderColor
            visible: autoCheckCheckbox.checked
        }
        
        
        RowLayout {
            Layout.fillWidth: true
            spacing: 12
            
            AIButton {
                Layout.preferredWidth: 180
                text: updateManager.isChecking ? "Checking..." : "Check for Updates Now"
                enabled: !updateManager.isChecking
                onClicked: {
                    updateManager.checkForUpdates()
                }
            }
            
            Item {
                Layout.fillWidth: true
            }
            
            
            AILabel {
                id: updateStatusLabel
                text: ""
                variant: "caption"
                color: ThemeManager.currentTheme.secondaryTextColor
                visible: text !== ""
            }
        }
        
        
        Rectangle {
            id: updateAvailableCard
            Layout.fillWidth: true
            height: updateAvailableLayout.implicitHeight + 24
            color: ThemeManager.currentTheme.accentColor + "20"
            border.color: ThemeManager.currentTheme.accentColor
            border.width: 1
            radius: ThemeManager.currentTheme.radiusMd
            visible: false
            
            ColumnLayout {
                id: updateAvailableLayout
                anchors.fill: parent
                anchors.margins: 12
                spacing: 8
                
                AILabel {
                    id: updateVersionLabel
                    text: ""
                    variant: "subheading"
                    color: ThemeManager.currentTheme.accentColor
                }
                
                AILabel {
                    id: updateNotesLabel
                    text: ""
                    variant: "caption"
                    color: ThemeManager.currentTheme.textColor
                    wrapMode: Text.WordWrap
                    Layout.fillWidth: true
                }
            }
        }
        
        Item {
            Layout.fillHeight: true
        }
    }
    
    Connections {
        target: updateManager
        
        function onUpdateAvailable(version, notes) {
            updateVersionLabel.text = "Update available: v" + version
            updateNotesLabel.text = notes.substring(0, 200) + (notes.length > 200 ? "..." : "")
            updateAvailableCard.visible = true
            updateStatusLabel.text = ""
        }
        
        function onUpdateCheckComplete(updateAvailable) {
            if (!updateAvailable) {
                updateStatusLabel.text = "You're up to date!"
                updateAvailableCard.visible = false
                
                
                hideStatusTimer.restart()
            }
        }
        
        function onUpdateCheckFailed(error) {
            updateStatusLabel.text = "Check failed: " + error
            updateStatusLabel.color = ThemeManager.currentTheme.errorColor
            
            
            hideStatusTimer.restart()
        }
    }
    
    Timer {
        id: hideStatusTimer
        interval: 3000
        onTriggered: {
            updateStatusLabel.text = ""
            updateStatusLabel.color = ThemeManager.currentTheme.secondaryTextColor
        }
    }
}




