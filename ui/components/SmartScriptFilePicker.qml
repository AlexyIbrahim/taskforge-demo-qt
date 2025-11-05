import QtQuick 2.15
import QtQuick.Controls 2.15
import QtQuick.Layouts 1.15
import "../helpers"

Item {
    id: smartFilePicker
    
    
    anchors.fill: parent
    
    
    property alias theme: _themeManager.currentTheme
    
    
    property color primary: "#007acc"
    property color primaryHover: "#005a9e"
    property color background: "#ffffff"
    property color backgroundSecondary: "#f8f9fa"
    property color backgroundTertiary: "#e9ecef"
    property color textPrimary: "#212529"
    property color textInverse: "#ffffff"
    property color border: "#dee2e6"
    property int radiusSm: 4
    property int radiusMd: 8
    property int spacingXs: 4
    property int spacingSm: 8
    property int spacingMd: 16
    property int fontSizeMd: 14
    property int fontSizeLg: 16
    property string fontFamily: "SF Pro Display, -apple-system, BlinkMacSystemFont, 'Segoe UI', Roboto, sans-serif"
    
    signal fileSelected(string path)
    signal manualEntryRequested()
    
    function open() {
        
        console.log("SmartScriptFilePicker.open() called")
        console.log("addScriptPopup object:", addScriptPopup)
        console.log("addScriptPopup.visible:", addScriptPopup.visible)
        addScriptPopup.open()
        console.log("addScriptPopup.open() called")
        console.log("addScriptPopup.visible after open:", addScriptPopup.visible)
    }
    
    function hide() {
        addScriptPopup.close()
    }
    
    
    QtObject {
        id: _themeManager
        property var currentTheme: smartFilePicker
    }
    
    
    Component.onCompleted: {
        console.log("SmartScriptFilePicker component loaded")
        
        
        
        
        
    }
    
    
    Popup {
        id: addScriptPopup
        
        
        x: parent.width - width - 20
        y: 80
        width: 200
        height: 120
        
        
        modal: true
        closePolicy: Popup.CloseOnEscape | Popup.CloseOnPressOutside
        background: Rectangle {
            color: "#FFFFFF"
            radius: 8
            border.color: "#E5E7EB"
            border.width: 1
            
            
            Rectangle {
                anchors.fill: parent
                anchors.margins: -4
                color: "transparent"
                radius: parent.radius + 4
                border.color: "#00000010"
                border.width: 1
                z: -1
            }
        }
        
        
        ColumnLayout {
            anchors.fill: parent
            anchors.margins: 12
            spacing: 8
            
            Button {
                id: pickFileButton
                text: "Pick from File"
                Layout.fillWidth: true
                Layout.preferredHeight: 36
                
                background: Rectangle {
                    color: parent.hovered ? "#0056b3" : "#007acc"
                    radius: 6
                    border.color: "#007acc"
                    border.width: 1
                }
                
                contentItem: RowLayout {
                    spacing: 8
                    
                    Text {
                        text: "📁"
                        font.pixelSize: 16
                        color: "#FFFFFF"
                    }
                    
                    Text {
                        text: parent.parent.text
                        font.pixelSize: 14
                        font.family: "SF Pro Display, -apple-system, BlinkMacSystemFont, 'Segoe UI', Roboto, sans-serif"
                        color: "#FFFFFF"
                        Layout.fillWidth: true
                    }
                }
                
                onClicked: {
                    addScriptPopup.close()
                    myFileDialog.open()
                }
            }
            
            Button {
                id: manualEntryButton
                text: "Manual Entry"
                Layout.fillWidth: true
                Layout.preferredHeight: 36
                
                background: Rectangle {
                    color: parent.hovered ? "#F3F4F6" : "#F9FAFB"
                    radius: 6
                    border.color: "#D1D5DB"
                    border.width: 1
                }
                
                contentItem: RowLayout {
                    spacing: 8
                    
                    Text {
                        text: "✏️"
                        font.pixelSize: 16
                        color: "#374151"
                    }
                    
                    Text {
                        text: parent.parent.text
                        font.pixelSize: 14
                        font.family: "SF Pro Display, -apple-system, BlinkMacSystemFont, 'Segoe UI', Roboto, sans-serif"
                        color: "#374151"
                        Layout.fillWidth: true
                    }
                }
                
                onClicked: {
                    addScriptPopup.close()
                    manualEntryRequested()
                }
            }
        }
    }
    
    
    MyFileDialog {
        id: myFileDialog
        onFileChosen: function(chosenFileUrl) {
            fileSelected(chosenFileUrl)
        }
        onDialogRejected: function() {
            
        }
    }
}
