import TaskForge 1.0
import QtQuick 2.15
import QtQuick.Controls 2.15
import QtQuick.Layouts 1.15

Rectangle {
    id: statusBar
    height: 40
    
    
    property bool isDarkMode: ThemeManager.currentMode === ThemeManager.Dark
    property color backgroundColor: isDarkMode ? "#2A2A2A" : "#F5F5F5"
    property color borderColor: isDarkMode ? "#404040" : "#E0E0E0"
    property color textColor: isDarkMode ? "#E0E0E0" : "#757575"
    property color secondaryTextColor: isDarkMode ? "#B0B0B0" : "#757575"
    
    color: backgroundColor
    border.color: borderColor
    border.width: 1
    
    property int totalScripts: 0
    property int runningScripts: 0
    property int scheduledScripts: 0
    property string lastUpdate: ""
    
    RowLayout {
        anchors.fill: parent
        anchors.margins: 12
        spacing: 16
        
        Row {
            spacing: 4
            
            Text {
                text: "📄"
                font.pixelSize: 14
            }
            
            Text {
                text: totalScripts + " scripts"
                font.pixelSize: 12
                color: textColor
            }
        }
        
        Row {
            spacing: 4
            visible: runningScripts > 0
            
            Text {
                text: "▶"
                font.pixelSize: 14
                color: "#4CAF50"
            }
            
            Text {
                text: runningScripts + " running"
                font.pixelSize: 12
                color: "#4CAF50"
            }
        }
        
        Row {
            spacing: 4
            visible: scheduledScripts > 0
            
            Text {
                text: "⏰"
                font.pixelSize: 14
                color: "#FF9800"
            }
            
            Text {
                text: scheduledScripts + " scheduled"
                font.pixelSize: 12
                color: "#FF9800"
            }
        }
        
        Item { Layout.fillWidth: true }
        
        
        Row {
            spacing: 4
            visible: typeof EventManager !== 'undefined'
            
            Text {
                text: "⚡"
                font.pixelSize: 10
            }
            
            Text {
                text: (typeof EventManager !== 'undefined' ? EventManager.getActiveTriggerCount() : 0) + " triggers"
                font.pixelSize: 11
                color: secondaryTextColor
            }
        }
        
        
        Row {
            spacing: 4
            visible: typeof systemTrayManager !== 'undefined' && systemTrayManager.isTrayIconVisible()
            
            Rectangle {
                width: 6
                height: 6
                radius: 3
                color: "#4CAF50"
                anchors.verticalCenter: parent.verticalCenter
            }
            
            Text {
                text: "Background"
                font.pixelSize: 11
                color: secondaryTextColor
            }
        }
        
        
        Row {
            spacing: 4
            Layout.alignment: Qt.AlignVCenter
            
            Rectangle {
                width: 6
                height: 6
                radius: 3
                color: typeof tfUtils !== 'undefined' && tfUtils.isDatabaseConnected() ? "#4CAF50" : "#F44336"
                anchors.verticalCenter: parent.verticalCenter
            }
            
            Text {
                text: "DB"
                font.pixelSize: 11
                color: secondaryTextColor
            }
        }
        
        
        Row {
            spacing: 4
            
            Text {
                text: "💾"
                font.pixelSize: 10
            }
            
            Text {
                text: typeof memoryMonitor !== 'undefined' ? memoryMonitor.memoryUsage : "0 MB"
                font.pixelSize: 11
                color: secondaryTextColor
            }
        }
        
        Text {
            text: "Last update: " + lastUpdate
            font.pixelSize: 11
            color: secondaryTextColor
        }
    }
    
    
    Timer {
        interval: 5000  
        running: true
        repeat: true
        onTriggered: {
            if (typeof memoryMonitor !== 'undefined') {
                memoryMonitor.updateMemoryUsage()
            }
        }
    }
    
    Component.onCompleted: {
        
        if (typeof memoryMonitor !== 'undefined') {
            memoryMonitor.updateMemoryUsage()
        }
    }
}

