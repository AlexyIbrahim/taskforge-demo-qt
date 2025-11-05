import TaskForge 1.0
import QtQuick 2.15
import QtQuick.Controls 2.15

CheckBox {
    id: control
    
    
    Component.onCompleted: {
        console.log("AICheckBox: Component loaded successfully!")
        console.log("AICheckBox: Text =", text)
        console.log("AICheckBox: Theme =", theme)
    }
    
    
    property var theme: ThemeManager.currentTheme
    property color textColor: theme.textColor || "#000000"
    property color checkColor: theme.accentColor || "#007acc"
    property color borderColor: theme.borderColor || "#d1d5db"
    property color backgroundColor: theme.cardBackground || "#ffffff"
    property color hoverColor: theme.hoverColor || "#f3f4f6"
    
    
    spacing: 8
    font.pixelSize: theme.fontSizeMd || 14
    
    contentItem: Text {
        text: control.text
        font: control.font
        color: textColor
        opacity: enabled ? 1.0 : 0.6
        verticalAlignment: Text.AlignVCenter
        leftPadding: control.indicator.width + control.spacing
    }
    
    indicator: Rectangle {
        implicitWidth: 20
        implicitHeight: 20
        x: control.leftPadding
        y: parent.height / 2 - height / 2
        radius: 4
        border.color: control.checked ? checkColor : (control.hovered ? Qt.darker(borderColor, 1.2) : borderColor)
        border.width: control.checked ? 2 : 1.5
        color: control.checked ? checkColor : (control.hovered ? hoverColor : backgroundColor)
        
        
        Behavior on color {
            ColorAnimation { duration: 150 }
        }
        Behavior on border.color {
            ColorAnimation { duration: 150 }
        }
        Behavior on border.width {
            NumberAnimation { duration: 150 }
        }
        
        
        Text {
            anchors.centerIn: parent
            text: "✓"
            color: "#ffffff"
            font.pixelSize: 14
            font.bold: true
            visible: control.checked
            opacity: control.checked ? 1 : 0
            
            Behavior on opacity {
                NumberAnimation { duration: 150 }
            }
        }
        
        
        Rectangle {
            anchors.fill: parent
            radius: parent.radius
            color: control.hovered ? Qt.rgba(checkColor.r, checkColor.g, checkColor.b, 0.1) : "transparent"
            visible: control.hovered && !control.checked
        }
    }
    
    
    Rectangle {
        anchors.fill: control.indicator
        anchors.margins: -2
        radius: control.indicator.radius + 2
        color: "transparent"
        border.color: control.activeFocus ? checkColor : "transparent"
        border.width: 2
        visible: control.activeFocus
    }
}

