import QtQuick 6.2
import Qt.labs.platform 1.1

FileDialog {
    id: fileDialog
    nameFilters: ["Shell scripts (*.sh)", "Python scripts (*.py)"]

    signal fileChosen(string fileUrl)
    signal dialogRejected

    onAccepted: {
        console.log("[FileDialog] You selected: " + fileDialog.file)
        fileChosen(fileDialog.file)
    }
    onRejected: {
        dialogRejected()
    }
}
