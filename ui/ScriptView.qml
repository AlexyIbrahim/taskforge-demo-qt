import QtQuick 2.15
import QtQuick.Controls 2.15
import QtQuick.Layouts

Item {
    width: parent.width
    height: 100

    Rectangle {
        id: background
        color: "#EBEBEB"
        width: parent.width
        height: parent.height
        radius: constants.radius

        MouseArea {
            anchors.fill: parent
            onClicked: {
            }
            onDoubleClicked: {
                console.log("Double clicked")
            }
        }

        RowLayout {
            id: mainRowLayout
            width: parent.width
            Layout.fillWidth: true
            Layout.fillHeight: true
            Layout.alignment: Qt.AlignVCenter

            Layout.leftMargin: constants.padding
            Layout.rightMargin: constants.padding
            Layout.topMargin: constants.padding
            Layout.bottomMargin: constants.padding

            ColumnLayout {
                id: columnLayout
                
                Layout.fillWidth: true

                Layout.fillHeight: true
                Layout.topMargin: constants.padding
                Layout.bottomMargin: constants.padding
                Layout.alignment: Qt.AlignVCenter
                

                RowLayout {
                    Layout.fillWidth: true
                    Layout.preferredHeight: 30
                    Layout.leftMargin: constants.padding + 2
                    

                    Text {
                        id: title
                        text: model.title
                        font.bold: true
                        font.pointSize: constants.defaultFontSize
                        verticalAlignment: Text.AlignVCenter
                        horizontalAlignment: Text.AlignLeft
                    }
                }
                RowLayout {
                    Layout.fillWidth: true
                    Layout.preferredHeight: 20
                    Layout.leftMargin: constants.padding + 2
                    

                    Text {
                        id: path
                        text: model.path
                        font.bold: false
                        font.italic: true
                        font.pointSize: constants.smallFontSize
                        verticalAlignment: Text.AlignVCenter
                        horizontalAlignment: Text.AlignLeft
                    }
                }
                RowLayout {
                    Layout.fillWidth: true
                    Layout.preferredHeight: 20
                    Layout.leftMargin: constants.padding + 2
                    

                    Text {
                        id: location
                        text: "Location: " + model.location
                        font.bold: false
                        font.italic: true
                        font.pointSize: constants.smallFontSize
                        verticalAlignment: Text.AlignVCenter
                        horizontalAlignment: Text.AlignLeft
                    }
                }

                
                
                
                

                
                
                
                
                

                
                
                
                

                
                
                
                
                
                
                
                
                
                
                
                
                

            }

            ColumnLayout {
                id: columnLayout2
                Layout.preferredWidth: 40
                Layout.fillHeight: true
                Layout.alignment: Qt.AlignVCenter
                
                

                RowLayout {
                    Layout.preferredWidth: 35
                    Layout.preferredHeight: 35

                    Layout.alignment: Qt.AlignVCenter


                    
                    Button {
                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        icon.width: 30
                        icon.height: 30
                        icon.color: "black"
                        icon.source: "qrc:/images/play-button-arrowhead.png"

                        onClicked: function() {
                            tfUtils.runScript(model.data)
                        }
                    }
                }

                RowLayout {
                    Layout.preferredWidth: 35
                    Layout.preferredHeight: 35

                    Layout.alignment: Qt.AlignVCenter


                    
                    Button {
                        Layout.preferredWidth: 35
                        Layout.preferredHeight: 35
                        icon.width: 30
                        icon.height: 30
                        icon.color: "black"
                        icon.source: "qrc:/images/pencil.png"

                        onClicked: function() {
                            tfUtils.runScript(model.data)
                        }
                    }
                }
            }
        }
    }
}
