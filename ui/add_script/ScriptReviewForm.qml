import TaskForge 1.0 as TaskForgeModule
import QtQuick 2.15
import QtQuick.Controls 2.15
import QtQuick.Layouts 1.15
import QtQuick.Dialogs
import "../components"

Window {
    id: scriptReviewForm
    width: 1210
    height: 1140
    visible: false
    title: isEditMode ? "Edit Script" : "Script Details"
    minimumWidth: 880
    minimumHeight: 840
    
    property string scriptPath: ""
    property bool isManualScript: false
    property var metadata: ({})
    property var parameterList: []
    property var eventTriggersList: []
    property string selectedParameterStyle: "named"
    property string selectedLaunchMode: "auto"
    property bool isEditMode: false
    property string editingScriptId: ""
    property string currentEntryMode: "direct"  
    property bool isLoadingScript: false  
    property bool isLaunchCommandEditable: true
    property string validationWarning: ""
    property string saveError: ""
    property string manualScriptContent: ""
    property string manualScriptFilename: ""
    property string futureScriptPath: ""
    property bool isFormValid: false
    
    
    Component.onCompleted: {
        console.log("ScriptReviewForm: Component loaded, checking AICheckBox availability")
        console.log("ScriptReviewForm: AICheckBox type:", typeof AICheckBox)
    }
    
    
    AICheckBox {
        id: testCheckBox
        text: "Test AICheckBox"
        visible: false  
        Component.onCompleted: {
            console.log("TEST: AICheckBox component loaded successfully!")
        }
    }
    
    
    
    property var theme: (typeof TaskForgeModule.ThemeManager !== 'undefined' && TaskForgeModule.ThemeManager.currentTheme) ? TaskForgeModule.ThemeManager.currentTheme : {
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
        fontSizeMd: 14,
        fontSizeLg: 16,
        spacingMd: 12,
        spacingSm: 8,
        radiusMd: 8,
        radiusSm: 4
    }
    property color backgroundColor: theme.backgroundColor
    property color cardBackground: theme.cardBackground
    property color textColor: theme.textColor
    property color labelColor: theme.labelColor
    property color borderColor: theme.borderColor
    property color fieldBackground: theme.fieldBackground
    property color fieldBorder: theme.fieldBorder
    property color editableFieldBackground: theme.editableFieldBackground
    property color editableFieldBorder: theme.editableFieldBorder
    
    signal scriptSaved()
    signal editScriptContent()
    
    
    Shortcut {
        sequence: StandardKey.Close
        onActivated: {
            console.log("Cmd+W pressed in ScriptReviewForm")
            scriptReviewForm.hide()
        }
    }
    
    function loadMetadata(scriptMetadata, path, isManual) {
        metadata = scriptMetadata
        scriptPath = path
        isManualScript = isManual
        
        
        currentEntryMode = isManual ? "manual" : "import"
        
        
        pathField.text = isManual ? "[Internal Script]" : path
        
        var language = metadata.language || "Unknown"
        var index = languageField.find(language)
        if (index >= 0) {
            languageField.currentIndex = index
        } else {
            languageField.editText = language
            languageField.currentIndex = -1
        }
        interpreterPathField.text = metadata.interpreter_path || "Not detected"
        interpreterVersionField.text = metadata.interpreter_version || "Not detected"
        locationField.text = isManual ? "Internal" : "External"
        aliasField.text = metadata.alias || ""
        
        var sectionId = metadata.section_id || (typeof SectionService !== 'undefined' ? SectionService.getDefaultSectionId() : "00000000-0000-0000-0000-000000000000")
        sectionField.setSelectedSectionId(sectionId)
        launchCommandField.text = metadata.launch_command || ""
        
        
        var paramStyle = autoDetectParameterStyle(metadata.language)
        selectedParameterStyle = paramStyle
        
        
        selectedLaunchMode = metadata.launch_mode || "auto"
        
        
        parameterList = []
        parametersListModel.clear()
        eventTriggersListModel.clear()
        
        
        if (pythonVersionGroup) {
            pythonVersionGroup.visible = metadata.language === "python"
        }
        
        
        if (entryModeControl) {
            if (currentEntryMode === "direct") entryModeControl.currentIndex = 0
            else if (currentEntryMode === "import") entryModeControl.currentIndex = 1
            else if (currentEntryMode === "manual") entryModeControl.currentIndex = 2
        }
        
        visible = true
    }
    
    function hide() {
        visible = false
    }
    
    function loadExistingScript(scriptModel) {
        isLoadingScript = true  
        isEditMode = true
        editingScriptId = scriptModel._id || scriptModel.path  
        
        
        isManualScript = (scriptModel.scriptType === "internal")
        
        
        if (scriptModel.scriptEntryMode) {
            currentEntryMode = scriptModel.scriptEntryMode
        } else {
            
            currentEntryMode = isManualScript ? "manual" : "direct"
        }
        
        if (entryModeControl) {
            if (currentEntryMode === "direct") entryModeControl.currentIndex = 0
            else if (currentEntryMode === "import") entryModeControl.currentIndex = 1
            else if (currentEntryMode === "manual") entryModeControl.currentIndex = 2
        }
        
        
        console.log("loadExistingScript - isManualScript:", isManualScript, "scriptContent:", scriptModel.scriptContent ? "present" : "empty")
        console.log("loadExistingScript - scriptEntryMode:", scriptModel.scriptEntryMode, "currentEntryMode:", currentEntryMode)
        
        if (isManualScript) {
            
            manualScriptContent = scriptModel.scriptContent || ""
            
            console.log("loadExistingScript - manualScriptContent length:", manualScriptContent.length)
            
            
            if (scriptModel.alias) {
                var extension = getExtensionForLanguage(scriptModel.language || "bash")
                var filename = scriptModel.alias.replace(/\s+/g, '_') + "." + extension
                futureScriptPath = tfUtils.getScriptSavePath(filename)
                manualScriptFilename = filename
                pathField.text = futureScriptPath
            } else {
                pathField.text = scriptModel.path
            }
        } else {
            scriptPath = scriptModel.path
            pathField.text = scriptModel.path
            manualScriptContent = ""
            manualScriptFilename = ""
        }
        
        aliasField.text = scriptModel.alias
        
        var sectionId = scriptModel.section_id || (typeof SectionService !== 'undefined' ? SectionService.getDefaultSectionId() : "00000000-0000-0000-0000-000000000000")
        sectionField.setSelectedSectionId(sectionId)
        
        
        if (isManualScript) {
            locationField.text = "Internal"
        } else if (currentEntryMode === "import") {
            locationField.text = "External"
        } else {
            locationField.text = "Task"
        }
        
        
        var language = scriptModel.language || "Unknown"
        var index = languageField.find(language)
        if (index >= 0) {
            languageField.currentIndex = index
        } else {
            languageField.editText = language
            languageField.currentIndex = -1
        }
        
        
        launchCommandField.text = scriptModel.launchCommand || ""
        
        
        var savedInterpreterPath = scriptModel.interpreterPath || scriptModel.interpreter_path || ""
        var savedInterpreterVersion = scriptModel.interpreterVersion || scriptModel.interpreter_version || ""
        
        
        if ((!savedInterpreterPath || savedInterpreterPath === "" || savedInterpreterPath === "Not detected") && 
            launchCommandField.text && launchCommandField.text.trim() !== "") {
            var detected = tfUtils.detectFromLaunchCommand(launchCommandField.text)
            if (detected.is_valid && !detected.error) {
                if (detected.interpreter && detected.interpreter !== "") {
                    savedInterpreterPath = detected.interpreter
                }
                if (detected.interpreter_version && detected.interpreter_version !== "") {
                    savedInterpreterVersion = detected.interpreter_version
                }
            }
        }
        
        interpreterPathField.text = savedInterpreterPath || "Not detected"
        interpreterVersionField.text = savedInterpreterVersion || "Not detected"
        
        
        selectedLaunchMode = scriptModel.launchMode || "auto"
        if (launchModeControl) {
            launchModeControl.currentIndex = selectedLaunchMode === "auto" ? 0 : 1
        }
        
        
        selectedParameterStyle = scriptModel.parameterStyle || autoDetectParameterStyle(scriptModel.language || languageField.currentText)
        
        
        var params = scriptModel.getParameterDefinitions()
        console.log("Loading", params.length, "parameters for editing")
        parametersListModel.clear()
        for (var i = 0; i < params.length; i++) {
            var param = params[i]
            console.log("Parameter", i, "raw data:", JSON.stringify(param))
            
            
            var mappedParam = {
                paramName: param.name || "",
                paramDisplayName: param.display_name || param.displayName || param.name || "",
                paramType: param.type || "string",
                paramDescription: param.description || "",
                paramRequired: param.required || false,
                paramDefault: param.default_value || param.default || "",
                paramPosition: param.position || i,
                paramIsFromPlaceholder: param.is_from_placeholder || param.isFromPlaceholder || false
            }
            console.log("Parameter", i, "mapped to:", JSON.stringify(mappedParam))
            parametersListModel.append(mappedParam)
        }
        
        
        eventTriggersListModel.clear()
        console.log("[TRIGGER DEBUG] scriptModel keys:", Object.keys(scriptModel))
        console.log("[TRIGGER DEBUG] scriptModel.eventTriggers:", scriptModel.eventTriggers)
        console.log("[TRIGGER DEBUG] scriptModel.event_triggers:", scriptModel.event_triggers)
        if (scriptModel.eventTriggers || scriptModel.event_triggers) {
            var triggersData = scriptModel.eventTriggers || scriptModel.event_triggers
            console.log("Loading event triggers:", triggersData)
            try {
                var triggersArray = typeof triggersData === 'string' ? JSON.parse(triggersData) : triggersData
                if (Array.isArray(triggersArray)) {
                    for (var t = 0; t < triggersArray.length; t++) {
                        var trigger = triggersArray[t]
                        
                        if (typeof trigger.config === 'object') {
                            trigger.config = JSON.stringify(trigger.config)
                        } else if (typeof trigger.config !== 'string') {
                            trigger.config = "{}"
                        }
                        eventTriggersListModel.append(trigger)
                    }
                    console.log("Loaded", triggersArray.length, "event triggers")
                }
            } catch (e) {
                console.error("Failed to parse event triggers:", e)
            }
        }
        
        
        if (scriptModel.pythonVersion) {
            pythonVersionField.text = scriptModel.pythonVersion
        }
        
        
        
        var autoOpenValue = scriptModel.autoOpenOutput !== undefined ? scriptModel.autoOpenOutput : 
                           (scriptModel.auto_open_output !== undefined ? scriptModel.auto_open_output : true)
        autoOpenOutputCheckbox.checked = autoOpenValue !== false && autoOpenValue !== 0 && autoOpenValue !== "false"
        
        
        updateLaunchCommandState()
        
        isLoadingScript = false  
        
        visible = true
    }
    
    function loadExistingScriptById(scriptId) {
        console.log("Loading script by ID:", scriptId)
        
        
        var scriptData = tfUtils.getScriptById(scriptId)
        if (Object.keys(scriptData).length === 0) {
            console.log("Script not found:", scriptId)
            return
        }
        
        console.log("Fetched script data:", JSON.stringify(scriptData, null, 2))
        
        
        var scriptModel = {
            _id: scriptData._id || "",
            path: scriptData.path || "",
            alias: scriptData.alias || "",
            scriptType: scriptData.scriptType || scriptData.script_type || "external",
            scriptEntryMode: scriptData.script_entry_mode || scriptData.scriptEntryMode || "direct",
            launchCommand: scriptData.launchCommand || scriptData.launch_command || "",
            launchMode: scriptData.launchMode || scriptData.launch_mode || "auto",
            language: scriptData.language || "",
            pythonVersion: scriptData.pythonVersion || "",
            interpreterPath: scriptData.interpreterPath || scriptData.interpreter_path || "",
            interpreterVersion: scriptData.interpreterVersion || scriptData.interpreter_version || "",
            section: scriptData.section || "Default",
            section_id: scriptData.section_id || "",
            autoOpenOutput: (scriptData.autoOpenOutput !== undefined && scriptData.autoOpenOutput !== null) ? scriptData.autoOpenOutput : ((scriptData.auto_open_output !== undefined && scriptData.auto_open_output !== null) ? scriptData.auto_open_output : true),
            parameterStyle: scriptData.parameterStyle || scriptData.parameter_style || "named",
            eventTriggers: scriptData.eventTriggers || scriptData.event_triggers || "",
            event_triggers: scriptData.eventTriggers || scriptData.event_triggers || "",
            getParameterDefinitions: function() {
                
                if (typeof scriptData.parameters === 'string') {
                    try {
                        return JSON.parse(scriptData.parameters) || []
                    } catch (e) {
                        console.log("Error parsing parameters JSON:", e)
                        return []
                    }
                }
                return scriptData.parameters || []
            }
        }
        
        
        loadExistingScript(scriptModel)
    }
    
    function loadBlankTask() {
        console.log("[ScriptReviewForm] loadBlankTask() called")
        console.log("[ScriptReviewForm] Component visible:", visible)
        console.log("[ScriptReviewForm] isEditMode:", isEditMode)
        console.log("loadBlankTask() - initializing new task form")
        isEditMode = false
        editingScriptId = ""
        isManualScript = false
        currentEntryMode = "direct"  
        
        pathField.text = "[Task]"
        aliasField.text = ""
        var defaultSectionId = (typeof SectionService !== 'undefined' ? SectionService.getDefaultSectionId() : "00000000-0000-0000-0000-000000000000")
        sectionField.setSelectedSectionId(defaultSectionId)
        launchCommandField.text = ""
        interpreterPathField.text = ""
        interpreterVersionField.text = ""
        locationField.text = "Task"
        
        languageField.editText = "Unknown"
        languageField.currentIndex = -1
        
        selectedParameterStyle = "named"
        
        parameterList = []
        parametersListModel.clear()
        eventTriggersListModel.clear()
        
        if (pythonVersionGroup) {
            pythonVersionGroup.visible = false
        }
        
        if (autoOpenOutputCheckbox) {
            autoOpenOutputCheckbox.checked = true
        }
        
        console.log("loadBlankTask() - setting visible = true")
        visible = true
        console.log("loadBlankTask() - form should now be visible")
    }
    
    function updateParameterStyleVisibility() {
        
    }
    
    function updateLaunchModeVisibility() {
        
    }
    
    function getSelectedParameterStyle() {
        return selectedParameterStyle
    }
    
    function addParameter() {
        parameterList.push({
            name: "param" + (parameterList.length + 1),
            display_name: "",
            type: "string",
            description: "",
            required: false,
            default: "",
            position: parameterList.length + 1
        })
        parametersListModel.append({
            paramName: "param" + parameterList.length,
            paramDisplayName: "",
            paramType: "string",
            paramDescription: "",
            paramRequired: false,
            paramDefault: "",
            paramPosition: parameterList.length,
            paramIsFromPlaceholder: false
        })
    }
    
    function removeParameter(index) {
        parameterList.splice(index, 1)
        parametersListModel.remove(index)
    }
    
    function switchEntryMode(mode) {
        if (currentEntryMode === mode) return
        
        
        if (launchCommandField.text !== "" || pathField.text !== "") {
            
            confirmModeSwitch(mode)
            return
        }
        
        applyModeSwitch(mode)
    }
    
    function confirmModeSwitch(newMode) {
        
        
        applyModeSwitch(newMode)
    }
    
    function applyModeSwitch(mode) {
        currentEntryMode = mode
        
        
        launchCommandField.text = ""
        pathField.text = ""
        languageField.currentIndex = -1
        interpreterPathField.text = ""
        interpreterVersionField.text = ""
        validationWarning = ""
        parametersListModel.clear()
        
        
        if (mode === "import") {
            isLaunchCommandEditable = false
            
            importFileDialog.open()
        } else if (mode === "manual") {
            isLaunchCommandEditable = false
            
            if (manualScriptContent && manualScriptContent.trim() !== "") {
                manualScriptEditor.loadContent(manualScriptContent, languageField.currentText || "Unknown")
            } else {
                manualScriptEditor.show()
            }
        } else if (mode === "direct") {
            isLaunchCommandEditable = true
            validationWarning = ""
        }
    }
    
    function getExtensionForLanguage(language) {
        if (language === "python") return "py"
        if (language === "bash" || language === "sh") return "sh"
        if (language === "javascript" || language === "node") return "js"
        if (language === "ruby") return "rb"
        if (language === "perl") return "pl"
        return "txt"
    }
    
    function generateLaunchCommandForLanguage(language, filename) {
        
        if (language === "python") return "python3 " + filename
        if (language === "bash" || language === "sh") return "bash " + filename
        if (language === "javascript" || language === "node") return "node " + filename
        if (language === "ruby") return "ruby " + filename
        if (language === "perl") return "perl " + filename
        return filename
    }
    
    function getPlaceholderForMode() {
        if (currentEntryMode === "import") {
            return "Launch command will be auto-generated after importing file..."
        } else if (currentEntryMode === "manual") {
            return "Launch command will be auto-generated after creating script..."
        } else {
            return "e.g., python script.py ${arg1}\nor: bash deploy.sh ${environment}\nor: ls -la ${directory}"
        }
    }
    
    function getModeDescription() {
        if (currentEntryMode === "direct") {
            return "Enter any terminal command. Use ${param} for runtime parameters."
        } else if (currentEntryMode === "import") {
            return "Import an existing script file from your system."
        } else if (currentEntryMode === "manual") {
            return "Create a new script by writing code in the editor."
        }
        return ""
    }
    
    function generateLaunchCommand(metadata) {
        var language = metadata.language || ""
        var path = metadata.path || ""
        
        if (!path) return ""
        
        
        if (language === "python") {
            return "python3 " + path
        } else if (language === "bash" || language === "sh") {
            return "bash " + path
        } else if (language === "javascript" || language === "node" || language === "nodejs") {
            return "node " + path
        } else if (language === "ruby") {
            return "ruby " + path
        } else if (language === "perl") {
            return "perl " + path
        } else if (language === "ansible") {
            return "ansible-playbook " + path
        } else {
            
            return path
        }
    }
    
    function getAvailableParameterStyles(language) {
        
        var lang = (language || "").toLowerCase()
        
        if (lang === "bash" || lang === "sh" || lang === "shell") {
            return ["positional", "named"]  
        } else if (lang === "python" || lang === "javascript" || lang === "node" || lang === "nodejs" || lang === "ruby" || lang === "perl") {
            return ["named", "positional"]  
        } else if (lang === "ansible") {
            return ["ansible", "named"]  
        } else {
            return ["named", "positional"]  
        }
    }
    
    function autoDetectParameterStyle(language) {
        
        var lang = (language || "").toLowerCase()
        
        if (lang === "bash" || lang === "sh" || lang === "shell") {
            return "positional"  
        } else if (lang === "python" || lang === "javascript" || lang === "node" || lang === "nodejs" || lang === "ruby" || lang === "perl") {
            return "named"  
        } else if (lang === "ansible") {
            return "ansible"  
        } else {
            return "named"  
        }
    }
    
    function getParameterStyleDisplayName(style) {
        
        var styleMap = {
            "positional": "Positional (arg1 arg2)",
            "named": "Named (--name value)",
            "ansible": "Ansible (-e \"name=value\")",
            "custom": "Custom Command"
        }
        return styleMap[style] || "Unknown"
    }
    
    function generateLaunchCommandWithSlug(language, slug) {
        
        var scriptRef = "$SCRIPT"
        if (language === "python") return "python3 " + scriptRef
        if (language === "bash" || language === "sh") return "bash " + scriptRef
        if (language === "javascript" || language === "node") return "node " + scriptRef
        if (language === "ruby") return "ruby " + scriptRef
        if (language === "perl") return "perl " + scriptRef
        if (language === "ansible") return "ansible-playbook " + scriptRef
        return scriptRef
    }
    
    function generateCommandPreview(language, scriptName, paramDefs, paramValues, paramStyle) {
        
        
        
        if (!paramDefs || paramDefs.length === 0) {
            
            var baseCmd = generateLaunchCommandWithSlug(language, "")
            return baseCmd.replace("$SCRIPT", scriptName || "script.sh")
        }
        
        
        var baseCmd = generateLaunchCommandWithSlug(language, "")
        var scriptRef = scriptName || "script.sh"
        var cmd = baseCmd.replace("$SCRIPT", scriptRef)
        
        
        var paramParts = []
        
        if (paramStyle === "positional") {
            
            var sortedParams = []
            for (var i = 0; i < paramDefs.length; i++) {
                var param = paramDefs[i]
                sortedParams.push({
                    name: param.name || param.paramName,
                    position: param.position || param.paramPosition || i,
                    type: param.type || param.paramType
                })
            }
            sortedParams.sort(function(a, b) { return a.position - b.position })
            
            
            for (var j = 0; j < sortedParams.length; j++) {
                var p = sortedParams[j]
                var paramName = p.name
                
                var paramDef = null
                for (var pdIdx = 0; pdIdx < paramDefs.length; pdIdx++) {
                    var pd = paramDefs[pdIdx]
                    if ((pd.name || pd.paramName) === paramName) {
                        paramDef = pd
                        break
                    }
                }
                
                var defaultValue = paramDef ? (paramDef.default || paramDef.default_value || paramDef.paramDefault) : null
                if (paramValues && paramValues[paramName] !== undefined && paramValues[paramName] !== null && paramValues[paramName] !== "") {
                    
                    paramParts.push(String(paramValues[paramName]))
                } else if (defaultValue !== null && defaultValue !== undefined && defaultValue !== "") {
                    
                    paramParts.push(String(defaultValue))
                } else {
                    
                    paramParts.push("${" + paramName + "}")
                }
            }
            
            if (paramParts.length > 0) {
                cmd += " " + paramParts.join(" ")
            }
        }
        else if (paramStyle === "named") {
            
            for (var k = 0; k < paramDefs.length; k++) {
                var param2 = paramDefs[k]
                var paramName2 = param2.name || param2.paramName
                var paramType2 = param2.type || param2.paramType
                var defaultValue2 = param2.default || param2.default_value || param2.paramDefault
                
                paramParts.push("--" + paramName2)
                
                var hasValue = paramValues && paramValues[paramName2] !== undefined && paramValues[paramName2] !== null && paramValues[paramName2] !== ""
                if (hasValue) {
                    
                    if (paramType2 === "bool") {
                        paramParts.push(paramValues[paramName2] === true || paramValues[paramName2] === "true" ? "true" : "false")
                    } else {
                        paramParts.push(String(paramValues[paramName2]))
                    }
                } else if (defaultValue2 !== null && defaultValue2 !== undefined && defaultValue2 !== "") {
                    
                    if (paramType2 === "bool") {
                        paramParts.push(defaultValue2 === true || defaultValue2 === "true" ? "true" : "false")
                    } else {
                        paramParts.push(String(defaultValue2))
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
            
            for (var l = 0; l < paramDefs.length; l++) {
                var param3 = paramDefs[l]
                var paramName3 = param3.name || param3.paramName
                var defaultValue3 = param3.default || param3.default_value || param3.paramDefault
                
                if (paramValues && paramValues[paramName3] !== undefined && paramValues[paramName3] !== null && paramValues[paramName3] !== "") {
                    
                    paramParts.push("-e")
                    paramParts.push(paramName3 + "=" + String(paramValues[paramName3]))
                } else if (defaultValue3 !== null && defaultValue3 !== undefined && defaultValue3 !== "") {
                    
                    paramParts.push("-e")
                    paramParts.push(paramName3 + "=" + String(defaultValue3))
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
    
    function updateLaunchCommandState() {
        
        if (currentEntryMode === "direct") {
            isLaunchCommandEditable = true
            parametersSection.visible = true
            return
        }
        
        
        if (selectedLaunchMode === "auto") {
            
            isLaunchCommandEditable = false
            parametersSection.visible = true
            
            
            launchCommandField.text = generateLaunchCommandWithSlug(languageField.currentText, "")
            
        } else {
            
            isLaunchCommandEditable = true
            parametersSection.visible = true
            
            
            if (!launchCommandField.text || launchCommandField.text.indexOf("$SCRIPT") === -1) {
                launchCommandField.text = generateLaunchCommandWithSlug(languageField.currentText, "")
            }
        }
    }
    
    function validateForm() {
        
        if (!aliasField || !aliasField.text || aliasField.text.trim() === "") {
            console.log("[validateForm] FAIL: aliasField is empty")
            return false
        }
        
        
        if (currentEntryMode === "manual") {
            
            if (!manualScriptContent || manualScriptContent.trim() === "") {
                console.log("[validateForm] FAIL: manualScriptContent is empty")
                return false
            }
            if (!manualScriptFilename || manualScriptFilename.trim() === "") {
                console.log("[validateForm] FAIL: manualScriptFilename is empty")
                return false
            }
        } else if (currentEntryMode === "import") {
            
            if (!scriptPath || scriptPath.trim() === "") {
                console.log("[validateForm] FAIL: scriptPath is empty (import mode)")
                return false
            }
        } else if (currentEntryMode === "direct") {
            
            if (!launchCommandField || !launchCommandField.text || launchCommandField.text.trim() === "") {
                console.log("[validateForm] FAIL: launchCommandField is empty (direct mode)")
                return false
            }
        }
        
        
        for (var i = 0; i < parametersListModel.count; i++) {
            var param = parametersListModel.get(i)
            if (!param.paramName || param.paramName.trim() === "") {
                console.log("[validateForm] FAIL: Parameter at index", i, "has empty paramName")
                return false
            }
        }
        
        
        for (var j = 0; j < eventTriggersListModel.count; j++) {
            var trigger = eventTriggersListModel.get(j)
            if (!trigger || !trigger.trigger_type) {
                console.log("[validateForm] FAIL: Trigger at index", j, "is missing trigger_type")
                return false
            }
            
            
            var config = {}
            if (trigger.config) {
                if (typeof trigger.config === 'string') {
                    try {
                        config = JSON.parse(trigger.config)
                    } catch (e) {
                        console.log("[validateForm] FAIL: Trigger at index", j, "has invalid config JSON")
                        return false
                    }
                } else {
                    config = trigger.config
                }
            }
            
            
            if (trigger.trigger_type === "time_interval") {
                
                if (!config.interval_value || config.interval_value <= 0) {
                    console.log("[validateForm] FAIL: Trigger at index", j, "(time_interval) has invalid or missing interval_value")
                    return false
                }
                if (!config.interval_type || config.interval_type.trim() === "") {
                    console.log("[validateForm] FAIL: Trigger at index", j, "(time_interval) has missing interval_type")
                    return false
                }
            } else if (trigger.trigger_type === "network") {
                
                if (!config.mode || (config.mode !== "connect" && config.mode !== "disconnect")) {
                    console.log("[validateForm] FAIL: Trigger at index", j, "(network) has invalid or missing mode")
                    return false
                }
            } else if (trigger.trigger_type === "system") {
                
                if (!config.mode || (config.mode !== "sleep" && config.mode !== "wake")) {
                    console.log("[validateForm] FAIL: Trigger at index", j, "(system) has invalid or missing mode")
                    return false
                }
            } else if (trigger.trigger_type === "battery") {
                
                if (!config.mode || (config.mode !== "low" && config.mode !== "charging")) {
                    console.log("[validateForm] FAIL: Trigger at index", j, "(battery) has invalid or missing mode")
                    return false
                }
            } else if (trigger.trigger_type === "screen") {
                
                if (!config.mode || (config.mode !== "lock" && config.mode !== "unlock")) {
                    console.log("[validateForm] FAIL: Trigger at index", j, "(screen) has invalid or missing mode")
                    return false
                }
            }
            
            
        }
        
        console.log("[validateForm] PASS: All validations passed (mode:", currentEntryMode + ", editMode:", isEditMode + ")")
        return true
    }
    
    
    ListModel {
        id: parametersListModel
    }
    
    ListModel {
        id: eventTriggersListModel
    }
    
    Rectangle {
        anchors.fill: parent
        color: backgroundColor
        
        
        MouseArea {
            anchors.fill: parent
            z: -1  
            acceptedButtons: Qt.LeftButton | Qt.RightButton
            onClicked: {
                
                var focusedItem = scriptReviewForm.activeFocusItem
                if (focusedItem) {
                    console.log("[ScriptReviewForm] Clicked outside, removing focus from:", focusedItem)
                    focusedItem.focus = false
                }
                
                scriptReviewForm.focus = false
            }
        }
        
        ColumnLayout {
            anchors.fill: parent
            spacing: 0
            
            ScrollView {
                Layout.fillWidth: true
                Layout.fillHeight: true
                contentWidth: width
                clip: true
            
            Column {
                width: parent.width
                leftPadding: 20
                rightPadding: 20
                topPadding: 20
                bottomPadding: 20
                spacing: 20
            
            ColumnLayout {
                width: parent.width - parent.leftPadding - parent.rightPadding
                spacing: 20
                
                
                Rectangle {
                    Layout.fillWidth: true
                    height: 60
                    color: cardBackground
                    radius: 8
                    border.color: borderColor
                    border.width: 1
                    
                    RowLayout {
                        anchors.fill: parent
                        anchors.margins: 20
                        spacing: 12
                        
                        Rectangle {
                            width: 4
                            height: 24
                            color: "#007acc"
                            radius: 2
                        }
                        
                        Text {
                            text: isEditMode ? "Edit Script" : "New Task"
                            font.pixelSize: 20
                            font.bold: true
                            color: textColor
                        }
                        
                        Item {
                            Layout.fillWidth: true
                        }
                        
                        
                        AISegmentedControl {
                            id: entryModeControl
                            enabled: !isEditMode  
                            width: 210
                            segments: ["Direct", "Import", "Manual"]
                            currentIndex: {
                                if (currentEntryMode === "direct") return 0
                                if (currentEntryMode === "import") return 1
                                if (currentEntryMode === "manual") return 2
                                return 0
                            }
                            onSegmentClicked: function(index, value) {
                                var newMode = index === 0 ? "direct" : (index === 1 ? "import" : "manual")
                                if (currentEntryMode !== newMode) {
                                    switchEntryMode(newMode)
                                }
                            }
                        }
                    }
                }
                
                
                ColumnLayout {
                    Layout.fillWidth: true
                    spacing: 16
                    
                    
                    Text {
                        Layout.fillWidth: true
                        text: getModeDescription()
                        color: theme.secondaryTextColor
                        font.pixelSize: 12
                        wrapMode: Text.WordWrap
                        visible: !isEditMode
                        Layout.bottomMargin: 8
                    }
                    
                    
                    ColumnLayout {
                        Layout.fillWidth: true
                        spacing: 6
                        
                        Row {
                            spacing: 4
                            Text {
                                text: "Alias"
                                font.pixelSize: 14
                                font.bold: true
                                color: labelColor
                            }
                            Text {
                                text: "*"
                                font.pixelSize: 14
                                font.bold: true
                                color: "#dc3545"
                            }
                        }
                        
                        TextField {
                            id: aliasField
                            Layout.fillWidth: true
                            placeholderText: "Enter script alias"
                            placeholderTextColor: theme.secondaryTextColor || "#888888"
                            color: textColor
                            background: Rectangle {
                                color: editableFieldBackground
                                border.color: editableFieldBorder
                                border.width: 1
                                radius: 4
                            }
                        }
                    }
                    
                    
                    ColumnLayout {
                        Layout.fillWidth: true
                        spacing: 6
                        
                        Text {
                            text: "Section"
                            font.pixelSize: 14
                            font.bold: true
                            color: labelColor
                        }
                        
                        SectionComboBox {
                            id: sectionField
                            Layout.fillWidth: true
                        }
                        
                        Text {
                            text: "Organize scripts into sections for better management"
                            font.pixelSize: 11
                            color: theme.secondaryTextColor
                            Layout.fillWidth: true
                            wrapMode: Text.WordWrap
                        }
                    }
                    
                    
                    ColumnLayout {
                        Layout.fillWidth: true
                        spacing: 8
                        visible: currentEntryMode !== "direct"
                        
                        AILabel {
                            text: "Launch Mode"
                            variant: "body"
                            font.bold: true
                        }
                        
                        AISegmentedControl {
                            id: launchModeControl
                            Layout.preferredWidth: 300
                            segments: ["Parameters", "Custom Command"]
                            currentIndex: selectedLaunchMode === "auto" ? 0 : 1
                            
                            onSegmentClicked: function(index, value) {
                                selectedLaunchMode = index === 0 ? "auto" : "custom"
                                updateLaunchCommandState()
                            }
                        }
                        
                        Text {
                            Layout.fillWidth: true
                            text: {
                                if (selectedLaunchMode === "auto") {
                                    return "Launch command is auto-generated. Define parameters below."
                                } else {
                                    
                                    if (currentEntryMode === "direct") {
                                        return "Enter your terminal command directly. Use ${param} for parameters."
                                    } else {
                                        return "Edit launch command directly. Use $SCRIPT for the script file, and ${param} for parameters."
                                    }
                                }
                            }
                            font.pixelSize: 11
                            color: theme.secondaryTextColor
                            wrapMode: Text.WordWrap
                        }
                    }
                    
                    
                    ColumnLayout {
                        Layout.fillWidth: true
                        spacing: 8
                        visible: currentEntryMode !== "direct" && selectedLaunchMode === "auto"
                        
                        AILabel {
                            text: "Parameter Style"
                            variant: "body"
                            font.bold: true
                        }
                        
                        Column {
                            id: parameterStyleRadioGroup
                            Layout.fillWidth: true
                            spacing: 8
                            
                            
                            property var availableStyles: []
                            property var styleValues: []
                            
                            ButtonGroup {
                                id: styleButtonGroup
                            }
                            
                            function updateStyles() {
                                var available = getAvailableParameterStyles(languageField.currentText)
                                var styleNames = []
                                var values = []
                                
                                for (var i = 0; i < available.length; i++) {
                                    var style = available[i]
                                    if (style === "positional") {
                                        styleNames.push("Positional")
                                        values.push("positional")
                                    } else if (style === "named") {
                                        styleNames.push("Named")
                                        values.push("named")
                                    } else if (style === "ansible") {
                                        styleNames.push("Ansible")
                                        values.push("ansible")
                                    }
                                }
                                
                                availableStyles = styleNames
                                styleValues = values
                                
                                
                                var found = false
                                for (var j = 0; j < values.length; j++) {
                                    if (values[j] === selectedParameterStyle) {
                                        found = true
                                        break
                                    }
                                }
                                
                                if (!found && values.length > 0) {
                                    selectedParameterStyle = values[0]
                                }
                            }
                            
                            Component.onCompleted: {
                                updateStyles()
                            }
                            
                            Connections {
                                target: languageField
                                function onCurrentTextChanged() {
                                    parameterStyleRadioGroup.updateStyles()
                                }
                            }
                            
                            Repeater {
                                model: parameterStyleRadioGroup.availableStyles.length
                                
                                Row {
                                    spacing: 8
                                    width: parent.width
                                    
                                    property string styleValue: index < parameterStyleRadioGroup.styleValues.length ? parameterStyleRadioGroup.styleValues[index] : ""
                                    property bool isChecked: selectedParameterStyle === styleValue
                                    
                                    Rectangle {
                                        id: radioIndicator
                                        width: 20
                                        height: 20
                                        radius: 10
                                        border.color: parent.isChecked ? theme.accentColor : theme.borderColor
                                        border.width: 2
                                        color: parent.isChecked ? theme.accentColor : "transparent"
                                        
                                        Rectangle {
                                            anchors.centerIn: parent
                                            width: 8
                                            height: 8
                                            radius: 4
                                            color: parent.parent.isChecked ? "#ffffff" : "transparent"
                                        }
                                        
                                        MouseArea {
                                            anchors.fill: parent
                                            onClicked: {
                                                selectedParameterStyle = parent.parent.styleValue
                                            }
                                        }
                                    }
                                    
                                    Text {
                                        text: index < parameterStyleRadioGroup.availableStyles.length ? parameterStyleRadioGroup.availableStyles[index] : ""
                                        font.pixelSize: theme.fontSizeMd
                                        color: theme.textColor
                                        verticalAlignment: Text.AlignVCenter
                                        height: radioIndicator.height
                                        
                                        MouseArea {
                                            anchors.fill: parent
                                            onClicked: {
                                                selectedParameterStyle = parent.parent.styleValue
                                            }
                                        }
                                    }
                                }
                            }
                        }
                        
                        Text {
                            Layout.fillWidth: true
                            text: {
                                if (selectedParameterStyle === "positional") {
                                    return "Parameters are passed as values in order: bash script.sh John 5"
                                } else if (selectedParameterStyle === "named") {
                                    return "Parameters are passed as flag-value pairs: bash script.sh --name John --count 5"
                                } else if (selectedParameterStyle === "ansible") {
                                    return "Parameters are passed as extra vars: ansible-playbook script.yml -e name=John -e count=5"
                                }
                                return ""
                            }
                            font.pixelSize: 11
                            color: theme.secondaryTextColor
                            wrapMode: Text.WordWrap
                        }
                    }
                    
                    
                    Button {
                        visible: currentEntryMode === "manual"
                        text: "✏️ Edit Script Content"
                        Layout.preferredWidth: 150
                        background: Rectangle {
                            color: parent.hovered ? "#E8F4F8" : "#F5F5F5"
                            border.color: "#007acc"
                            border.width: 1
                            radius: 4
                        }
                        contentItem: Text {
                            text: parent.text
                            color: "#007acc"
                            font.pixelSize: 12
                            horizontalAlignment: Text.AlignHCenter
                            verticalAlignment: Text.AlignVCenter
                        }
                        onClicked: {
                            
                            manualScriptEditor.loadContent(manualScriptContent, languageField.currentText)
                        }
                    }
                    
                    
                    ColumnLayout {
                        Layout.fillWidth: true
                        spacing: 6
                        
                        Row {
                            spacing: 4
                            Text {
                                text: "Launch Command"
                                font.pixelSize: 14
                                font.bold: true
                                color: labelColor
                            }
                            Text {
                                text: "*"
                                font.pixelSize: 14
                                font.bold: true
                                color: "#dc3545"
                            }
                        }
                        
                        TextArea {
                            id: launchCommandField
                            Layout.fillWidth: true
                            Layout.preferredHeight: 100
                            placeholderText: getPlaceholderForMode()
                            placeholderTextColor: theme.secondaryTextColor || "#888888"
                            readOnly: !isLaunchCommandEditable
                            color: textColor
                            wrapMode: TextArea.Wrap
                            background: Rectangle {
                                color: isLaunchCommandEditable ? editableFieldBackground : fieldBackground
                                border.color: isLaunchCommandEditable ? editableFieldBorder : fieldBorder
                                border.width: 1
                                radius: 4
                            }
                            onTextChanged: {
                                
                                if (isLoadingScript) {
                                    console.log("[PARAM DEBUG] Skipping parameter detection (loading script)")
                                    return
                                }
                                
                                console.log("[PARAM DEBUG] launchCommandField.onTextChanged triggered")
                                console.log("[PARAM DEBUG]   - text:", text)
                                console.log("[PARAM DEBUG]   - currentEntryMode:", currentEntryMode)
                                console.log("[PARAM DEBUG]   - selectedLaunchMode:", selectedLaunchMode)
                                
                                
                                if (currentEntryMode === "direct" && text && text.trim() !== "") {
                                    var realtimeValidation = tfUtils.validateCommandRealtime(text)
                                    if (realtimeValidation.has_warning) {
                                        validationWarning = realtimeValidation.warning_message
                                    } else {
                                        validationWarning = ""
                                    }
                                }
                                
                                
                                
                                if (text && text.trim() !== "") {
                                    var shouldExtractParameters = false
                                    
                                    
                                    
                                    
                                    if (currentEntryMode === "direct") {
                                        shouldExtractParameters = true
                                        console.log("[PARAM DEBUG] shouldExtractParameters = true (direct mode)")
                                    } else if ((currentEntryMode === "import" || currentEntryMode === "manual") && selectedLaunchMode === "custom") {
                                        shouldExtractParameters = true
                                        console.log("[PARAM DEBUG] shouldExtractParameters = true (import/manual + custom mode)")
                                    } else {
                                        console.log("[PARAM DEBUG] shouldExtractParameters = false (mode not matched)")
                                    }
                                    
                                    console.log("[PARAM DEBUG] calling tfUtils.detectFromLaunchCommand...")
                                    var detected = tfUtils.detectFromLaunchCommand(text)
                                    console.log("[PARAM DEBUG] detectFromLaunchCommand returned:")
                                    console.log("[PARAM DEBUG]   - is_valid:", detected.is_valid)
                                    console.log("[PARAM DEBUG]   - error:", detected.error)
                                    console.log("[PARAM DEBUG]   - parameters count:", detected.parameters ? detected.parameters.length : 0)
                                    
                                    if (detected.is_valid && !detected.error) {
                                        
                                        if (detected.language && detected.language !== "") {
                                            var langIndex = languageField.find(detected.language)
                                            if (langIndex >= 0) {
                                                languageField.currentIndex = langIndex
                                            }
                                        }
                                        
                                        if (detected.interpreter && detected.interpreter !== "") {
                                            interpreterPathField.text = detected.interpreter
                                        }
                                        
                                        if (detected.interpreter_version && detected.interpreter_version !== "") {
                                            interpreterVersionField.text = detected.interpreter_version
                                        }
                                        
                                        
                                        if (currentEntryMode === "direct" && detected.file_path && detected.file_path !== "") {
                                            pathField.text = detected.file_path
                                            scriptPath = detected.file_path
                                        }
                                        
                                        
                                        if (shouldExtractParameters) {
                                            console.log("[PARAM DEBUG] Extracting parameters...")
                                            if (detected.parameters && detected.parameters.length > 0) {
                                                console.log("[PARAM DEBUG] Found", detected.parameters.length, "parameters, clearing list and adding...")
                                                parametersListModel.clear()
                                                for (var i = 0; i < detected.parameters.length; i++) {
                                                    var param = detected.parameters[i]
                                                    console.log("[PARAM DEBUG] Adding parameter:", param.name)
                                                    parametersListModel.append({
                                                        paramName: param.name,
                                                        paramDisplayName: param.display_name || param.name,
                                                        paramType: param.type,
                                                        paramDescription: param.description,
                                                        paramRequired: param.required,
                                                        paramDefault: param.default_value,
                                                        paramPosition: param.position,
                                                        paramIsFromPlaceholder: param.is_from_placeholder || false
                                                    })
                                                }
                                                console.log("[PARAM DEBUG] Parameters list model count:", parametersListModel.count)
                                            } else {
                                                console.log("[PARAM DEBUG] No parameters detected, clearing list")
                                                
                                                parametersListModel.clear()
                                            }
                                        } else {
                                            console.log("[PARAM DEBUG] NOT extracting parameters (shouldExtractParameters = false)")
                                        }
                                    } else {
                                        console.log("[PARAM DEBUG] Detection invalid or has error, skipping")
                                    }
                                } else {
                                    console.log("[PARAM DEBUG] Text is empty, skipping detection")
                                }
                            }
                        }
                        
                        RowLayout {
                            Layout.fillWidth: true
                            spacing: 8
                            
                            Text {
                                Layout.fillWidth: true
                                text: currentEntryMode === "direct" 
                                    ? "💡 Tip: Use ${param} for parameters. Example: git commit -m ${message}"
                                    : "💡 Tip: Use $SCRIPT for script file, ${param} for parameters. Example: python $SCRIPT ${input_file}"
                                font.pixelSize: 12
                                color: "#666666"
                                wrapMode: Text.WordWrap
                            }
                            
                            
                            Rectangle {
                                visible: launchCommandField.text.indexOf("$SCRIPT") !== -1
                                width: 80
                                height: 22
                                color: "#E8F5E9"
                                border.color: "#4CAF50"
                                border.width: 1
                                radius: 3
                                
                                Text {
                                    anchors.centerIn: parent
                                    text: "✓ $SCRIPT"
                                    color: "#4CAF50"
                                    font.pixelSize: 11
                                    font.bold: true
                                }
                            }
                        }
                        
                        
                        Rectangle {
                            id: slugWarning
                            Layout.fillWidth: true
                            height: 35
                            color: "#FFF3CD"
                            border.color: "#FF9800"
                            border.width: 1
                            radius: 4
                            visible: {
                                if (currentEntryMode !== "direct" && selectedLaunchMode === "custom") {
                                    if (launchCommandField.text) {
                                        return launchCommandField.text.indexOf("$SCRIPT") === -1
                                    }
                                }
                                return false
                            }
                            
                            RowLayout {
                                anchors.fill: parent
                                anchors.margins: 8
                                spacing: 8
                                
                                Text {
                                    text: "⚠"
                                    font.pixelSize: 16
                                    color: "#FF9800"
                                }
                                
                                Text {
                                    Layout.fillWidth: true
                                    text: "Warning: Command doesn't contain $SCRIPT. The script file won't be executed."
                                    font.pixelSize: 11
                                    color: "#856404"
                                    wrapMode: Text.WordWrap
                                }
                            }
                        }
                        
                        
                        Rectangle {
                            Layout.fillWidth: true
                            Layout.topMargin: 8
                            Layout.preferredHeight: commandPreviewText.implicitHeight + 16
                            visible: selectedLaunchMode === "auto" && parametersListModel.count > 0
                            color: theme.fieldBackground
                            radius: theme.radiusSm
                            border.color: theme.borderColor
                            border.width: 1
                            
                            Text {
                                id: commandPreviewText
                                anchors.fill: parent
                                anchors.margins: 8
                                text: {
                                    if (parametersListModel.count === 0 || selectedLaunchMode !== "auto") return ""
                                    
                                    
                                    var lang = languageField.currentText
                                    var style = selectedParameterStyle
                                    var count = parametersListModel.count
                                    
                                    
                                    var paramDefs = []
                                    for (var i = 0; i < parametersListModel.count; i++) {
                                        var item = parametersListModel.get(i)
                                        
                                        var dummy = item.paramName + item.paramType + (item.paramPosition || i)
                                        paramDefs.push({
                                            name: item.paramName,
                                            paramName: item.paramName,
                                            position: item.paramPosition || i,
                                            paramPosition: item.paramPosition || i,
                                            type: item.paramType,
                                            paramType: item.paramType,
                                            default: item.paramDefault,
                                            default_value: item.paramDefault,
                                            paramDefault: item.paramDefault
                                        })
                                    }
                                    
                                    
                                    var scriptName = pathField.text ? pathField.text.split('/').pop() : "script.sh"
                                    
                                    
                                    return generateCommandPreview(lang, scriptName, paramDefs, {}, style)
                                }
                                font.pixelSize: 10
                                font.family: "Monaco, 'Courier New', monospace"
                                color: theme.secondaryTextColor
                                wrapMode: Text.Wrap
                                verticalAlignment: Text.AlignVCenter
                            }
                        }
                    }
                    
                    
                    Rectangle {
                        Layout.fillWidth: true
                        Layout.preferredHeight: 50
                        visible: validationWarning !== ""
                        color: "#fff3cd"
                        border.color: "#ffc107"
                        border.width: 1
                        radius: 4
                        
                        RowLayout {
                            anchors.fill: parent
                            anchors.margins: 10
                            spacing: 10
                            
                            Text {
                                text: "⚠️"
                                font.pixelSize: 20
                            }
                            
                            Text {
                                Layout.fillWidth: true
                                text: validationWarning
                                color: "#856404"
                                font.pixelSize: 13
                                wrapMode: Text.WordWrap
                            }
                        }
                    }
                    
                    
                    ColumnLayout {
                        id: parametersSection
                        Layout.fillWidth: true
                        spacing: 8
                        visible: true
                        
                        RowLayout {
                            Layout.fillWidth: true
                            
                            Text {
                                text: "Parameters"
                                font.pixelSize: 14
                                font.bold: true
                                color: labelColor
                            }
                            
                            Item { Layout.fillWidth: true }
                            
                            
                            
                            Button {
                                text: "+ Add Parameter"
                                visible: currentEntryMode !== "direct" && selectedLaunchMode === "auto"
                                background: Rectangle {
                                    color: parent.hovered ? "#0056b3" : "#007acc"
                                    radius: 4
                                }
                                contentItem: Text {
                                    text: parent.text
                                    color: "#ffffff"
                                    font.pixelSize: 12
                                    horizontalAlignment: Text.AlignHCenter
                                    verticalAlignment: Text.AlignVCenter
                                }
                                onClicked: addParameter()
                            }
                        }
                        
                        
                        Repeater {
                            model: parametersListModel
                            
                            delegate: Rectangle {
                                Layout.fillWidth: true
                                Layout.bottomMargin: 12
                                height: paramContent.implicitHeight + 14
                                color: Qt.darker(cardBackground, 1.05)
                                radius: 6
                                border.color: borderColor
                                border.width: 1
                                
                                
                                Rectangle {
                                    anchors.fill: parent
                                    anchors.topMargin: 2
                                    anchors.leftMargin: 2
                                    color: "#20000000"
                                    radius: parent.radius
                                    z: -1
                                }
                                
                                ColumnLayout {
                                    id: paramContent
                                    anchors.fill: parent
                                    anchors.leftMargin: 12
                                    anchors.rightMargin: 12
                                    anchors.topMargin: 6
                                    anchors.bottomMargin: 8
                                    spacing: 6
                                    
                                    
                                    RowLayout {
                                        Layout.fillWidth: true
                                        spacing: 8
                                        
                                        
                                        ColumnLayout {
                                            Layout.preferredWidth: 140
                                            spacing: 4
                                            
                                            Row {
                                                spacing: 4
                                                Text {
                                                    text: "Parameter Name"
                                                    font.pixelSize: 11
                                                    color: theme.secondaryTextColor
                                                }
                                                Text {
                                                    text: "*"
                                                    font.pixelSize: 11
                                                    font.bold: true
                                                    color: "#dc3545"
                                                }
                                            }
                                            
                                            TextField {
                                                Layout.fillWidth: true
                                                placeholderText: "param_name"
                                                placeholderTextColor: theme.secondaryTextColor || "#888888"
                                                text: model.paramName || ""
                                                readOnly: model.paramIsFromPlaceholder || false
                                                color: textColor
                                                onTextChanged: {
                                                    if (!model.paramIsFromPlaceholder) {
                                                        parametersListModel.setProperty(index, "paramName", text)
                                                    }
                                                }
                                                background: Rectangle {
                                                    color: (model.paramIsFromPlaceholder || false) ? fieldBackground : editableFieldBackground
                                                    border.color: (model.paramIsFromPlaceholder || false) ? fieldBorder : editableFieldBorder
                                                    border.width: 1
                                                    radius: 4
                                                }
                                            }
                                        }
                                        
                                        
                                        ColumnLayout {
                                            Layout.fillWidth: true
                                            spacing: 4
                                            
                                            Text {
                                                text: "Display Name"
                                                font.pixelSize: 11
                                                color: theme.secondaryTextColor
                                            }
                                            
                                            TextField {
                                                Layout.fillWidth: true
                                                placeholderText: "Friendly name for UI"
                                                placeholderTextColor: theme.secondaryTextColor || "#888888"
                                                text: model.paramDisplayName || ""
                                                color: textColor
                                                onTextChanged: parametersListModel.setProperty(index, "paramDisplayName", text)
                                                background: Rectangle {
                                                    color: editableFieldBackground
                                                    border.color: editableFieldBorder
                                                    border.width: 1
                                                    radius: 4
                                                }
                                            }
                                        }
                                        
                                        
                                        ColumnLayout {
                                            Layout.preferredWidth: 110
                                            spacing: 4
                                            
                                            Text {
                                                text: "Type"
                                                font.pixelSize: 11
                                                color: theme.secondaryTextColor
                                            }
                                            
                                            AIComboBox {
                                                id: typeComboBox
                                                Layout.fillWidth: true
                                                Layout.preferredHeight: 28
                                                model: ["string", "int", "bool"]
                                                property bool initializing: true
                                                
                                                currentIndex: {
                                                    
                                                    var typeValue = paramType || "string"
                                                    console.log("Binding typeComboBox for parameter:", paramName, "type:", typeValue)
                                                    for (var i = 0; i < typeComboBox.model.length; i++) {
                                                        if (typeComboBox.model[i] === typeValue) {
                                                            console.log("Set typeComboBox currentIndex to:", i, "for type:", typeValue)
                                                            return i
                                                        }
                                                    }
                                                    return 0 
                                                }
                                                Component.onCompleted: {
                                                    
                                                    Qt.callLater(function() {
                                                        initializing = false
                                                    })
                                                }
                                                onCurrentTextChanged: {
                                                    var oldType = parametersListModel.get(index).paramType
                                                    parametersListModel.setProperty(index, "paramType", currentText)
                                                    
                                                    
                                                    
                                                    if (initializing || oldType === currentText) {
                                                        console.log("Preserving existing paramDefault during load")
                                                        return
                                                    }
                                                    
                                                    console.log("Type changed from", oldType, "to", currentText, "- setting new default")
                                                    
                                                    if (currentText === "bool") {
                                                        parametersListModel.setProperty(index, "paramDefault", "false")
                                                    } else if (currentText === "int") {
                                                        parametersListModel.setProperty(index, "paramDefault", "0")
                                                    } else {
                                                        parametersListModel.setProperty(index, "paramDefault", "")
                                                    }
                                                }
                                            }
                                        }
                                        
                                        
                                        RowLayout {
                                            Layout.alignment: Qt.AlignBottom
                                            spacing: 8
                                            
                                            AICheckBox {
                                                text: "Required"
                                                checked: model.paramRequired || false
                                                onCheckedChanged: parametersListModel.setProperty(index, "paramRequired", checked)
                                                
                                                Component.onCompleted: {
                                                    console.log("ScriptReviewForm: AICheckBox 'Required' loaded for parameter", index)
                                                }
                                            }
                                            
                                            Button {
                                                text: "×"
                                                font.pixelSize: 18
                                                Layout.preferredWidth: 30
                                                Layout.preferredHeight: 30
                                                background: Rectangle {
                                                    color: parent.hovered ? "#dc3545" : "#f8f9fa"
                                                    radius: 4
                                                }
                                                contentItem: Text {
                                                    text: parent.text
                                                    color: parent.parent.hovered ? "#ffffff" : "#666666"
                                                    horizontalAlignment: Text.AlignHCenter
                                                    verticalAlignment: Text.AlignVCenter
                                                }
                                                onClicked: removeParameter(index)
                                            }
                                        }
                                    }
                                    
                                    
                                    ColumnLayout {
                                        Layout.fillWidth: true
                                        spacing: 4
                                        
                                        Text {
                                            text: "Default Value"
                                            font.pixelSize: 11
                                            color: theme.secondaryTextColor
                                        }
                                        
                                        Loader {
                                            Layout.fillWidth: true
                                            sourceComponent: {
                                                if (model.paramType === "bool") {
                                                    return boolDefaultComponent
                                                } else if (model.paramType === "file" || model.paramType === "directory") {
                                                    return fileDefaultComponent
                                                } else {
                                                    return textDefaultComponent
                                                }
                                            }
                                            
                                            property int delegateIndex: index  
                                            
                                            property string currentDefault: {
                                                var val = model.paramDefault || ""
                                                console.log("Loader currentDefault binding updated for param", delegateIndex, "value:", val)
                                                return val
                                            }
                                            property string currentType: model.paramType
                                            
                                            onLoaded: {
                                                
                                                if (item && item.hasOwnProperty("myIndex")) {
                                                    item.myIndex = delegateIndex
                                                    console.log("Set myIndex for loaded item to:", delegateIndex)
                                                }
                                            }
                                            
                                            Component {
                                                id: textDefaultComponent
                                                TextField {
                                                    property int myIndex: -1
                                                    font.pixelSize: 12
                                                    text: parent.currentDefault
                                                    placeholderText: parent.currentType === "int" ? "Enter number" : "Optional default value"
                                                    placeholderTextColor: theme.secondaryTextColor || "#888888"
                                                    color: textColor
                                                    Component.onCompleted: {
                                                        
                                                        var p = parent
                                                        while (p && !p.hasOwnProperty("index")) {
                                                            p = p.parent
                                                        }
                                                        if (p) {
                                                            myIndex = p.index
                                                        }
                                                    }
                                                    onTextChanged: {
                                                        if (myIndex >= 0) {
                                                            parametersListModel.setProperty(myIndex, "paramDefault", text)
                                                        }
                                                    }
                                                    background: Rectangle {
                                                        color: editableFieldBackground
                                                        border.color: editableFieldBorder
                                                        border.width: 1
                                                        radius: 4
                                                    }
                                                }
                                            }
                                            
                                            Component {
                                                id: boolDefaultComponent
                                                AICheckBox {
                                                    property int myIndex: -1  
                                                    property bool initializing: true
                                                    
                                                    checked: {
                                                        var defaultVal = parent.currentDefault
                                                        console.log("AICheckBox (boolDefault) binding evaluated, currentDefault:", defaultVal)
                                                        return defaultVal === "true" || defaultVal === true
                                                    }
                                                    
                                                    text: "Default to true"
                                                    font.pixelSize: 12
                                                    Component.onCompleted: {
                                                        console.log("ScriptReviewForm: AICheckBox 'boolDefault' loaded for parameter", myIndex)
                                                        
                                                        Qt.callLater(function() {
                                                            initializing = false
                                                            console.log("AICheckBox initialization complete, checked:", checked, "currentDefault:", parent.currentDefault)
                                                        })
                                                    }
                                                    onCheckedChanged: {
                                                        if (initializing) {
                                                            console.log("AICheckBox changed during initialization, ignoring")
                                                            return
                                                        }
                                                        console.log("AICheckBox changed, checked:", checked, "myIndex:", myIndex)
                                                        if (myIndex >= 0) {
                                                            parametersListModel.setProperty(myIndex, "paramDefault", checked ? "true" : "false")
                                                            console.log("Updated paramDefault to:", checked ? "true" : "false")
                                                        } else {
                                                            console.log("ERROR: myIndex is invalid:", myIndex)
                                                        }
                                                    }
                                                }
                                            }
                                            
                                            Component {
                                                id: fileDefaultComponent
                                                RowLayout {
                                                    spacing: 8
                                                    TextField {
                                                        Layout.fillWidth: true
                                                        font.pixelSize: 12
                                                        text: parent.parent.currentDefault
                                                        placeholderText: parent.parent.currentType === "file" ? "Select default file" : "Select default directory"
                                                        placeholderTextColor: theme.secondaryTextColor || "#888888"
                                                        color: textColor
                                                        readOnly: true
                                                        background: Rectangle {
                                                            color: editableFieldBackground
                                                            border.color: editableFieldBorder
                                                            border.width: 1
                                                            radius: 4
                                                        }
                                                    }
                                                    Button {
                                                        property int myIndex: -1
                                                        text: "Browse"
                                                        Component.onCompleted: {
                                                            
                                                            var p = parent
                                                            while (p && !p.hasOwnProperty("index")) {
                                                                p = p.parent
                                                            }
                                                            if (p) {
                                                                myIndex = p.index
                                                            }
                                                        }
                                                        onClicked: {
                                                            var isFile = parent.parent.currentType === "file"
                                                            if (isFile) {
                                                                defaultFileDialog.currentIndex = myIndex
                                                                defaultFileDialog.open()
                                                            } else {
                                                                defaultFolderDialog.currentIndex = myIndex
                                                                defaultFolderDialog.open()
                                                            }
                                                        }
                                                    }
                                                }
                                            }
                                        }
                                    }
                                    
                                    
                                    ColumnLayout {
                                        Layout.fillWidth: true
                                        Layout.bottomMargin: 0
                                        spacing: 4
                                        
                                        Text {
                                            text: "Description"
                                            font.pixelSize: 11
                                            color: theme.secondaryTextColor
                                        }
                                        
                                        TextField {
                                            Layout.fillWidth: true
                                            placeholderText: "Help text for this parameter"
                                            placeholderTextColor: theme.secondaryTextColor || "#888888"
                                            text: model.paramDescription || ""
                                            color: textColor
                                            onTextChanged: parametersListModel.setProperty(index, "paramDescription", text)
                                            background: Rectangle {
                                                color: editableFieldBackground
                                                border.color: editableFieldBorder
                                                border.width: 1
                                                radius: 4
                                            }
                                        }
                                    }
                                }
                            }
                        }
                    }
                    
                    
                    ColumnLayout {
                        Layout.fillWidth: true
                        spacing: 6
                        visible: currentEntryMode !== "direct"
                        
                        Text {
                            text: "Language"
                            font.pixelSize: 14
                            font.bold: true
                            color: labelColor
                        }
                        
                        AIComboBox {
                            id: languageField
                            Layout.fillWidth: true
                            model: ["bash", "python", "javascript", "ansible", "ruby", "perl", "php"]
                            editable: true
                        }
                    }
                    
                    
                    ColumnLayout {
                        id: pythonVersionGroup
                        Layout.fillWidth: true
                        spacing: 6
                        visible: false
                        
                        Text {
                            text: "Python Version"
                            font.pixelSize: 14
                            font.bold: true
                            color: labelColor
                        }
                        
                        AIComboBox {
                            id: pythonVersionField
                            Layout.fillWidth: true
                            model: ["python3", "python", "python3.11", "python3.12", "python3.13"]
                        }
                    }
                    
                    
                    ColumnLayout {
                        Layout.fillWidth: true
                        spacing: 6
                        visible: currentEntryMode !== "direct"
                        
                        Text {
                            text: "Interpreter Path"
                            font.pixelSize: 14
                            font.bold: true
                            color: labelColor
                        }
                        
                        TextField {
                            id: interpreterPathField
                            Layout.fillWidth: true
                            readOnly: true
                            color: textColor
                            background: Rectangle {
                                color: fieldBackground
                                border.color: fieldBorder
                                border.width: 1
                                radius: 4
                            }
                        }
                    }
                    
                    
                    ColumnLayout {
                        Layout.fillWidth: true
                        spacing: 6
                        visible: currentEntryMode !== "direct"
                        
                        Text {
                            text: "Interpreter Version"
                            font.pixelSize: 14
                            font.bold: true
                            color: labelColor
                        }
                        
                        TextField {
                            id: interpreterVersionField
                            Layout.fillWidth: true
                            readOnly: true
                            color: textColor
                            background: Rectangle {
                                color: fieldBackground
                                border.color: fieldBorder
                                border.width: 1
                                radius: 4
                            }
                        }
                    }
                    
                    
                    ColumnLayout {
                        Layout.fillWidth: true
                        spacing: 6
                        visible: currentEntryMode !== "direct"
                        
                        Text {
                            text: "Script Path"
                            font.pixelSize: 14
                            font.bold: true
                            color: labelColor
                        }
                        
                        TextField {
                            id: pathField
                            Layout.fillWidth: true
                            readOnly: true
                            color: textColor
                            background: Rectangle {
                                color: fieldBackground
                                border.color: fieldBorder
                                border.width: 1
                                radius: 4
                            }
                        }
                    }
                    
                    
                    ColumnLayout {
                        Layout.fillWidth: true
                        spacing: 6
                        visible: currentEntryMode !== "direct"
                        
                        Text {
                            text: "Location"
                            font.pixelSize: 14
                            font.bold: true
                            color: labelColor
                        }
                        
                        TextField {
                            id: locationField
                            Layout.fillWidth: true
                            readOnly: true
                            color: textColor
                            background: Rectangle {
                                color: fieldBackground
                                border.color: fieldBorder
                                border.width: 1
                                radius: 4
                            }
                        }
                    }
                }
                
                
                ColumnLayout {
                    id: eventTriggersSection
                    Layout.fillWidth: true
                    Layout.topMargin: 20
                    spacing: 8
                    visible: true
                    
                    RowLayout {
                        Layout.fillWidth: true
                        
                        Text {
                            text: "Event Triggers"
                            font.pixelSize: 14
                            font.bold: true
                            color: labelColor
                        }
                        
                        Item { Layout.fillWidth: true }
                        
                        Button {
                            text: "+ Add Trigger"
                            background: Rectangle {
                                color: parent.hovered ? "#0056b3" : "#007acc"
                                radius: 4
                            }
                            contentItem: Text {
                                text: parent.text
                                color: "#ffffff"
                                font.pixelSize: 12
                                horizontalAlignment: Text.AlignHCenter
                                verticalAlignment: Text.AlignVCenter
                            }
                            onClicked: {
                                eventTriggersListModel.append({
                                    trigger_type: "startup",
                                    enabled: true,
                                    config: JSON.stringify({})  
                                })
                            }
                        }
                    }
                    
                    Text {
                        text: "Run this script automatically based on events"
                        font.pixelSize: 11
                        color: theme.secondaryTextColor
                        Layout.fillWidth: true
                    }
                    
                    
                    Repeater {
                        model: eventTriggersListModel
                        
                        delegate: AIEventTriggerCard {
                            Layout.fillWidth: true
                            Layout.bottomMargin: 12
                            triggerData: model
                            myIndex: index
                            
                            onRemoveTrigger: function(idx) {
                                eventTriggersListModel.remove(idx)
                            }
                            
                            onTriggerChanged: function(idx, newConfig) {
                                
                                if (idx >= 0 && idx < eventTriggersListModel.count && newConfig) {
                                    eventTriggersListModel.setProperty(idx, "config", newConfig)
                                    console.log("Trigger", idx, "config updated:", newConfig)
                                }
                            }
                            
                            onTriggerTypeChanged: function(idx, newType) {
                                if (idx >= 0 && idx < eventTriggersListModel.count) {
                                    eventTriggersListModel.setProperty(idx, "trigger_type", newType)
                                    console.log("Trigger", idx, "type updated:", newType)
                                }
                            }
                            
                            onTriggerEnabledChanged: function(idx, newEnabled) {
                                if (idx >= 0 && idx < eventTriggersListModel.count) {
                                    eventTriggersListModel.setProperty(idx, "enabled", newEnabled)
                                    console.log("Trigger", idx, "enabled updated:", newEnabled)
                                }
                            }
                        }
                    }
                    
                    Text {
                        visible: eventTriggersListModel.count === 0
                        text: "No event triggers configured. Click '+ Add Trigger' to add one."
                        font.pixelSize: 11
                        font.italic: true
                        color: theme.secondaryTextColor
                        Layout.fillWidth: true
                        Layout.topMargin: 5
                    }
                }
                
                
                AICheckBox {
                    id: autoOpenOutputCheckbox
                    text: "Auto-open output window when running"
                    checked: true
                    Layout.fillWidth: true
                    Layout.topMargin: 10
                }
                
                
                Text {
                    Layout.fillWidth: true
                    visible: saveError !== ""
                    text: saveError
                    color: "#dc3545"
                    font.pixelSize: 13
                    wrapMode: Text.WordWrap
                    Layout.topMargin: 10
                }
                
            }
            }
            }
            
            
            Rectangle {
                Layout.fillWidth: true
                Layout.preferredHeight: 76
                color: (typeof TaskForgeModule.ThemeManager !== 'undefined' && TaskForgeModule.ThemeManager.currentMode === TaskForgeModule.ThemeManager.Dark) ? "#2A2A2A" : "#F5F5F5"
                border.color: (typeof TaskForgeModule.ThemeManager !== 'undefined' && TaskForgeModule.ThemeManager.currentMode === TaskForgeModule.ThemeManager.Dark) ? "#404040" : "#E0E0E0"
                border.width: 1
                
                RowLayout {
                    anchors.fill: parent
                    anchors.margins: 12
                    spacing: 8
                    
                    Item { Layout.fillWidth: true }
                    
                    Button {
                        text: "Cancel"
                        Layout.preferredHeight: 36
                        Layout.minimumWidth: 100
                        background: Rectangle {
                            color: parent.hovered ? ((typeof TaskForgeModule.ThemeManager !== 'undefined' && TaskForgeModule.ThemeManager.currentMode === TaskForgeModule.ThemeManager.Dark) ? Qt.lighter(theme.cardBackground, 1.2) : "#f8f9fa") : theme.cardBackground
                            border.color: theme.borderColor
                            border.width: 1
                            radius: theme.radiusSm || 4
                            
                            Behavior on color {
                                ColorAnimation {
                                    duration: 150
                                }
                            }
                        }
                        contentItem: Text {
                            text: parent.text
                            color: textColor
                            font.pixelSize: theme.fontSizeMd || 14
                            horizontalAlignment: Text.AlignHCenter
                            verticalAlignment: Text.AlignVCenter
                        }
                        onClicked: {
                            hide()
                        }
                    }
                    
                    Button {
                        text: isEditMode ? "Update Script" : "Save Script"
                        Layout.preferredHeight: 36
                        Layout.minimumWidth: 120
                        enabled: validateForm()
                        background: Rectangle {
                            color: parent.enabled ? (parent.hovered ? "#0056b3" : "#007acc") : "#CCCCCC"
                            radius: theme.radiusSm || 4
                            
                            Behavior on color {
                                ColorAnimation {
                                    duration: 150
                                }
                            }
                        }
                        contentItem: Text {
                            text: parent.text
                            color: "#ffffff"
                            font.pixelSize: theme.fontSizeMd || 14
                            font.bold: true
                            horizontalAlignment: Text.AlignHCenter
                            verticalAlignment: Text.AlignVCenter
                        }
                        onClicked: {
                            
                            if (currentEntryMode !== "direct" && selectedLaunchMode === "custom") {
                                if (!launchCommandField.text.includes("$SCRIPT")) {
                                    console.error("Custom command must include $SCRIPT")
                                    
                                    return
                                }
                            }
                            
                            
                            if (currentEntryMode === "manual" && manualScriptContent) {
                                
                                var filename = manualScriptFilename || (aliasField.text.replace(/\s+/g, '_') + "." + getExtensionForLanguage(languageField.currentText))
                                var result = tfUtils.saveManualScriptContent(manualScriptContent, filename)
                                if (!result.success) {
                                    console.error("Failed to save manual script:", result.error)
                                    return
                                }
                                
                                
                                scriptPath = result.path || ""
                                pathField.text = result.path || ""
                                
                                
                                if (launchCommandField.text.indexOf("$SCRIPT") !== -1) {
                                    launchCommandField.text = launchCommandField.text.replace(/\$SCRIPT/g, result.path || "")
                                }
                            }
                            
                            
                            
                            
                            
                            
                            if (!aliasField.text || aliasField.text.trim() === "") {
                                console.error("[onClicked] Validation failed: Alias is required")
                                saveError = "Alias is required"
                                return
                            }
                            
                            
                            if (!isEditMode) {
                                var isValid = false
                                var errorMsg = ""
                                
                                if (currentEntryMode === "direct") {
                                    var validation = tfUtils.validateDirectCommand(launchCommandField.text)
                                    isValid = validation.is_valid
                                    errorMsg = validation.error
                                } else if (currentEntryMode === "import") {
                                    var validation = tfUtils.validateImportedFile(pathField.text)
                                    isValid = validation.is_valid
                                    errorMsg = validation.error
                                } else if (currentEntryMode === "manual") {
                                    if (!scriptPath || scriptPath === "" || !manualScriptContent) {
                                        isValid = false
                                        errorMsg = "Please create a script first"
                                    } else {
                                        isValid = true
                                    }
                                }
                                
                                if (!isValid) {
                                    console.error("[onClicked] Validation failed:", errorMsg)
                                    saveError = errorMsg || "Validation failed"
                                    return
                                }
                            } else {
                                
                                
                                if (currentEntryMode === "direct") {
                                    if (!launchCommandField.text || launchCommandField.text.trim() === "") {
                                        console.error("[onClicked] Edit mode validation failed: Launch command is required for direct mode")
                                        saveError = "Launch command is required"
                                        return
                                    }
                                } else if (currentEntryMode === "import") {
                                    if (!scriptPath || scriptPath.trim() === "") {
                                        console.error("[onClicked] Edit mode validation failed: Script path is required for import mode")
                                        saveError = "Script path is required"
                                        return
                                    }
                                } else if (currentEntryMode === "manual") {
                                    if (!manualScriptContent || manualScriptContent.trim() === "") {
                                        console.error("[onClicked] Edit mode validation failed: Script content is required for manual mode")
                                        saveError = "Script content is required"
                                        return
                                    }
                                    if (!manualScriptFilename || manualScriptFilename.trim() === "") {
                                        console.error("[onClicked] Edit mode validation failed: Script filename is required for manual mode")
                                        saveError = "Script filename is required"
                                        return
                                    }
                                }
                            }
                            
                            
                            var params = []
                            for (var i = 0; i < parametersListModel.count; i++) {
                                var item = parametersListModel.get(i)
                                params.push({
                                    name: item.paramName,
                                    display_name: item.paramDisplayName || item.paramName,
                                    type: item.paramType,
                                    description: item.paramDescription,
                                    required: item.paramRequired,
                                    default: item.paramDefault,
                                    position: i + 1
                                })
                            }
                            
                            
                            var triggers = []
                            for (var j = 0; j < eventTriggersListModel.count; j++) {
                                var trigger = eventTriggersListModel.get(j)
                                
                                
                                var configObj = {}
                                if (trigger.config) {
                                    if (typeof trigger.config === 'string') {
                                        try {
                                            configObj = JSON.parse(trigger.config)
                                        } catch (e) {
                                            configObj = {}
                                        }
                                    } else {
                                        configObj = trigger.config
                                    }
                                }
                                
                                
                                if (trigger.trigger_type === "time_interval") {
                                    if (!configObj.interval_value || !configObj.interval_type) {
                                        console.error("Time interval trigger requires interval value and type")
                                        saveError = "Please fill all fields for time interval trigger"
                                        return
                                    }
                                    if (parseInt(configObj.interval_value) <= 0) {
                                        console.error("Interval value must be greater than 0")
                                        saveError = "Interval value must be greater than 0"
                                        return
                                    }
                                }
                                
                                triggers.push({
                                    trigger_type: trigger.trigger_type,
                                    enabled: trigger.enabled,
                                    config: configObj
                                })
                            }
                            
                            
                            var scriptType = "external"
                            if (currentEntryMode === "manual" || isManualScript) {
                                scriptType = "internal"
                            }
                            
                            
                            var finalLaunchCommand = launchCommandField.text
                            if (currentEntryMode === "import" && finalLaunchCommand.indexOf("$SCRIPT") !== -1) {
                                finalLaunchCommand = finalLaunchCommand.replace(/\$SCRIPT/g, scriptPath)
                            }
                            
                            
                            var scriptData = {
                                _id: isEditMode ? editingScriptId : (metadata._id || ""),
                                path: scriptPath,
                                alias: aliasField.text,
                                section: sectionField.selectedSectionName || "Default",
                                section_id: (function() {
                                    var sid = sectionField.selectedSectionId || (typeof SectionService !== 'undefined' ? SectionService.getDefaultSectionId() : "00000000-0000-0000-0000-000000000000")
                                    
                                    if (sid && typeof sid === 'string') {
                                        sid = sid.replace(/[{}]/g, '')
                                    }
                                    return sid
                                })(),
                                language: languageField.currentText,
                                interpreter_path: interpreterPathField.text,
                                interpreter_version: pythonVersionGroup.visible ? pythonVersionField.currentText : interpreterVersionField.text,
                                script_type: scriptType,
                                parameters: JSON.stringify(params),
                                parameter_style: selectedLaunchMode === "auto" ? selectedParameterStyle : null,  
                                launch_command: finalLaunchCommand,
                                launch_mode: selectedLaunchMode,
                                script_entry_mode: currentEntryMode,
                                original_file_path: currentEntryMode === "import" ? scriptPath : null,
                                script_content: manualScriptContent,
                                kill_timeout: 5000,
                                is_manual: scriptType === "internal",
                                auto_open_output: autoOpenOutputCheckbox.checked,
                                event_triggers: JSON.stringify(triggers)
                            }
                            
                            console.log(isEditMode ? "Updating" : "Saving", "script:", aliasField.text, "Entry mode:", currentEntryMode)
                            
                            saveError = ""  
                            
                            var success = false
                            if (isEditMode) {
                                success = tfUtils.updateScriptMetadata(scriptData)
                            } else {
                                success = tfUtils.saveScriptWithMetadata(scriptData, scriptType === "internal")
                            }
                            
                            if (success) {
                                console.log("Script saved successfully!")
                                
                                
                                
                                
                                console.log("Saving", triggers.length, "event triggers")
                                
                                scriptSaved()
                                hide()
                            } else {
                                console.error("Failed to save script:", aliasField.text)
                                saveError = "Failed to save script. Please check the logs for details."
                            }
                        }
                    }
                }
            }
        }
    }
    
    
    ManualScriptEditor {
        id: manualScriptEditor
        onScriptSaved: function(content, filename) {
            
            if (isEditMode && isManualScript) {
                
                var scriptData = {
                    _id: editingScriptId,
                    script_content: content
                }
                tfUtils.updateScriptMetadata(scriptData)
            }
            manualScriptEditor.hide()
        }
    }
    
    
    onEditScriptContent: {
        if (isEditMode && isManualScript) {
            var content = tfUtils.getScriptContent(scriptPath)
            var language = languageField.currentText
            manualScriptEditor.loadContent(content, language)
        }
    }
    
    FileDialog {
        id: importFileDialog
        title: "Import Script from File"
        nameFilters: ["All files (*)"]
        onAccepted: {
            var filePath = importFileDialog.selectedFile.toString()
            console.log("Importing file:", filePath)
            
            
            var validation = tfUtils.validateImportedFile(filePath)
            if (!validation.is_valid) {
                console.error("File validation failed:", validation.error)
                
                return
            }
            
            
            var metadata = validation.metadata
            pathField.text = metadata.path
            
            
            if (metadata.language) {
                var langIndex = languageField.find(metadata.language)
                if (langIndex >= 0) {
                    languageField.currentIndex = langIndex
                } else {
                    languageField.editText = metadata.language
                    languageField.currentIndex = -1
                }
            }
            
            interpreterPathField.text = metadata.interpreter_path || ""
            interpreterVersionField.text = metadata.interpreter_version || ""
            
            
            selectedLaunchMode = "auto"
            if (launchModeControl) {
                launchModeControl.currentIndex = 0
            }
            
            
            updateLaunchCommandState()
            
            
            scriptPath = metadata.path
            
            console.log("File imported successfully:", metadata.path)
        }
        
        onRejected: {
            
            if (currentEntryMode === "import") {
                currentEntryMode = "direct"
                isLaunchCommandEditable = true
            }
        }
    }
    
    FileDialog {
        id: defaultFileDialog
        title: "Select Default File"
        nameFilters: ["All files (*)"]
        property int currentIndex: -1
        onAccepted: {
            if (currentIndex >= 0) {
                var filePath = defaultFileDialog.selectedFile.toString()
                filePath = filePath.replace(/^file:\/\//, '')
                parametersListModel.setProperty(currentIndex, "paramDefault", filePath)
            }
        }
    }
    
    FolderDialog {
        id: defaultFolderDialog
        title: "Select Default Directory"
        property int currentIndex: -1
        onAccepted: {
            if (currentIndex >= 0) {
                var folderPath = defaultFolderDialog.selectedFolder.toString()
                folderPath = folderPath.replace(/^file:\/\//, '')
                parametersListModel.setProperty(currentIndex, "paramDefault", folderPath)
            }
        }
    }
    
    
    Connections {
        target: manualScriptEditor
        function onScriptSaved(content, filename) {
            console.log("Manual script content received:", filename)
            
            
            manualScriptContent = content
            manualScriptFilename = filename
            isManualScript = true
            
            
            var validation = tfUtils.validateManualScript(content)
            if (!validation.is_valid) {
                console.error("Invalid script content:", validation.error)
                return
            }
            
            
            if (validation.language) {
                var langIndex = languageField.find(validation.language)
                if (langIndex >= 0) {
                    languageField.currentIndex = langIndex
                } else {
                    languageField.editText = validation.language
                    languageField.currentIndex = -1
                }
            }
            
            
            selectedLaunchMode = "auto"
            if (launchModeControl) {
                launchModeControl.currentIndex = 0
            }
            
            
            updateLaunchCommandState()
            
            
            manualScriptFilename = filename
            futureScriptPath = tfUtils.getScriptSavePath(filename)
            pathField.text = futureScriptPath
            locationField.text = "Internal Storage"
            
            console.log("Manual script prepared")
        }
    }
}