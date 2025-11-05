import QtQuick 2.15
import QtQuick.Controls 2.15

Item {
    id: windowShortcuts
    
    
    property var targetWindow
    
    
    Shortcut {
        sequence: StandardKey.Close  
        onActivated: {
            if (targetWindow) {
                targetWindow.close()
            }
        }
    }
    
    
    Shortcut {
        sequence: "Esc"
        onActivated: {
            if (targetWindow) {
                targetWindow.close()
            }
        }
    }
}
