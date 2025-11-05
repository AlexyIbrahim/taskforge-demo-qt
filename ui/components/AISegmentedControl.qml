import TaskForge 1.0
import QtQuick 2.15
import QtQuick.Controls 2.15
import QtQuick.Layouts 1.15

Rectangle {
    id: control
    
    
    property var theme: ThemeManager.currentTheme
    property color borderColor: enabled ? "#007acc" : (theme.secondaryTextColor || "#999999")
    property color selectedColor: enabled ? "#007acc" : (theme.secondaryTextColor || "#999999")
    property color textColor: enabled ? (theme.textColor || "#000000") : (theme.secondaryTextColor || "#999999")
    property color selectedTextColor: enabled ? "#ffffff" : "#ffffff"
    property color hoverColor: enabled ? (theme.fieldBackground || "#f0f0f0") : "transparent"
    
    
    property var segments: []  
    property int currentIndex: 0
    property int segmentHeight: 32
    
    
    signal segmentClicked(int index, string value)
    
    
    property int segmentWidth: segments.length > 0 ? width / segments.length : 0
    
    implicitHeight: segmentHeight
    color: "transparent"
    border.color: borderColor
    border.width: 1
    radius: 4
    
    Row {
        anchors.fill: parent
        spacing: 0
        
        Repeater {
            model: control.segments
            
            Rectangle {
                width: control.segmentWidth
                height: control.segmentHeight
                clip: true
                
                property bool isSelected: index === control.currentIndex
                property bool isHovered: segmentMouseArea.containsMouse
                property bool isFirstSegment: index === 0
                property bool isLastSegment: index === control.segments.length - 1
                
                color: "transparent"
                
                
                Rectangle {
                    anchors.fill: parent
                    anchors.leftMargin: parent.isFirstSegment ? 0 : -parent.radius
                    anchors.rightMargin: parent.isLastSegment ? 0 : -parent.radius
                    radius: 4
                    color: parent.isSelected ? selectedColor : (parent.isHovered ? hoverColor : "transparent")
                }
                
                
                Rectangle {
                    visible: index > 0
                    width: 1
                    height: parent.height
                    color: borderColor
                    anchors.left: parent.left
                }
                
                Text {
                    anchors.centerIn: parent
                    text: modelData
                    color: parent.isSelected ? selectedTextColor : textColor
                    font.pixelSize: 12
                    font.bold: parent.isSelected
                }
                
                MouseArea {
                    id: segmentMouseArea
                    anchors.fill: parent
                    hoverEnabled: true
                    cursorShape: Qt.PointingHandCursor
                    
                    onClicked: {
                        control.currentIndex = index
                        control.segmentClicked(index, modelData)
                    }
                }
            }
        }
    }
}

