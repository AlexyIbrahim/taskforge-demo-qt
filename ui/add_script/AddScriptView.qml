import QtQuick 2.15
import QtQuick.Controls
import QtQuick.Layouts
import "../components"

Window {
    id: addScriptWindow
    width: 900
    height: 600
    visible: true
    title: "Add Script"

    property var key1Value: key1

    
    WindowShortcuts {
        targetWindow: addScriptWindow
    }

    SplitView {
        id: splitView
        orientation: Qt.Horizontal
        anchors.fill: parent

        

        Rectangle {
            SplitView.preferredWidth: parent.width * 0.5 
            height: parent.height
            Column {
                spacing: 10
                width: parent.width
                height: parent.height

                SplitView {
                    orientation: Qt.Vertical
                    width: parent.width
                    height: parent.height

                    TextInput {
                        id: textInput
                        width: parent.width
                        SplitView.fillHeight: true
                        text: constants.emptyScriptText
                        font.pixelSize: 12
                        color: constants.placeholderColor
                        topPadding: constants.padding
                        leftPadding: constants.padding
                        rightPadding: constants.padding
                        bottomPadding: constants.padding
                    }

                    GroupBox {
                        title: "Output"
                        width: parent.width
                        SplitView.preferredHeight: parent.width * 0.2
                        


                        
                        background: Rectangle {
                            
                        }

                        TextInput {
                            id: textInput2
                            anchors.fill: parent
                            text: ""
                            font.pixelSize: 12
                            readOnly: true
                        }
                    }
                }
            }
        }

        Rectangle {
            color: "lightgreen"
            SplitView.preferredWidth: parent.width * 0.5
            height: parent.height

            GroupBox {
                title: "Info"
                width: parent.width
                height: parent.height
                

                background: Rectangle {
                    color: "lightgrey"
                }

                ColumnLayout {
                    id: col
                    
                    width: parent.width

                    

                    TitleValueFieldView {
                        fieldType: "TextField"
                        title: "Launch Command"
                        Layout.preferredWidth: parent.width
                        Layout.preferredHeight: 45
                        titleText.Layout.preferredWidth: 120
                    }

                    TitleValueFieldView {
                        fieldType: "Text"
                        title: "Path"
                        Layout.preferredWidth: parent.width
                        Layout.preferredHeight: 45
                        titleText.Layout.preferredWidth: 120
                    }

                    TitleValueFieldView {
                        fieldType: "TextField"
                        title: "Alias"
                        Layout.preferredWidth: parent.width
                        Layout.preferredHeight: 45
                        titleText.Layout.preferredWidth: 120
                    }

                    TitleValueFieldView {
                        fieldType: "Text"
                        title: "Language"
                        Layout.preferredWidth: parent.width
                        Layout.preferredHeight: 45
                        titleText.Layout.preferredWidth: 120
                    }

                    TitleValueFieldView {
                        fieldType: "Text"
                        title: "Location"
                        Layout.preferredWidth: parent.width
                        Layout.preferredHeight: 45
                        titleText.Layout.preferredWidth: 120
                    }
                }

                
                
                
                
                
                
            }

        }
    }
}
