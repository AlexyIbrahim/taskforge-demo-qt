import TaskForge 1.0
import QtQuick 2.15
import QtQuick.Controls 2.15
import QtQuick.Layouts 1.15

Item {
    id: scriptCard
    height: cardRect.height
    
    
    readonly property bool enableInlineParameters: false
    
    
    property var scriptModel: modelData || null
    property bool isSelected: false
    property bool hasSchedule: false
    property var outputWindowManager: null
    
    
    signal showParameterDialog(var scriptModel)
    
    
    signal editScriptRequested(var scriptModel)
    
    
    property var parameterValues: ({})
    
    
    property var theme: ThemeManager.currentTheme
    
    
    onThemeChanged: {
        console.log("ModernScriptCard: theme changed")
        console.log("  - new theme.cardBackground:", theme.cardBackground)
        console.log("  - new theme.textColor:", theme.textColor)
    }
    
    
    property bool isDarkMode: ThemeManager.currentMode === ThemeManager.Dark
    property color cardColor: isSelected ? 
        (isDarkMode ? "#2D4A5A" : "#E3F2FD") : 
        theme.cardBackground
    property color borderColor: isSelected ? 
        (isDarkMode ? "#4A9EFF" : "#2196F3") : 
        theme.borderColor
    property color textColor: theme.textColor
    property color secondaryTextColor: theme.secondaryTextColor
    
    
    property int queueLength: 0
    
    
    Connections {
        target: typeof scriptOrchestrator !== 'undefined' ? scriptOrchestrator : null
        function onScriptQueued(scriptPath, queuePosition) {
            if (scriptModel && scriptPath === scriptModel.path) {
                queueLength = typeof scriptOrchestrator !== 'undefined' ? scriptOrchestrator.getQueueLength(scriptModel.path) : 0
            }
        }
        function onScriptFinished(scriptPath, success) {
            if (scriptModel && scriptPath === scriptModel.path) {
                queueLength = typeof scriptOrchestrator !== 'undefined' ? scriptOrchestrator.getQueueLength(scriptModel.path) : 0
            }
        }
    }
    
    
    Component.onCompleted: {
        console.log("ModernScriptCard: Component.onCompleted")
        console.log("  - currentMode:", ThemeManager.currentMode)
        console.log("  - isDarkMode:", isDarkMode)
        console.log("  - theme.cardBackground:", theme.cardBackground)
        console.log("  - theme.textColor:", theme.textColor)
        console.log("  - cardColor:", cardColor)
        console.log("  - textColor:", textColor)
        
        
        if (scriptModel && typeof scriptOrchestrator !== 'undefined') {
            queueLength = scriptOrchestrator.getQueueLength(scriptModel.path)
        }
    }
    
    Rectangle {
        id: cardRect
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.top: parent.top
        height: contentColumn.height + 32
        radius: 12
        color: cardColor
        border.color: borderColor
        border.width: isSelected ? 2 : 1
        
        
        Rectangle {
            anchors.fill: parent
            anchors.topMargin: 2
            anchors.leftMargin: 2
            radius: parent.radius
            color: isDarkMode ? "#1AFFFFFF" : "#1A000000"
            z: -1
        }
        
        
        MouseArea {
            anchors.fill: parent
            hoverEnabled: true
            propagateComposedEvents: true
            acceptedButtons: Qt.LeftButton | Qt.RightButton
            onEntered: cardRect.color = isSelected ? (isDarkMode ? "#2D4A5A" : "#E3F2FD") : (isDarkMode ? "#353535" : "#F5F5F5")
            onExited: cardRect.color = cardColor
            onClicked: function(mouse) {
                if (mouse.button === Qt.LeftButton) {
                    scriptCard.isSelected = !scriptCard.isSelected
                    mouse.accepted = true
                } else if (mouse.button === Qt.RightButton) {
                    contextMenu.popup()
                    mouse.accepted = true
                } else {
                    mouse.accepted = false
                }
            }
            onPressed: function(mouse) {
                
                if (mouse.button === Qt.LeftButton) {
                    mouse.accepted = false
                }
            }
        }
        
        
        Menu {
            id: contextMenu
            
            MenuItem {
                text: "Delete Script"
                icon.name: "edit-delete"
                onTriggered: {
                    deleteConfirmationDialog.open()
                }
            }
        }
        
        
        Dialog {
            id: deleteConfirmationDialog
            title: "Delete Script"
            width: 400
            
            property string scriptName: scriptModel ? (scriptModel.alias || "Untitled") : "Untitled"
            
            Label {
                text: "Are you sure you want to delete the script \"" + deleteConfirmationDialog.scriptName + "\"?\n\nThis action cannot be undone."
                wrapMode: Text.WordWrap
                width: parent.width
            }
            
            standardButtons: Dialog.Yes | Dialog.No
            
            onAccepted: {
                if (scriptModel) {
                    console.log("Deleting script:", scriptModel.alias)
                    
                    tfUtils.deleteScript(scriptModel.path)
                }
            }
        }
        
        Column {
            id: contentColumn
            anchors.left: parent.left
            anchors.right: parent.right
            anchors.top: parent.top
            anchors.margins: 16
            spacing: 12
            
            
            RowLayout {
                width: parent.width
                spacing: 12
                
                
                Rectangle {
                    Layout.preferredWidth: 44
                    Layout.preferredHeight: 44
                    radius: 22
                    color: getScriptTypeColor()
                    
                    Text {
                        anchors.centerIn: parent
                        text: getScriptTypeIcon()
                        font.pixelSize: 18
                        font.bold: true
                        color: "white"
                    }
                }
                
                
                Column {
                    Layout.fillWidth: true
                    spacing: 4
                    
                    Text {
                        text: scriptModel ? (scriptModel.alias || "Untitled") : "Untitled"
                        font.pixelSize: 15
                        font.bold: true
                        color: textColor
                        elide: Text.ElideRight
                        width: parent.width
                    }
                    
                    Column {
                        spacing: 3
                        
                        Row {
                            spacing: 6
                            Text {
                                text: getLanguageIcon()
                                font.pixelSize: 11
                                color: secondaryTextColor
                            }
                            Text {
                                text: scriptModel ? (scriptModel.language || "Unknown") : "Unknown"
                                font.pixelSize: 11
                                color: secondaryTextColor
                            }
                        }
                        
                        
                        Row {
                            spacing: 4
                            visible: scriptModel && scriptModel.isRunning && queueLength > 0
                            
                            Text {
                                text: "⏱"
                                font.pixelSize: 11
                                color: "#FF9800"
                            }
                            
                            Text {
                                text: queueLength === 1 ? "1 queued" : queueLength + " queued"
                                font.pixelSize: 11
                                color: "#FF9800"
                                font.italic: true
                            }
                        }
                        
                        
                        Flow {
                            spacing: 4
                            width: parent.width
                            visible: scriptModel && scriptModel.hasTriggers()
                            
                            Repeater {
                                model: scriptModel ? scriptModel.getTriggerDefinitions() : []
                                
                                delegate: Rectangle {
                                    width: triggerBadgeContent.width + 8
                                    height: 16
                                    radius: 8
                                    color: {
                                        var triggerType = modelData.trigger_type || ""
                                        if (!modelData.enabled) return "#808080"
                                        
                                        switch(triggerType) {
                                            case "startup": return "#4CAF50"
                                            case "time_interval": return "#2196F3"
                                            case "network_connect": return "#9C27B0"
                                            case "network_disconnect": return "#F44336"
                                            case "system_sleep": return "#607D8B"
                                            case "system_wake": return "#FFC107"
                                            case "battery_low": return "#FF5722"
                                            case "battery_charging": return "#8BC34A"
                                            case "screen_lock": return "#795548"
                                            case "screen_unlock": return "#00BCD4"
                                            default: return "#9E9E9E"
                                        }
                                    }
                                    opacity: modelData.enabled ? 1.0 : 0.5
                                    
                                    Row {
                                        id: triggerBadgeContent
                                        anchors.centerIn: parent
                                        spacing: 2
                                        
                                        Text {
                                            text: {
                                                var triggerType = modelData.trigger_type || ""
                                                switch(triggerType) {
                                                    case "startup": return "🚀"
                                                    case "time_interval": return "⏰"
                                                    case "network_connect": return "📶"
                                                    case "network_disconnect": return "📵"
                                                    case "system_sleep": return "😴"
                                                    case "system_wake": return "⏰"
                                                    case "battery_low": return "🔋"
                                                    case "battery_charging": return "⚡"
                                                    case "screen_lock": return "🔒"
                                                    case "screen_unlock": return "🔓"
                                                    default: return "⚙️"
                                                }
                                            }
                                            font.pixelSize: 9
                                            color: "white"
                                        }
                                        
                                        Text {
                                            text: {
                                                var triggerType = modelData.trigger_type || ""
                                                switch(triggerType) {
                                                    case "startup": return "Start"
                                                    case "time_interval": 
                                                        var config = modelData.config || {}
                                                        var interval = config.interval_type || "second"
                                                        var value = config.interval_value || 1
                                                        var unit = interval === "minute" ? "m" : interval.charAt(0).toUpperCase()
                                                        return value + unit
                                                    case "network_connect": return "Net+"
                                                    case "network_disconnect": return "Net-"
                                                    case "system_sleep": return "Sleep"
                                                    case "system_wake": return "Wake"
                                                    case "battery_low": return "Low"
                                                    case "battery_charging": return "Charge"
                                                    case "screen_lock": return "Lock"
                                                    case "screen_unlock": return "Unlock"
                                                    default: return "Event"
                                                }
                                            }
                                            font.pixelSize: 9
                                            font.bold: true
                                            color: "white"
                                        }
                                    }
                                    
                                    
                                    MouseArea {
                                        anchors.fill: parent
                                        hoverEnabled: true
                                        
                                        ToolTip {
                                            visible: parent.containsMouse
                                            delay: 500
                                            text: {
                                                var triggerType = modelData.trigger_type || ""
                                                var config = modelData.config || {}
                                                var enabled = modelData.enabled ? "Enabled" : "Disabled"
                                                
                                                switch(triggerType) {
                                                    case "startup": 
                                                        return "Runs on app startup (" + enabled + ")"
                                                    case "time_interval":
                                                        var interval = config.interval_type || "second"
                                                        var value = config.interval_value || 1
                                                        return "Runs every " + value + " " + interval + (value > 1 ? "s" : "") + " (" + enabled + ")"
                                                    case "network_connect":
                                                        var ssid = config.ssid || "any network"
                                                        return "Runs when connecting to " + ssid + " (" + enabled + ")"
                                                    case "network_disconnect":
                                                        return "Runs when network disconnects (" + enabled + ")"
                                                    case "system_sleep":
                                                        return "Runs when system goes to sleep (" + enabled + ")"
                                                    case "system_wake":
                                                        return "Runs when system wakes up (" + enabled + ")"
                                                    case "battery_low":
                                                        return "Runs when battery is low (" + enabled + ")"
                                                    case "battery_charging":
                                                        return "Runs when battery starts charging (" + enabled + ")"
                                                    case "screen_lock":
                                                        return "Runs when screen is locked (" + enabled + ")"
                                                    case "screen_unlock":
                                                        return "Runs when screen is unlocked (" + enabled + ")"
                                                    default:
                                                        return "Event trigger (" + enabled + ")"
                                                }
                                            }
                                        }
                                    }
                                }
                            }
                        }
                    }
                }
                
                
                Row {
                    spacing: 8
                    
                    
                    Rectangle {
                        width: 32
                        height: 32
                        radius: 8
                        color: theme.fieldBackground
                        visible: !scriptModel || !scriptModel.isLocked
                        
                        Text {
                            anchors.centerIn: parent
                            text: "✏️"
                            font.pixelSize: 14
                            color: textColor
                        }
                        
                        MouseArea {
                            anchors.fill: parent
                            hoverEnabled: true
                            cursorShape: Qt.PointingHandCursor
                            acceptedButtons: Qt.LeftButton
                            onEntered: parent.color = theme.fieldBorder
                            onExited: parent.color = theme.fieldBackground
                            onClicked: {
                                if (scriptModel) editScriptRequested(scriptModel)
                            }
                        }
                    }
                    
                    
                    Rectangle {
                        width: 56
                        height: 32
                        radius: 8
                        color: {
                            if (scriptModel && scriptModel.isRunning) {
                                return "#F44336"
                            } else if (scriptModel && scriptModel.hasParameters()) {
                                return "transparent"
                            } else {
                                return "#2196F3"
                            }
                        }
                        opacity: 1.0
                        
                        
                        Canvas {
                            anchors.fill: parent
                            visible: scriptModel && !scriptModel.isRunning && scriptModel.hasParameters()
                            onPaint: {
                                var ctx = getContext("2d")
                                ctx.strokeStyle = "#2196F3"  
                                ctx.lineWidth = 1.5
                                ctx.setLineDash([4, 3])  
                                var radius = 8  
                                var halfLine = ctx.lineWidth / 2
                                var x = halfLine
                                var y = halfLine
                                var w = width - ctx.lineWidth
                                var h = height - ctx.lineWidth
                                
                                ctx.beginPath()
                                
                                ctx.moveTo(x + radius, y)
                                
                                ctx.lineTo(x + w - radius, y)
                                
                                ctx.arc(x + w - radius, y + radius, radius, -Math.PI / 2, 0, false)
                                
                                ctx.lineTo(x + w, y + h - radius)
                                
                                ctx.arc(x + w - radius, y + h - radius, radius, 0, Math.PI / 2, false)
                                
                                ctx.lineTo(x + radius, y + h)
                                
                                ctx.arc(x + radius, y + h - radius, radius, Math.PI / 2, Math.PI, false)
                                
                                ctx.lineTo(x, y + radius)
                                
                                ctx.arc(x + radius, y + radius, radius, Math.PI, Math.PI * 1.5, false)
                                ctx.closePath()
                                ctx.stroke()
                            }
                        }
                        
                        Text {
                            anchors.centerIn: parent
                            text: scriptModel && scriptModel.isRunning ? "⏹" : "▶"
                            font.pixelSize: 14
                            color: {
                                if (scriptModel && scriptModel.isRunning) {
                                    return "white"
                                } else if (scriptModel && scriptModel.hasParameters()) {
                                    return "#2196F3"
                                } else {
                                    return "white"
                                }
                            }
                        }
                        
                        MouseArea {
                            anchors.fill: parent
                            cursorShape: Qt.PointingHandCursor
                            acceptedButtons: Qt.LeftButton
                            onClicked: {
                                if (!scriptModel) return
                                if (scriptModel.isRunning) {
                                    scriptOrchestrator.stopScript(scriptModel.path)
                                } else if (scriptModel.hasParameters()) {
                                    
                                    showParameterDialog(scriptModel)
                                } else {
                                    scriptOrchestrator.startScript(scriptModel)
                                }
                            }
                        }
                    }
                }
            }
            
            
            Column {
                width: parent.width
                spacing: 6
                
                
                Row {
                    spacing: 6
                    width: parent.width
                    
                    Text {
                        text: "📁"
                        font.pixelSize: 11
                        color: secondaryTextColor
                    }
                    Text {
                        text: scriptModel ? scriptModel.path : ""
                        font.pixelSize: 11
                        color: secondaryTextColor
                        elide: Text.ElideMiddle
                        width: parent.width - 25
                    }
                }
                
                
                Row {
                    spacing: 8
                    width: parent.width
                    visible: scriptModel
                    
                    
                    Rectangle {
                        id: spinner
                        width: 12
                        height: 12
                        radius: 6
                        color: "transparent"
                        border.color: "#4CAF50"
                        border.width: 2
                        visible: scriptModel && scriptModel.isRunning
                        
                        Rectangle {
                            width: 6
                            height: 6
                            radius: 3
                            color: "#4CAF50"
                            anchors.right: parent.right
                            anchors.verticalCenter: parent.verticalCenter
                        }
                        
                        RotationAnimation on rotation {
                            from: 0
                            to: 360
                            duration: 2500  
                            loops: Animation.Infinite
                            running: scriptModel && scriptModel.isRunning
                        }
                    }
                    
                    
                    Text {
                        text: "Running..."
                        font.pixelSize: 11
                        color: "#4CAF50"
                        visible: scriptModel && scriptModel.isRunning
                    }
                    
                    
                    Text {
                        text: "🕐"
                        font.pixelSize: 11
                        color: secondaryTextColor
                        visible: !scriptModel || !scriptModel.isRunning
                    }
                    
                    
                    Text {
                        text: scriptModel && scriptModel.lastRunTime ? "Last run: " + scriptModel.lastRunTime : "Last run: n/a"
                        font.pixelSize: 11
                        color: secondaryTextColor
                        visible: !scriptModel || !scriptModel.isRunning
                    }
                    
                    Item { width: 1; height: 1; Layout.fillWidth: true }
                    
                    
                    Button {
                        width: 50
                        height: 24
                        text: "Logs"
                        visible: scriptModel && scriptModel.isRunning
                        font.pixelSize: 10
                        onClicked: {
                            console.log("[ModernScriptCard] Logs button clicked for:", scriptModel ? scriptModel.alias : "unknown")
                            if (outputWindowManager && scriptModel) {
                                console.log("[ModernScriptCard] Calling showWindow with path:", scriptModel.path, "alias:", scriptModel.alias)
                                outputWindowManager.showWindow(scriptModel.path, scriptModel.alias)
                            } else {
                                console.log("[ModernScriptCard] Cannot show window - outputWindowManager:", !!outputWindowManager, "scriptModel:", !!scriptModel)
                            }
                        }
                        background: Rectangle {
                            color: "transparent"
                            border.color: "#2196F3"
                            border.width: 1
                            radius: 4
                        }
                        contentItem: Text {
                            text: parent.text
                            color: theme.textColor
                            font.pixelSize: parent.font.pixelSize
                            horizontalAlignment: Text.AlignHCenter
                            verticalAlignment: Text.AlignVCenter
                        }
                    }
                }
            }
            
            
            
            
        }
    }
    
    
    function getScriptTypeColor() {
        if (!scriptModel) return "#9E9E9E"
        var lang = scriptModel.language ? scriptModel.language.toLowerCase() : "unknown"
        switch(lang) {
            case "python": return "#3776AB"
            case "bash": case "shell": return "#4EAA25"
            case "javascript": case "js": return "#F7DF1E"
            case "ansible": return "#EE0000"
            default: return "#9E9E9E"
        }
    }
    
    function getScriptTypeIcon() {
        if (!scriptModel) return "?"
        var lang = scriptModel.language ? scriptModel.language.toLowerCase() : "unknown"
        switch(lang) {
            case "python": return "Py"
            case "bash": case "shell": return "sh"
            case "javascript": case "js": return "JS"
            case "ansible": return "An"
            default: return "?"
        }
    }
    
    function getLanguageIcon() {
        if (!scriptModel) return "❓"
        var lang = scriptModel.language ? scriptModel.language.toLowerCase() : "unknown"
        switch(lang) {
            case "python": return "🐍"
            case "bash": case "shell": return "💻"
            case "javascript": case "js": return "📜"
            case "ansible": return "⚙️"
            default: return "❓"
        }
    }
    
    function updateParameterValue(paramName, value) {
        parameterValues[paramName] = value
        parameterValues = parameterValues
    }
    
    function areRequiredParametersFilled() {
        if (!scriptModel || !scriptModel.hasParameters()) {
            return true
        }
        
        var params = scriptModel.getParameterDefinitions()
        
        if (params.length > 2) {
            return true
        }
        
        for (var i = 0; i < params.length; i++) {
            var param = params[i]
            if (param.required) {
                var value = parameterValues[param.name]
                if (!value || value === "") {
                    return false
                }
            }
        }
        
        return true
    }
}
