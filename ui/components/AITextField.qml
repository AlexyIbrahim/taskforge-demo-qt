import TaskForge 1.0
import QtQuick 2.15
import QtQuick.Controls 2.15

TextField {
    id: control
    
    
    property var theme: (typeof ThemeManager !== 'undefined' && ThemeManager.currentTheme) ? ThemeManager.currentTheme : {
        editableFieldBackground: "#ffffff",
        editableFieldBorder: "#cccccc",
        textColor: "#000000",
        secondaryTextColor: "#999999",
        fieldBackground: "#f5f5f5"
    }
    property color backgroundColor: theme.editableFieldBackground || "#ffffff"
    property color borderColor: theme.editableFieldBorder || "#cccccc"
    property color textColor: theme.textColor || "#000000"
    property color placeholderColor: theme.secondaryTextColor || "#999999"
    property color focusBorderColor: "#007acc"
    
    
    property int borderWidth: 1
    property int borderRadius: 4
    
    color: textColor
    selectByMouse: true
    
    placeholderTextColor: placeholderColor
    
    background: Rectangle {
        color: control.enabled ? backgroundColor : theme.fieldBackground
        border.color: control.activeFocus ? focusBorderColor : borderColor
        border.width: control.activeFocus ? 2 : borderWidth
        radius: borderRadius
        opacity: control.enabled ? 1.0 : 0.6
    }
    
    font.pixelSize: 12
    leftPadding: 12
    rightPadding: 12
    topPadding: 8
    bottomPadding: 8
}

