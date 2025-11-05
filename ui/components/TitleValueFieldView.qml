import QtQuick 2.15
import QtQuick.Controls
import QtQuick.Layouts

LayoutItemProxy {
    id: root
    visible: true

    
    
    
    
    

    property alias titleText: titleText
    property alias valueFieldLoader: valueFieldLoader

    property string title: "n/a"
    property string fieldType: "TextField"

    RowLayout {
        id: row
        spacing: constants.interItemSpacing
        width: parent.width
        height: parent.height
        Layout.alignment: Qt.AlignVCenter


        Text {
            id: titleText
            Layout.preferredWidth: 60
            Layout.fillHeight: true
            text: root.title
            font.bold: true
            verticalAlignment: Text.AlignVCenter
            horizontalAlignment: Text.AlignRight

            
            
            
            
            
            
            
            
            
            
        }

        Loader {
            id: valueFieldLoader

            Layout.alignment: Qt.AlignVCenter
            Layout.leftMargin: constants.interItemSpacing
            Layout.fillWidth: true
            Layout.fillHeight: true
            Layout.rightMargin: 20
            Layout.topMargin: 8
            Layout.bottomMargin: 8

            sourceComponent: {
                if (root.fieldType === "TextField") {
                    return textFieldComponent
                } else if (root.fieldType === "Text") {
                    return textComponent
                }
            }
        }

        Component {
            id: textFieldComponent

            TextField {
                id: valueTextField
                text: ""
                font.pointSize: constants.defaultFontSize
                horizontalAlignment: TextInput.AlignLeft
                verticalAlignment: TextInput.AlignVCenter
                placeholderText: ""
                color: constants.defaultTextColor
                selectedTextColor: constants.selectedTextColor
                selectionColor: constants.selectionColor
                
                background: Rectangle {
                    color: "white"
                    radius: 2
                    
                    border.color: "black"
                    
                }
                cursorDelegate: Rectangle {
                    width: 2
                    height: height
                    color: "black"
                }
            }
        }

        Component {
            id: textComponent

            Text {
                text: "Some Text"
                color: constants.faintTextColor
                horizontalAlignment: TextInput.AlignLeft
                verticalAlignment: TextInput.AlignVCenter
            }
        }


    }
}


