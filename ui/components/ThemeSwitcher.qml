import TaskForge 1.0
import QtQuick 2.15
import QtQuick.Controls 2.15
import QtQuick.Layouts 1.15
import TaskForge 1.0

Rectangle {
    id: themeSwitcher
    
    property var theme: ThemeManager.currentTheme
    
    color: theme.cardBackground
    radius: theme.radiusMd
    border.color: theme.borderColor
    border.width: 1
    
    ColumnLayout {
        anchors.fill: parent
        anchors.margins: theme.spacingMd
        spacing: theme.spacingSm
        
        Text {
            text: "Theme"
            font.pixelSize: theme.fontSizeLg
            font.bold: true
            color: theme.textColor
        }
        
        RowLayout {
            spacing: theme.spacingSm
            
            Button {
                text: "Light"
                enabled: ThemeManager.currentMode !== ThemeManager.Light
                background: Rectangle {
                    color: parent.enabled ? theme.primaryColor : theme.fieldBackground
                    radius: theme.radiusSm
                }
                contentItem: Text {
                    text: parent.text
                    color: parent.enabled ? "#ffffff" : theme.textColor
                    horizontalAlignment: Text.AlignHCenter
                    verticalAlignment: Text.AlignVCenter
                }
                onClicked: ThemeManager.setLightTheme()
            }
            
            Button {
                text: "Dark"
                enabled: ThemeManager.currentMode !== ThemeManager.Dark
                background: Rectangle {
                    color: parent.enabled ? theme.primaryColor : theme.fieldBackground
                    radius: theme.radiusSm
                }
                contentItem: Text {
                    text: parent.text
                    color: parent.enabled ? "#ffffff" : theme.textColor
                    horizontalAlignment: Text.AlignHCenter
                    verticalAlignment: Text.AlignVCenter
                }
                onClicked: ThemeManager.setDarkTheme()
            }
        }
        
        Text {
            text: "Current: " + ThemeManager.currentMode
            font.pixelSize: theme.fontSizeSm
            color: theme.secondaryTextColor
        }
    }
}
