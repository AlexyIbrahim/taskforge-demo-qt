import TaskForge 1.0
import QtQuick 2.15
import QtQuick.Controls 2.15
import QtQuick.Layouts 1.15
import QtQuick.Dialogs
import "../helpers"

Item {
    id: root
    
    property var scriptModel: null
    property var theme: (typeof ThemeManager !== 'undefined' && ThemeManager.currentTheme) ? ThemeManager.currentTheme : {
        backgroundColor: "#ffffff",
        cardBackground: "#f5f5f5",
        textColor: "#000000",
        labelColor: "#666666",
        borderColor: "#dddddd",
        fieldBackground: "#f9f9f9",
        fieldBorder: "#cccccc",
        editableFieldBackground: "#ffffff",
        editableFieldBorder: "#999999",
        secondaryTextColor: "#888888",
        buttonPrimaryBackground: "#007acc",
        buttonPrimaryText: "#ffffff",
        buttonPrimaryBorder: "#005a9e",
        buttonSecondaryBackground: "#e0e0e0",
        buttonSecondaryText: "#000000",
        buttonSecondaryBorder: "#cccccc",
        fontSizeMd: 14,
        fontSizeLg: 16,
        fontSizeSm: 12,
        spacingMd: 12,
        spacingSm: 8,
        radiusMd: 8,
        radiusSm: 4
    }
    property bool isOpen: false
    property int previewUpdateTrigger: 0  
    
    signal accepted(var parameters)
    signal cancelled()
    
    anchors.fill: parent
    visible: isOpen
    
    
    Shortcut {
        sequence: "Esc"
        enabled: isOpen
        onActivated: {
            cancelled()
            close()
        }
    }
    
    ListModel {
        id: parameterListModel
        
        
        onCountChanged: root.previewUpdateTrigger++
        
        onDataChanged: function(topLeft, bottomRight, roles) {
            root.previewUpdateTrigger++
        }
    }
    
    function open() {
        if (!scriptModel) {
            console.error("No script model provided to parameter panel")
            return
        }
        
        loadParameterInputs()
        isOpen = true
    }
    
    function close() {
        isOpen = false
    }
    
    function loadParameterInputs() {
        parameterListModel.clear()
        
        if (!scriptModel) return
        
        var params = scriptModel.getParameterDefinitions()
        for (var i = 0; i < params.length; i++) {
            var param = params[i]
            
            var initialValue = (param.type === "bool") ? (param.default || "false") : ""
            
            parameterListModel.append({
                "paramName": param.name,
                "paramDisplayName": param.display_name || param.displayName || param.name || "",
                "paramType": param.type,
                "paramDescription": param.description,
                "paramRequired": param.required,
                "paramDefault": param.default || "",
                "paramValue": initialValue
            })
        }
    }
    
    function generateCommandPreview() {
        
        if (!scriptModel) return ""
        
        var launchCmd = scriptModel.launchCommand || ""
        if (!launchCmd) return ""
        
        
        var parts = launchCmd.trim().split(/\s+/)
        if (parts.length === 0) return ""
        
        var interpreter = parts[0] || ""
        var scriptPath = parts[1] || ""
        if (!scriptPath) return ""
        
        
        var scriptName = scriptPath.split('/').pop() || scriptPath
        
        
        var paramDefs = scriptModel.getParameterDefinitions() || []
        if (paramDefs.length === 0) {
            return interpreter + " " + scriptName
        }
        
        
        var paramValues = {}
        for (var i = 0; i < parameterListModel.count; i++) {
            var item = parameterListModel.get(i)
            var paramName = item.paramName
            var value = item.paramValue
            
            
            if (value !== undefined && value !== null && value !== "") {
                if (item.paramType === "bool") {
                    paramValues[paramName] = (value === true || value === "true") ? "true" : "false"
                } else if (item.paramType === "int") {
                    paramValues[paramName] = String(parseInt(value) || 0)
                } else {
                    paramValues[paramName] = String(value)
                }
            } else {
                
                paramValues[paramName] = ""
            }
        }
        
        
        var paramStyle = scriptModel.parameterStyle || "named"
        
        
        var cmd = interpreter + " " + scriptName
        var paramParts = []
        
        if (paramStyle === "positional") {
            
            var sortedParams = []
            for (var j = 0; j < paramDefs.length; j++) {
                var param = paramDefs[j]
                sortedParams.push({
                    name: param.name,
                    position: param.position || j
                })
            }
            sortedParams.sort(function(a, b) { return a.position - b.position })
            
            for (var k = 0; k < sortedParams.length; k++) {
                var p = sortedParams[k]
                var val = paramValues[p.name]
                
                var defaultVal = null
                for (var pdIdx = 0; pdIdx < paramDefs.length; pdIdx++) {
                    if (paramDefs[pdIdx].name === p.name) {
                        defaultVal = paramDefs[pdIdx].default || paramDefs[pdIdx].default_value || ""
                        break
                    }
                }
                
                if (val && val !== "") {
                    paramParts.push(val)
                } else if (defaultVal && defaultVal !== "") {
                    paramParts.push(String(defaultVal))
                } else {
                    paramParts.push("${" + p.name + "}")
                }
            }
            
            if (paramParts.length > 0) {
                cmd += " " + paramParts.join(" ")
            }
        }
        else if (paramStyle === "named") {
            for (var l = 0; l < paramDefs.length; l++) {
                var param2 = paramDefs[l]
                var paramName2 = param2.name
                var paramType2 = param2.type || "string"
                var defaultVal2 = param2.default || param2.default_value || ""
                paramParts.push("--" + paramName2)
                
                var val2 = paramValues[paramName2]
                if (val2 && val2 !== "") {
                    if (paramType2 === "bool") {
                        paramParts.push(val2 === true || val2 === "true" ? "true" : "false")
                    } else {
                        paramParts.push(val2)
                    }
                } else if (defaultVal2 && defaultVal2 !== "") {
                    if (paramType2 === "bool") {
                        paramParts.push(defaultVal2 === true || defaultVal2 === "true" ? "true" : "false")
                    } else {
                        paramParts.push(String(defaultVal2))
                    }
                } else {
                    paramParts.push("${" + paramName2 + "}")
                }
            }
            
            if (paramParts.length > 0) {
                cmd += " " + paramParts.join(" ")
            }
        }
        else if (paramStyle === "ansible") {
            
            for (var m = 0; m < paramDefs.length; m++) {
                var param3 = paramDefs[m]
                var paramName3 = param3.name
                var defaultVal3 = param3.default || param3.default_value || ""
                var val3 = paramValues[paramName3]
                
                if (val3 && val3 !== "") {
                    paramParts.push("-e")
                    paramParts.push(paramName3 + "=" + val3)
                } else if (defaultVal3 && defaultVal3 !== "") {
                    paramParts.push("-e")
                    paramParts.push(paramName3 + "=" + String(defaultVal3))
                } else {
                    paramParts.push("-e")
                    paramParts.push(paramName3 + "=${" + paramName3 + "}")
                }
            }
            
            if (paramParts.length > 0) {
                cmd += " " + paramParts.join(" ")
            }
        }
        
        return cmd
    }
    
    function validateAndAccept() {
        for (var i = 0; i < parameterListModel.count; i++) {
            var item = parameterListModel.get(i)
            
            if (item.paramRequired && !item.paramValue && !item.paramDefault) {
                var displayName = item.paramDisplayName || item.paramName
                errorText.text = `Required parameter "${displayName}" is missing`
                errorText.visible = true
                return
            }
        }
        
        var params = {}
        for (var i = 0; i < parameterListModel.count; i++) {
            var item = parameterListModel.get(i)
            
            var value = item.paramValue || item.paramDefault
            
            if (item.paramType === "int") {
                value = parseInt(value) || 0
            } else if (item.paramType === "bool") {
                value = (value === "true" || value === true)
            }
            
            params[item.paramName] = value
        }
        
        accepted(params)
        close()
    }
    
    
    Rectangle {
        id: shadow
        anchors.fill: panel
        anchors.leftMargin: -4
        color: "#30000000"
        radius: 16
        visible: isOpen
        z: -1
    }
    
    
    Rectangle {
        id: panel
        width: parent.width * 0.4
        height: parent.height
        x: isOpen ? parent.width * 0.6 : parent.width
        color: theme.backgroundColor
        radius: 16
        
        Behavior on x {
            NumberAnimation {
                duration: 300
                easing.type: Easing.InOutQuad
            }
        }
        
        
        Rectangle {
            width: 20
            height: parent.height
            color: theme.backgroundColor
            anchors.right: parent.right
        }
        
        
        clip: true
        
        
        Rectangle {
            width: 1
            anchors.left: parent.left
            anchors.top: parent.top
            anchors.topMargin: radius  
            anchors.bottom: parent.bottom
            anchors.bottomMargin: radius  
            color: theme.borderColor
            property int radius: 16
        }
        
        ColumnLayout {
            anchors.fill: parent
            anchors.topMargin: 0
            anchors.bottomMargin: 0
            spacing: 0
            
            
            Rectangle {
                Layout.fillWidth: true
                Layout.preferredHeight: 80
                color: theme.cardBackground
                radius: 16  
                
                
                Rectangle {
                    
                    width: 16
                    height: 16
                    color: theme.cardBackground
                    anchors.top: parent.top
                    anchors.right: parent.right
                }
                
                Rectangle {
                    
                    width: 16
                    height: 16
                    color: theme.cardBackground
                    anchors.bottom: parent.bottom
                    anchors.left: parent.left
                }
                
                Rectangle {
                    
                    width: 16
                    height: 16
                    color: theme.cardBackground
                    anchors.bottom: parent.bottom
                    anchors.right: parent.right
                }
                
                Rectangle {
                    anchors.bottom: parent.bottom
                    width: parent.width
                    height: 1
                    color: theme.borderColor
                }
                
                RowLayout {
                    anchors.fill: parent
                    anchors.margins: theme.spacingMd
                    spacing: theme.spacingMd
                    
                    ColumnLayout {
                        Layout.fillWidth: true
                        spacing: 4
                        
                        Text {
                            text: "Run Script"
                            font.pixelSize: theme.fontSizeLg
                            font.bold: true
                            color: theme.textColor
                        }
                        
                        Text {
                            text: scriptModel ? (scriptModel.alias || scriptModel.path.split('/').pop()) : ""
                            font.pixelSize: theme.fontSizeMd
                            color: theme.secondaryTextColor
                            elide: Text.ElideRight
                            Layout.fillWidth: true
                        }
                    }
                    
                    Button {
                        Layout.preferredWidth: 44
                        Layout.preferredHeight: 44
                        text: "✕"
                        font.pixelSize: 20
                        
                        background: Rectangle {
                            color: parent.hovered ? theme.buttonSecondaryBackground : "transparent"
                            radius: theme.radiusSm
                        }
                        
                        contentItem: Text {
                            text: parent.text
                            color: theme.textColor
                            horizontalAlignment: Text.AlignHCenter
                            verticalAlignment: Text.AlignVCenter
                            font.pixelSize: parent.font.pixelSize
                        }
                        
                        onClicked: {
                            cancelled()
                            close()
                        }
                    }
                }
            }
            
            
            Rectangle {
                Layout.fillWidth: true
                Layout.leftMargin: theme.spacingMd
                Layout.rightMargin: theme.spacingMd
                Layout.topMargin: theme.spacingSm
                Layout.preferredHeight: commandPreviewText.implicitHeight + theme.spacingMd * 2
                visible: scriptModel && scriptModel.launchCommand
                color: theme.fieldBackground
                radius: theme.radiusSm
                border.color: theme.borderColor
                border.width: 1
                
                Text {
                    id: commandPreviewText
                    anchors.fill: parent
                    anchors.margins: theme.spacingMd
                    text: {
                        
                        var trigger = previewUpdateTrigger  
                        return generateCommandPreview()
                    }
                    font.pixelSize: 10
                    font.family: "Monaco, 'Courier New', monospace"
                    color: theme.secondaryTextColor
                    wrapMode: Text.Wrap
                    verticalAlignment: Text.AlignVCenter
                }
            }
            
            
            Text {
                id: errorText
                Layout.fillWidth: true
                Layout.leftMargin: theme.spacingMd
                Layout.rightMargin: theme.spacingMd
                Layout.topMargin: theme.spacingSm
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
                    width: parent.width - theme.spacingMd * 2
                    x: theme.spacingMd
                    spacing: theme.spacingMd
                    
                    Item { height: theme.spacingSm }
                    
                    Repeater {
                        model: parameterListModel
                        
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
                                    text: (paramDisplayName || paramName) + (paramRequired ? " *" : "")
                                    font.pixelSize: theme.fontSizeMd
                                    font.bold: true
                                    color: theme.textColor
                                }
                                
                                RowLayout {
                                    Layout.fillWidth: true
                                    spacing: theme.spacingSm
                                
                                Loader {
                                    id: inputLoader
                                    Layout.fillWidth: true
                                    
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
                                        console.log("Loader onLoaded for param:", paramName, "type:", paramType, "default:", paramDefault, "value:", paramValue, "index:", delegateIndex)
                                        
                                        
                                        if (item.hasOwnProperty("delegateIndex")) {
                                            item.delegateIndex = delegateIndex
                                            console.log("  -> Set delegateIndex to:", delegateIndex)
                                        }
                                        
                                        
                                        if (item.checked !== undefined) {
                                            console.log("  -> Loading CheckBox, setting checked to:", (paramValue === "true" || paramValue === true))
                                            
                                            item.checked = (paramValue === "true" || paramValue === true)
                                                item.text = paramDisplayName || paramName  
                                        } else if (item.text !== undefined) {
                                            console.log("  -> Loading TextField, setting text to:", (paramValue || ""), "placeholder to:", (paramDefault || ("Enter " + paramName)))
                                            item.text = paramValue || ""
                                                item.placeholderText = paramDefault || ("Enter " + (paramDisplayName || paramName))
                                        } else if (item.fileType !== undefined) {
                                            
                                            item.fileType = paramType
                                            
                                            if (item.children && item.children.length > 0) {
                                                for (var i = 0; i < item.children.length; i++) {
                                                    if (item.children[i].placeholderText !== undefined) {
                                                        item.children[i].text = paramValue || ""
                                                        item.children[i].placeholderText = paramDefault || ("Select " + paramType)
                                                        break
                                                    }
                                                }
                                            }
                                            }
                                        }
                                    }
                                    
                                    
                                    Text {
                                        id: checkmarkIndicator
                                        Layout.preferredWidth: 20
                                        Layout.preferredHeight: 20
                                        text: "✓"
                                        font.pixelSize: 16
                                        font.bold: true
                                        color: "#4CAF50"
                                        horizontalAlignment: Text.AlignHCenter
                                        verticalAlignment: Text.AlignVCenter
                                        
                                        
                                        
                                        visible: {
                                            if (paramType === "bool") return false
                                            var trigger = previewUpdateTrigger  
                                            var currentVal = parameterListModel.get(index).paramValue
                                            var hasValue = currentVal !== undefined && currentVal !== null && currentVal !== ""
                                            var hasDefault = paramDefault !== undefined && paramDefault !== null && paramDefault !== ""
                                            return hasValue || hasDefault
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
                    
                    Item { height: theme.spacingSm }
                }
            }
            
            
            Rectangle {
                Layout.fillWidth: true
                Layout.preferredHeight: 76
                color: theme.cardBackground
                radius: 16  
                
                
                Rectangle {
                    
                    width: 16
                    height: 16
                    color: theme.cardBackground
                    anchors.top: parent.top
                    anchors.left: parent.left
                }
                
                Rectangle {
                    
                    width: 16
                    height: 16
                    color: theme.cardBackground
                    anchors.top: parent.top
                    anchors.right: parent.right
                }
                
                Rectangle {
                    
                    width: 16
                    height: 16
                    color: theme.cardBackground
                    anchors.bottom: parent.bottom
                    anchors.right: parent.right
                }
                
                Rectangle {
                    anchors.top: parent.top
                    width: parent.width
                    height: 1
                    color: theme.borderColor
                }
                
                RowLayout {
                    anchors.fill: parent
                    anchors.margins: theme.spacingMd
                    anchors.bottomMargin: theme.spacingMd
                    spacing: theme.spacingSm
                    
                    Item { Layout.fillWidth: true }
                    
                    Button {
                        text: "Cancel"
                        Layout.preferredHeight: 36
                        Layout.minimumWidth: 80
                        
                        background: Rectangle {
                            color: parent.hovered ? Qt.lighter(theme.buttonSecondaryBackground, 1.1) : theme.buttonSecondaryBackground
                            radius: theme.radiusSm
                            border.color: theme.buttonSecondaryBorder
                            border.width: 1
                            
                            Behavior on color {
                                ColorAnimation {
                                    duration: 150
                                }
                            }
                        }
                        
                        contentItem: Text {
                            text: parent.text
                            color: theme.buttonSecondaryText
                            font.pixelSize: theme.fontSizeMd
                            horizontalAlignment: Text.AlignHCenter
                            verticalAlignment: Text.AlignVCenter
                        }
                        
                        onClicked: {
                            cancelled()
                            close()
                        }
                    }
                    
                    Button {
                        text: "Run Script"
                        Layout.preferredHeight: 36
                        Layout.minimumWidth: 100
                        
                        background: Rectangle {
                            color: parent.hovered ? Qt.darker(theme.buttonPrimaryBackground, 1.1) : theme.buttonPrimaryBackground
                            radius: theme.radiusSm
                            border.color: theme.buttonPrimaryBorder
                            border.width: 1
                            
                            Behavior on color {
                                ColorAnimation {
                                    duration: 150
                                }
                            }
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
    }
    
    
    Component {
        id: textInputComponent
        
        TextField {
            
            color: theme.textColor
            placeholderTextColor: theme.secondaryTextColor
            property int delegateIndex: -1  
            onTextChanged: {
                console.log("TextField onTextChanged - text:", text, "delegateIndex:", delegateIndex)
                if (delegateIndex >= 0) {
                    parameterListModel.setProperty(delegateIndex, "paramValue", text)
                    console.log("Updated paramValue at index", delegateIndex, "to:", text)
                }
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
        
        AICheckBox {
            text: ""  
            checked: false
            property int delegateIndex: -1  
            
            onCheckedChanged: {
                if (delegateIndex >= 0) {
                    parameterListModel.setProperty(delegateIndex, "paramValue", checked)
                }
            }
        }
    }
    
    Component {
        id: fileInputComponent
        
        RowLayout {
            spacing: theme.spacingSm
            property int delegateIndex: -1
            property string fileType: "file"
            
            Component.onCompleted: {
                var p = parent
                while (p && !p.hasOwnProperty("index")) {
                    p = p.parent
                }
                if (p) delegateIndex = p.index
            }
            
            TextField {
                id: fileField
                Layout.fillWidth: true
                placeholderText: "Select file or folder"
                color: theme.textColor
                onTextChanged: {
                    if (parent.delegateIndex >= 0) {
                        parameterListModel.setProperty(parent.delegateIndex, "paramValue", text)
                    }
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
                Layout.preferredHeight: 36
                Layout.preferredWidth: 36
                onClicked: {
                    if (parent.delegateIndex >= 0) {
                        if (parent.fileType === "file") {
                            filePickerDialog.currentIndex = parent.delegateIndex
                            filePickerDialog.open()
                        } else {
                            folderPickerDialog.currentIndex = parent.delegateIndex
                            folderPickerDialog.open()
                        }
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

