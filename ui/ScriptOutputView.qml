import QtQuick 2.15
import QtQuick.Controls 2.15
import QtQuick.Layouts 1.15
import TaskForge

Item {
    id: outputView
    width: 800
    height: 600
    
    property string scriptPath: ""
    property string scriptOutput: ""
    property bool isRunning: false
    
    Rectangle {
        anchors.fill: parent
        color: "#F8F9FA"
        border.color: "#E0E0E0"
        border.width: 1
        radius: 8
        
        ColumnLayout {
            anchors.fill: parent
            anchors.margins: 16
            spacing: 12
            
            
            RowLayout {
                Layout.fillWidth: true
                
                Text {
                    text: "Script Output"
                    font.pixelSize: 20
                    font.bold: true
                    color: "#333333"
                }
                
                Text {
                    text: scriptPath
                    font.pixelSize: 12
                    color: "#666666"
                    elide: Text.ElideMiddle
                    Layout.fillWidth: true
                    Layout.leftMargin: 16
                }
                
                
                Rectangle {
                    width: 12
                    height: 12
                    radius: 6
                    color: isRunning ? "#4CAF50" : "#9E9E9E"
                    
                    Text {
                        anchors.centerIn: parent
                        text: isRunning ? "●" : "○"
                        font.pixelSize: 8
                        color: "white"
                    }
                }
                
                Text {
                    text: isRunning ? "Running" : "Finished"
                    font.pixelSize: 12
                    color: "#666666"
                }
                
                Item { Layout.preferredWidth: 16 }
                
                
                Row {
                    spacing: 8
                    
                    Button {
                        text: "Copy"
                        font.pixelSize: 12
                        background: Rectangle {
                            color: "#2196F3"
                            radius: 4
                        }
                        contentItem: Text {
                            text: parent.text
                            color: "white"
                            font: parent.font
                            horizontalAlignment: Text.AlignHCenter
                            verticalAlignment: Text.AlignVCenter
                        }
                        onClicked: {
                            
                            console.log("Copy output to clipboard")
                        }
                    }
                    
                    Button {
                        text: "Save"
                        font.pixelSize: 12
                        background: Rectangle {
                            color: "#4CAF50"
                            radius: 4
                        }
                        contentItem: Text {
                            text: parent.text
                            color: "white"
                            font: parent.font
                            horizontalAlignment: Text.AlignHCenter
                            verticalAlignment: Text.AlignVCenter
                        }
                        onClicked: {
                            
                            console.log("Save output to file")
                        }
                    }
                    
                    Button {
                        text: "Close"
                        font.pixelSize: 12
                        background: Rectangle {
                            color: "#F44336"
                            radius: 4
                        }
                        contentItem: Text {
                            text: parent.text
                            color: "white"
                            font: parent.font
                            horizontalAlignment: Text.AlignHCenter
                            verticalAlignment: Text.AlignVCenter
                        }
                        onClicked: {
                            
                            console.log("Close output view")
                        }
                    }
                }
            }
            
            
            ScrollView {
                Layout.fillWidth: true
                Layout.fillHeight: true
                
                TextArea {
                    id: outputTextArea
                    readOnly: true
                    text: scriptOutput
                    font.family: "Monaco"
                    font.pixelSize: 12
                    color: "#333333"
                    selectByMouse: true
                    wrapMode: TextArea.Wrap
                    
                    background: Rectangle {
                        color: "#FFFFFF"
                        radius: 4
                        border.color: "#E0E0E0"
                        border.width: 1
                    }
                    
                    onTextChanged: {
                        
                        if (isRunning) {
                            cursorPosition = length
                        }
                    }
                }
            }
            
            
            RowLayout {
                Layout.fillWidth: true
                
                Text {
                    text: "Lines: " + (scriptOutput.split('\n').length - 1)
                    font.pixelSize: 11
                    color: "#666666"
                }
                
                Text {
                    text: "Characters: " + scriptOutput.length
                    font.pixelSize: 11
                    color: "#666666"
                }
                
                Item { Layout.fillWidth: true }
                
                Text {
                    text: "Last updated: " + new Date().toLocaleTimeString()
                    font.pixelSize: 11
                    color: "#666666"
                }
            }
        }
    }
    
    
    Timer {
        id: autoScrollTimer
        interval: 100
        repeat: true
        running: isRunning
        onTriggered: {
            if (outputTextArea.length > 0) {
                outputTextArea.cursorPosition = outputTextArea.length
            }
        }
    }
}
