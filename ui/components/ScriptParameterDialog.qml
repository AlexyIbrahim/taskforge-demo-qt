



import TaskForge 1.0
import QtQuick 2.15
import QtQuick.Controls 2.15
import QtQuick.Layouts 1.15
import QtQuick.Dialogs
import "../helpers"

Window {
    id: parameterDialog
    
    width: 600
    height: 500
    minimumWidth: 500
    minimumHeight: 400
    modality: Qt.ApplicationModal
    title: "Run Script"
    visible: false
    
    property var scriptModel: null
    property var parameterValues: ({})
    
    signal accepted(var parameters)
    signal rejected()
    
    
    property var theme: ThemeManager.currentTheme
    
    function open() {
        if (!scriptModel) {
            console.error("No script model provided to parameter dialog")
            return
        }
        
        
        parameterValues = {}
        
        
        loadParameterInputs()
        
        visible = true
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
        visible = false
    }
    
    Rectangle {
        anchors.fill: parent
        color: theme.backgroundColor
        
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
                        parameterDialog.visible = false
                    }
                }
                
                Button {
                    text: "Run Script"
                    background: Rectangle {
                        color: theme.buttonPrimaryBackground
                        radius: theme.radiusSm
                        border.color: theme.buttonPrimaryBorder
                        border.width: 1
                    }
                    contentItem: Text {
                        text: parent.text
                        color: theme.buttonPrimaryText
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
            placeholderText: paramDefault || "Enter " + paramName
            color: theme.textColor
            onTextChanged: parameterListModel.setProperty(index, "paramValue", text)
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
            text: "Enable " + paramName
            checked: paramDefault === "true" || paramDefault === true
            onCheckedChanged: parameterListModel.setProperty(index, "paramValue", checked)
        }
    }
    
    Component {
        id: fileInputComponent
        
        RowLayout {
            spacing: theme.spacingSm
            
            TextField {
                id: fileField
                Layout.fillWidth: true
                placeholderText: paramDefault || "Select " + paramType
                color: theme.textColor
                onTextChanged: parameterListModel.setProperty(index, "paramValue", text)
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
                    if (paramType === "file") {
                        filePickerDialog.currentIndex = index
                        filePickerDialog.open()
                    } else {
                        folderPickerDialog.currentIndex = index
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

