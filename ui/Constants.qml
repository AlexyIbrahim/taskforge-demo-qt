pragma Singleton
import QtQuick 6.2

QtObject {
    readonly property int width: 1000
    readonly property int height: 700

    readonly property int subview_width: 640
    readonly property int subview_height: 480

    
    

    property string relativeFontDirectory: "fonts"

    
    readonly property font font: Qt.font({
                                             family: Qt.application.font.family,
                                             pixelSize: Qt.application.font.pixelSize
                                         })
    readonly property font largeFont: Qt.font({
                                                  family: Qt.application.font.family,
                                                  pixelSize: Qt.application.font.pixelSize * 1.6
                                              })

    readonly property color backgroundColor: "#EAEAEA"


    
    
    

    readonly property int padding: 8
}
