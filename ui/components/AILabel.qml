import TaskForge 1.0
import QtQuick 2.15

Text {
    id: control
    
    
    property var theme: (typeof ThemeManager !== 'undefined' && ThemeManager.currentTheme) ? ThemeManager.currentTheme : {
        labelColor: "#666666",
        textColor: "#000000"
    }
    property color textColor: theme.labelColor || theme.textColor || "#000000"
    
    
    property string variant: "body" 
    
    color: textColor
    
    font.pixelSize: {
        switch(variant) {
            case "heading": return 20
            case "subheading": return 16
            case "body": return 14
            case "caption": return 12
            case "small": return 11
            default: return 14
        }
    }
    
    font.bold: variant === "heading" || variant === "subheading"
    
    wrapMode: Text.WordWrap
    elide: Text.ElideRight
}

