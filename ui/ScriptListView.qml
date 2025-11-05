import QtQuick 2.15
import TaskForge

Item {
    anchors.fill: parent

    
    property alias listView: listView

    ListView {
        id: listView
        anchors.fill: parent
        model: scriptViewDataModel
        delegate: ScriptView {

        }
        
    }
}
