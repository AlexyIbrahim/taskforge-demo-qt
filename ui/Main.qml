import QtQuick
import "helpers"

MyFileDialog {
    id: myfileDialog
    visible: false
    onFileChosen: function(chosenFileUrl) {
        tfUtils.receiveFilePath(chosenFileUrl)
    }
    onDialogRejected: function() {

    }
}

