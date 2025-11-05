import TaskForge 1.0
import QtQuick 2.15
import QtQuick.Controls 2.15
import QtQuick.Layouts 1.15
import QtQuick.Dialogs
import "../helpers"

Popup {
    id: parameterPopup
    
    width: 600
    height: 500
    anchors.centerIn: Overlay.overlay
    modal: true
    dim: true
    closePolicy: Popup.CloseOnEscape | Popup.CloseOnPressOutside
    
    property var scriptModel: null
    property var parameterValues: ({})
    property bool allRequiredFieldsFilled: false
    
    signal accepted(var parameters)
    signal rejected()
    
    
    property var theme: ThemeManager.currentTheme
    
    
    Overlay.modal: Rectangle {
        color: "#80000000"
    }
    
    function open() {
        if (!scriptModel) {
            console.error("No script model provided to parameter popup")
            return
        }
        
        parameterValues = {}
        loadParameterInputs()
        parameterPopup.visible = true
    }
    
    function loadParameterInputs() {
        parameterListModel.clear()
        
        if (!scriptModel) return
        
        var params = scriptModel.getParameterDefinitions()
        for (var i = 0; i < params.length; i++) {
            var param = params[i]
            parameterListModel.append({
                "paramName": param.name,
                "paramType": param.type,
                "paramDescription": param.description,
                "paramRequired": param.required,
                "paramDefault": param.default || "",
                "paramValue": param.default || ""
            })
        }
        
        checkRequiredFields()
    }
    
    function checkRequiredFields() {
        for (var i = 0; i < parameterListModel.count; i++) {
            var item = parameterListModel.get(i)
            if (item.paramRequired && (!item.paramValue || item.paramValue === "")) {
                allRequiredFieldsFilled = false
                return
            }
        }
        allRequiredFieldsFilled = true
    }
    
    function validateAndAccept() {
        for (var i = 0; i < parameterListModel.count; i++) {
            var item = parameterListModel.get(i)
            if (item.paramRequired && !item.paramValue) {
                errorText.text = `Required parameter "${item.paramName}" is missing`
                errorText.visible = true
                return
            }
        }
        
        var params = {}
        for (var i = 0; i < parameterListModel.count; i++) {
            var item = parameterListModel.get(i)
            var value = item.paramValue
            
            if (item.paramType === "int") {
                value = parseInt(value) || 0
            } else if (item.paramType === "bool") {
                value = (value === "true" || value === true)
            }
            
            params[item.paramName] = value
        }
        
        accepted(params)
        parameterPopup.close()
    }
    
    Rectangle {
        anchors.fill: parent
        color: theme.backgroundColor
        radius: theme.radiusMd
        
        ColumnLayout {
            anchors.fill: parent
            anchors.margins: theme.spacingMd
            spacing: theme.spacingMd
            
            
            Rectangle {
                Layout.fillWidth: true
                height: 60
                color: theme.cardBackground
                radius: theme.radiusMd
                border.color: theme.borderColor
                border.width: 1
                
                RowLayout {
                    anchors.fill: parent
                    anchors.margins: theme.spacingMd
                    
                    Rectangle {
                        width: 4
                        height: 24
                        color: theme.accentColor
                        radius: 2
                    }
                    
                    Text {
                        text: "Run Script: " + (scriptModel ? scriptModel.alias : "")
                        font.pixelSize: theme.fontSizeLg
                        font.bold: true
                        color: theme.textColor
                    }
                }
            }
            
            
            Text {
                id: errorText
                Layout.fillWidth: true
                visible: false
                text: ""
                color: "#dc3545"
                font.pixelSize: theme.fontSizeMd
                wrapMode: Text.WordWrap
            }
            
            
            ScrollView {
                Layout.fillWidth: true
                Layout.fillHeight: true
                clip: true
                
                ColumnLayout {
                    width: parent.width
                    spacing: theme.spacingMd
                    
                    Repeater {
                        model: ListModel {
                            id: parameterListModel
                        }
                        
                        delegate: Rectangle {
                            Layout.fillWidth: true
                            height: column.implicitHeight + theme.spacingMd * 2
                            color: theme.cardBackground
                            radius: theme.radiusSm
                            border.color: theme.borderColor
                            border.width: 1
                            
                            ColumnLayout {
                                id: column
                                anchors.fill: parent
                                anchors.margins: theme.spacingMd
                                spacing: theme.spacingSm
                                
                                
                                Text {
                                    text: paramName + (paramRequired ? " *" : "")
                                    font.pixelSize: theme.fontSizeMd
                                    font.bold: true
                                    color: theme.textColor
                                }
                                
                                
                                Loader {
                                    id: inputLoader
                                    Layout.fillWidth: true
                                    
                                    property var delegateData: {
                                        return {
                                            "paramName": paramName,
                                            "paramType": paramType,
                                            "paramDefault": paramDefault,
                                            "paramValue": paramValue
                                        }
                                    }
                                    property int delegateIndex: index
                                    
                                    sourceComponent: {
                                        if (paramType === "bool") {
                                            return boolInputComponent
                                        } else if (paramType === "file" || paramType === "directory") {
                                            return fileInputComponent
                                        } else {
                                            return textInputComponent
                                        }
                                    }
                                    
                                    onLoaded: {
                                        if (item.text !== undefined) {
                                            item.text = paramValue
                                        } else if (item.checked !== undefined) {
                                            item.checked = (paramValue === "true" || paramValue === true)
                                        }
                                    }
                                }
                                
                                
                                Text {
                                    text: paramDescription
                                    font.pixelSize: theme.fontSizeSm
                                    color: theme.secondaryTextColor
                                    visible: paramDescription !== ""
                                    wrapMode: Text.WordWrap
                                    Layout.fillWidth: true
                                }
                            }
                        }
                    }
                }
            }
            
            
            RowLayout {
                Layout.fillWidth: true
                Layout.alignment: Qt.AlignRight
                spacing: theme.spacingSm
                
                Button {
                    text: "Cancel"
                    background: Rectangle {
                        color: theme.buttonSecondaryBackground
                        radius: theme.radiusSm
                        border.color: theme.buttonSecondaryBorder
                        border.width: 1
                    }
                    contentItem: Text {
                        text: parent.text
                        color: theme.buttonSecondaryText
                        font.pixelSize: theme.fontSizeMd
                        horizontalAlignment: Text.AlignHCenter
                        verticalAlignment: Text.AlignVCenter
                    }
                    onClicked: {
                        rejected()
                        parameterPopup.close()
                    }
                }
                
                Button {
                    text: "▶ Run Script"
                    enabled: allRequiredFieldsFilled
                    opacity: allRequiredFieldsFilled ? 1.0 : 0.5
                    background: Rectangle {
                        color: allRequiredFieldsFilled ? theme.buttonPrimaryBackground : theme.buttonSecondaryBackground
                        radius: theme.radiusSm
                        border.color: allRequiredFieldsFilled ? theme.buttonPrimaryBorder : theme.buttonSecondaryBorder
                        border.width: 1
                    }
                    contentItem: Text {
                        text: parent.text
                        color: allRequiredFieldsFilled ? theme.buttonPrimaryText : theme.buttonSecondaryText
                        font.pixelSize: theme.fontSizeMd
                        font.bold: true
                        horizontalAlignment: Text.AlignHCenter
                        verticalAlignment: Text.AlignVCenter
                    }
                    onClicked: validateAndAccept()
                }
            }
        }
    }
    
    
    Component {
        id: textInputComponent
        
        TextField {
            property var data: inputLoader.delegateData
            property int idx: inputLoader.delegateIndex
            
            placeholderText: data.paramDefault || "Enter " + data.paramName
            color: theme.textColor
            onTextChanged: {
                parameterListModel.setProperty(idx, "paramValue", text)
                checkRequiredFields()
            }
            background: Rectangle {
                color: theme.editableFieldBackground
                border.color: theme.editableFieldBorder
                border.width: 1
                radius: theme.radiusSm
            }
        }
    }
    
    Component {
        id: boolInputComponent
        
        CheckBox {
            property var data: inputLoader.delegateData
            property int idx: inputLoader.delegateIndex
            
            text: "Enable " + data.paramName
            checked: data.paramDefault === "true" || data.paramDefault === true
            onCheckedChanged: {
                parameterListModel.setProperty(idx, "paramValue", checked)
                checkRequiredFields()
            }
        }
    }
    
    Component {
        id: fileInputComponent
        
        RowLayout {
            property var data: inputLoader.delegateData
            property int idx: inputLoader.delegateIndex
            
            spacing: theme.spacingSm
            
            TextField {
                id: fileField
                Layout.fillWidth: true
                placeholderText: data.paramDefault || "Select " + data.paramType
                color: theme.textColor
                onTextChanged: {
                    parameterListModel.setProperty(idx, "paramValue", text)
                    checkRequiredFields()
                }
                background: Rectangle {
                    color: theme.editableFieldBackground
                    border.color: theme.editableFieldBorder
                    border.width: 1
                    radius: theme.radiusSm
                }
            }
            
            Button {
                text: "📁"
                onClicked: {
                    if (data.paramType === "file") {
                        filePickerDialog.currentIndex = idx
                        filePickerDialog.open()
                    } else {
                        folderPickerDialog.currentIndex = idx
                        folderPickerDialog.open()
                    }
                }
            }
        }
    }
    
    
    FileDialog {
        id: filePickerDialog
        property int currentIndex: -1
        
        onAccepted: {
            if (currentIndex >= 0) {
                var path = selectedFile.toString().replace("file://", "")
                parameterListModel.setProperty(currentIndex, "paramValue", path)
            }
        }
    }
    
    
    FolderDialog {
        id: folderPickerDialog
        property int currentIndex: -1
        
        onAccepted: {
            if (currentIndex >= 0) {
                var path = selectedFolder.toString().replace("file://", "")
                parameterListModel.setProperty(currentIndex, "paramValue", path)
            }
        }
    }
}

