import TaskForge 1.0
import QtQuick 2.15
import QtQuick.Controls 2.15
import QtQuick.Layouts 1.15

Button {
    id: control
    
    implicitWidth: 30
    implicitHeight: 30
    
    text: "×"
    font.pixelSize: 18
    
    background: Rectangle {
        color: control.hovered ? "#dc3545" : "#f8f9fa"
        radius: 4
    }
    
    contentItem: Text {
        text: parent.text
        color: control.hovered ? "#ffffff" : "#666666"
        horizontalAlignment: Text.AlignHCenter
        verticalAlignment: Text.AlignVCenter
    }
    
    MouseArea {
        anchors.fill: parent
        cursorShape: Qt.PointingHandCursor
        onPressed: mouse.accepted = false
    }
}

