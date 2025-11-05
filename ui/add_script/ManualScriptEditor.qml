import TaskForge 1.0
import QtQuick 2.15
import QtQuick.Controls 2.15
import QtQuick.Layouts 1.15
import "../components"

Window {
    id: manualScriptEditor
    width: 800
    height: 600
    visible: false
    title: "Manual Script Editor"
    
    
    property var theme: ThemeManager.currentTheme
    property color backgroundColor: theme.backgroundColor
    property color cardBackground: theme.cardBackground
    property color textColor: theme.textColor
    property color borderColor: theme.borderColor
    
    property string scriptContent: ""
    property string detectedLanguage: ""
    property bool isEditMode: false
    property bool isFilenameValid: false
    property string filenameError: ""
    property bool isInitialOpen: true
    
    signal scriptSaved(string content, string filename)
    
    
    color: backgroundColor
    
    
    onActiveFocusItemChanged: {
        console.log("Focus changed in ManualScriptEditor")
    }
    
    
    Shortcut {
        sequence: StandardKey.Close
        context: Qt.ApplicationShortcut
        onActivated: {
            console.log("Cmd+W (StandardKey) pressed in ManualScriptEditor")
            if (manualScriptEditor.visible) {
                manualScriptEditor.hide()
            }
        }
    }
    
    Shortcut {
        sequence: "Ctrl+W"
        context: Qt.ApplicationShortcut
        onActivated: {
            console.log("Ctrl+W pressed in ManualScriptEditor")
            if (manualScriptEditor.visible) {
                manualScriptEditor.hide()
            }
        }
    }
    
    Shortcut {
        sequence: "Meta+W"
        context: Qt.ApplicationShortcut
        onActivated: {
            console.log("Meta+W (Cmd+W) pressed in ManualScriptEditor")
            if (manualScriptEditor.visible) {
                manualScriptEditor.hide()
            }
        }
    }
    
    function show() {
        visible = true
        isEditMode = false
        isInitialOpen = true
        scriptContent = ""
        detectedLanguage = ""
        scriptTextArea.text = ""
        languageIndicatorText.text = "Detecting..."
        languageIndicatorText.color = "#FF9800"
        
        
        var baseFilename = "my_script.sh"
        filenameField.text = tfUtils.generateUniqueFilename(baseFilename)
        validateFilename()
        
        
        requestActivate()
        raise()
    }
    
    function validateFilename() {
        var validation = tfUtils.validateScriptFilename(filenameField.text)
        isFilenameValid = validation.is_valid
        filenameError = validation.error || ""
    }
    
    function getDefaultFilenameForLanguage(language) {
        if (language === "python") return "my_script.py"
        if (language === "bash") return "my_script.sh"
        if (language === "javascript") return "my_script.js"
        if (language === "ruby") return "my_script.rb"
        if (language === "perl") return "my_script.pl"
        if (language === "php") return "my_script.php"
        return "my_script.txt"
    }
    
    function loadContent(content, language, filename) {
        visible = true
        isEditMode = true
        scriptContent = content
        scriptTextArea.text = content
        detectedLanguage = language
        languageIndicatorText.text = language
        languageIndicatorText.color = "#4CAF50"
        
        
        if (filename && filename.trim() !== "") {
            filenameField.text = filename
            validateFilename()
        } else {
            var defaultFilename = getDefaultFilenameForLanguage(language)
            filenameField.text = tfUtils.generateUniqueFilename(defaultFilename)
            validateFilename()
        }
    }
    
    function hide() {
        visible = false
    }
    
    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 20
        spacing: 15
        
        
        RowLayout {
            Layout.fillWidth: true
            
            AILabel {
                text: isEditMode ? "Edit Script Content" : "Enter Script Content"
                variant: "heading"
            }
            
            Item { Layout.fillWidth: true }
            
            
            Rectangle {
                width: 120
                height: 30
                color: cardBackground
                radius: 5
                border.color: borderColor
                border.width: 1
                
                AILabel {
                    id: languageIndicatorText
                    anchors.centerIn: parent
                    text: "Detecting..."
                    color: "#FF9800"
                    variant: "caption"
                }
            }
        }
        
        
        GroupBox {
            title: "Script Content"
            Layout.fillWidth: true
            Layout.fillHeight: true
            
            label: AILabel {
                text: "Script Content"
                variant: "subheading"
            }
            
            background: Rectangle {
                color: cardBackground
                border.color: borderColor
                border.width: 1
                radius: 4
            }
            
            ScrollView {
                anchors.fill: parent
                
                AITextArea {
                    id: scriptTextArea
                    placeholderText: "# Enter your script here\n# Language will be auto-detected as you type"
                    font.family: "Monaco, 'Courier New', monospace"
                    font.pixelSize: 12
                    
                    onTextChanged: {
                        scriptContent = text
                        
                        if (text.length > 10) {
                            var metadata = tfUtils.validateManualScript(text)
                            if (metadata.is_valid) {
                                detectedLanguage = metadata.language
                                languageIndicatorText.text = metadata.language.toUpperCase()
                                languageIndicatorText.color = "#4CAF50"
                                
                                
                                if (isInitialOpen && detectedLanguage !== "Unknown") {
                                    var newFilename = tfUtils.generateUniqueFilename(getDefaultFilenameForLanguage(detectedLanguage))
                                    filenameField.text = newFilename
                                }
                            } else {
                                languageIndicatorText.text = "Unknown"
                                languageIndicatorText.color = "#F44336"
                            }
                        } else {
                            languageIndicatorText.text = "Detecting..."
                            languageIndicatorText.color = "#FF9800"
                        }
                    }
                }
            }
        }
        
        
        RowLayout {
            Layout.fillWidth: true
            
            AILabel {
                text: "Filename:"
                Layout.preferredWidth: 80
                variant: "body"
            }
            
            AITextField {
                id: filenameField
                Layout.fillWidth: true
                placeholderText: "my_script.py"
                
                onTextChanged: {
                    isInitialOpen = false
                    validateFilename()
                }
            }
            
            
            Text {
                text: filenameError
                color: "#D32F2F"
                font.pixelSize: 12
                visible: !isFilenameValid && filenameError !== ""
                Layout.fillWidth: true
            }
        }
        
        
        RowLayout {
            Layout.fillWidth: true
            Layout.alignment: Qt.AlignRight
            spacing: 10
            
            AIButton {
                text: "Cancel"
                variant: "secondary"
                onClicked: manualScriptEditor.hide()
            }
            
            AIButton {
                text: isEditMode ? "Update" : "Done"
                variant: "primary"
                enabled: scriptContent.length > 0 && isFilenameValid
                
                onClicked: {
                    if (scriptContent.length > 0 && isFilenameValid) {
                        scriptSaved(scriptContent, filenameField.text)
                        hide()
                    }
                }
            }
        }
    }
}
