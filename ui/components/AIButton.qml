import TaskForge 1.0
import QtQuick 2.15
import QtQuick.Controls 2.15
import QtQuick.Layouts 1.15

Button {
    id: control
    
    
    property var theme: ThemeManager.currentTheme
    property color primaryColor: "#007acc"
    property color primaryHoverColor: "#0056b3"
    property color secondaryColor: theme.cardBackground || "#f8f9fa"
    property color secondaryHoverColor: theme.fieldBackground || "#e9ecef"
    property color textColor: "#ffffff"
    property color secondaryTextColor: theme.textColor || "#666666"
    property color dangerColor: "#dc3545"
    property color dangerHoverColor: "#c82333"
    
    
    property string variant: "primary"
    
    
    property int borderRadius: 4
    
    implicitWidth: 100
    implicitHeight: 36
    
    contentItem: Text {
        text: control.text
        color: {
            if (!control.enabled) {
                
                if (variant === "primary") return "#999999"
                return "#999999"
            }
            if (variant === "primary") return textColor
            if (variant === "danger") {
                
                return (control.down || control.hovered) ? textColor : (secondaryTextColor || "#666666")
            }
            if (variant === "secondary") return secondaryTextColor
            if (variant === "ghost") return primaryColor
            if (variant === "outline") return secondaryTextColor
            return textColor
        }
        font.pixelSize: 12
        font.bold: variant === "primary" || (variant === "danger" && (control.down || control.hovered))
        horizontalAlignment: Text.AlignHCenter
        verticalAlignment: Text.AlignVCenter
        elide: Text.ElideRight
    }
    
    background: Rectangle {
        implicitWidth: 100
        implicitHeight: 36
        opacity: control.enabled ? 1.0 : 0.6
        radius: borderRadius
        
        color: {
            if (!control.enabled) {
                
                if (variant === "primary") return "#d0d0d0"
                return "transparent"
            }
            if (variant === "primary") return control.down || control.hovered ? primaryHoverColor : primaryColor
            if (variant === "danger") {
                
                return (control.down || control.hovered) ? dangerHoverColor : "transparent"
            }
            if (variant === "secondary") return control.down || control.hovered ? secondaryHoverColor : secondaryColor
            if (variant === "ghost") return control.down || control.hovered ? "#f0f0f0" : "transparent"
            if (variant === "outline") return "transparent"
            return primaryColor
        }
        
        border.width: {
            if (variant === "ghost" || variant === "secondary" || variant === "outline") return 1
            if (variant === "danger") return (control.down || control.hovered) ? 0 : 1
            return 0
        }
        border.color: {
            if (variant === "ghost") return primaryColor
            if (variant === "danger") {
                
                return (control.down || control.hovered) ? "transparent" : dangerColor
            }
            if (variant === "outline") {
                if (!control.enabled) return (theme.borderColor || "#cccccc") + "80"
                return theme.borderColor || "#cccccc"
            }
            return theme.borderColor
        }
    }
    
    MouseArea {
        anchors.fill: parent
        cursorShape: Qt.PointingHandCursor
        onPressed: mouse.accepted = false
    }
}
