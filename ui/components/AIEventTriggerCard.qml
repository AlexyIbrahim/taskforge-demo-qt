import TaskForge 1.0
import QtQuick 2.15
import QtQuick.Controls 2.15
import QtQuick.Layouts 1.15

Rectangle {
    id: triggerCard
    
    property var triggerData: ({})
    property int myIndex: -1
    property var theme: ThemeManager.currentTheme
    
    
    property string currentMode: {
        var cfg = getConfig()
        return cfg.mode || ""
    }
    
    signal removeTrigger(int index)
    signal triggerChanged(int index, string newConfig)
    signal triggerTypeChanged(int index, string newType)
    signal triggerEnabledChanged(int index, bool newEnabled)
    
    
    function getTriggerDisplayName(type) {
        const displayNames = {
            "startup": "Startup",
            "time_interval": "Time Interval",
            "network": "Network",
            "system": "System",
            "battery": "Battery",
            "screen": "Screen"
        }
        return displayNames[type] || type
    }
    
    
    function getConfig() {
        if (!triggerData || !triggerData.config) {
            return {}
        }
        if (typeof triggerData.config === 'string') {
            try {
                return JSON.parse(triggerData.config)
            } catch (e) {
                return {}
            }
        }
        return triggerData.config
    }
    
    
    function updateConfig(key, value) {
        if (!triggerData) return
        
        var configObj = getConfig()
        configObj[key] = value
        var newConfigStr = JSON.stringify(configObj)
        
        
        if (key === "mode") {
            currentMode = value
        }
        
        triggerChanged(myIndex, newConfigStr)
    }
    
    
    function isValid() {
        if (!triggerData || !triggerData.trigger_type) {
            return false
        }
        
        var config = getConfig()
        
        
        switch (triggerData.trigger_type) {
            case "time_interval":
                
                if (!config.interval_value || config.interval_value <= 0) {
                    return false
                }
                if (!config.interval_type || config.interval_type.trim() === "") {
                    return false
                }
                return true
                
            case "network":
                
                if (!config.mode || (config.mode !== "connect" && config.mode !== "disconnect")) {
                    return false
                }
                return true
                
            case "system":
                
                if (!config.mode || (config.mode !== "sleep" && config.mode !== "wake")) {
                    return false
                }
                return true
                
            case "battery":
                
                if (!config.mode || (config.mode !== "low" && config.mode !== "charging")) {
                    return false
                }
                return true
                
            case "screen":
                
                if (!config.mode || (config.mode !== "lock" && config.mode !== "unlock")) {
                    return false
                }
                return true
                
            case "startup":
                
                return true
                
            default:
                return false
        }
    }
    
    implicitHeight: contentColumn.height + 24
    radius: 4
    color: theme.cardBackground
    border.color: theme.borderColor
    border.width: 1
    
    Column {
        id: contentColumn
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.top: parent.top
        anchors.margins: 12
        spacing: 12
        
        
        RowLayout {
            width: parent.width
            spacing: 12
            
            Text {
                text: "Trigger Type"
                font.pixelSize: theme.fontSizeSm
                font.bold: true
                color: theme.textColor
                Layout.preferredWidth: 100
            }
            
            AIComboBox {
                id: triggerTypeCombo
                Layout.fillWidth: true
                model: [
                    { value: "startup", display: "Startup" },
                    { value: "time_interval", display: "Time Interval" },
                    { value: "network", display: "Network" },
                    { value: "system", display: "System" },
                    { value: "battery", display: "Battery" },
                    { value: "screen", display: "Screen" }
                ]
                textRole: "display"
                valueRole: "value"
                
                currentIndex: {
                    if (triggerData && triggerData.trigger_type) {
                        for (var i = 0; i < model.length; i++) {
                            if (model[i].value === triggerData.trigger_type) {
                                return i
                            }
                        }
                    }
                    return 0
                }
                
                onActivated: function(index) {
                    if (model[index]) {
                        triggerTypeChanged(myIndex, model[index].value)
                        
                        
                    }
                }
            }
            
            AICheckBox {
                id: enabledCheckbox
                text: "Enabled"
                checked: triggerData && triggerData.enabled !== false
                onCheckedChanged: {
                    triggerEnabledChanged(myIndex, checked)
                }
            }
            
            
            AICloseButton {
                onClicked: removeTrigger(myIndex)
            }
        }
        
        
        Loader {
            id: configLoader
            width: parent.width
            sourceComponent: {
                if (!triggerData || !triggerData.trigger_type) return null
                
                switch (triggerData.trigger_type) {
                    case "time_interval":
                        return timeIntervalConfig
                    case "network":
                        return networkConfig
                    case "system":
                        return systemConfig
                    case "battery":
                        return batteryConfig
                    case "screen":
                        return screenConfig
                    case "startup":
                        return systemEventConfig
                    default:
                        return null
                }
            }
        }
    }
    
    
    Component {
        id: timeIntervalConfig
        
        RowLayout {
            spacing: 12
            width: parent.width
            
            Text {
                text: "Every"
                font.pixelSize: theme.fontSizeSm
                color: theme.textColor
                Layout.preferredWidth: 100
            }
            
            AITextField {
                id: intervalValueField
                Layout.preferredWidth: 80
                placeholderText: "e.g., 5"
                
                Component.onCompleted: {
                    
                    var cfg = getConfig()
                    text = cfg.interval_value ? cfg.interval_value.toString() : ""
                }
                
                onTextChanged: {
                    
                    var val = parseInt(text)
                    if (!isNaN(val) && val > 0) {
                        updateConfig("interval_value", val)
                    }
                }
            }
            
            AIComboBox {
                id: intervalTypeCombo
                Layout.fillWidth: true
                model: [
                    { value: "second", display: "Second(s)" },
                    { value: "minute", display: "Minute(s)" },
                    { value: "hour", display: "Hour(s)" },
                    { value: "day", display: "Day(s)" }
                ]
                textRole: "display"
                valueRole: "value"
                
                Component.onCompleted: {
                    var cfg = getConfig()
                    var foundIndex = -1
                    if (cfg.interval_type) {
                        for (var i = 0; i < model.length; i++) {
                            if (model[i].value === cfg.interval_type) {
                                foundIndex = i
                                break
                            }
                        }
                    }
                    
                    if (foundIndex >= 0) {
                        currentIndex = foundIndex
                    } else {
                        currentIndex = 1 
                        
                        updateConfig("interval_type", "minute")
                    }
                }
                
                onActivated: function(index) {
                    if (model[index]) {
                        updateConfig("interval_type", model[index].value)
                    }
                }
            }
        }
    }
    
    
    Component {
        id: networkConfig
        
        ColumnLayout {
            spacing: 12
            width: parent.width
            
            
            RowLayout {
                Layout.fillWidth: true
                spacing: 12
                
                Text {
                    text: "Mode"
                    font.pixelSize: theme.fontSizeSm
                    color: theme.textColor
                    Layout.preferredWidth: 100
                }
                
                Row {
                    spacing: 8
                    
                    Text {
                        text: "Connected"
                        font.pixelSize: theme.fontSizeSm
                        color: connectToggle.checked ? "#28a745" : theme.secondaryTextColor
                        anchors.verticalCenter: parent.verticalCenter
                    }
                    
                    Rectangle {
                        width: 44
                        height: 24
                        radius: 12
                        color: connectToggle.checked ? "#28a745" : "#dc3545"
                        
                        Rectangle {
                            width: 20
                            height: 20
                            radius: 10
                            anchors.verticalCenter: parent.verticalCenter
                            x: connectToggle.checked ? parent.width - width - 2 : 2
                            color: "#ffffff"
                            
                            Behavior on x {
                                NumberAnimation { duration: 200 }
                            }
                        }
                        
                        MouseArea {
                            anchors.fill: parent
                            onClicked: {
                                connectToggle.checked = !connectToggle.checked
                            }
                        }
                    }
                    
                    Text {
                        text: "Disconnected"
                        font.pixelSize: theme.fontSizeSm
                        color: !connectToggle.checked ? "#dc3545" : theme.secondaryTextColor
                        anchors.verticalCenter: parent.verticalCenter
                    }
                    
                    Item {
                        id: connectToggle
                        property bool checked: true
                        
                        Component.onCompleted: {
                            var cfg = getConfig()
                            checked = (cfg.mode !== "disconnect")
                            if (!cfg.mode) {
                                updateConfig("mode", "connect")
                            }
                        }
                        
                        onCheckedChanged: {
                            updateConfig("mode", checked ? "connect" : "disconnect")
                        }
                    }
                }
            }
            
            
            RowLayout {
                Layout.fillWidth: true
                spacing: 12
                
                Text {
                    text: "Network (SSID)"
                    font.pixelSize: theme.fontSizeSm
                    color: theme.textColor
                    Layout.preferredWidth: 100
                }
                
                AITextField {
                    id: ssidField
                    Layout.fillWidth: true
                    placeholderText: "Leave empty for any network"
                    
                    Component.onCompleted: {
                        var cfg = getConfig()
                        text = cfg.ssid || ""
                        if (!cfg.mode) {
                            updateConfig("mode", "connect")
                        }
                    }
                    
                    onTextChanged: {
                        updateConfig("ssid", text)
                    }
                }
                
                AIButton {
                    text: "Get Current"
                    Layout.preferredWidth: 100
                    onClicked: {
                        
                        var networkListener = EventManager.networkListener
                        if (networkListener) {
                            var ssid = networkListener.getCurrentNetworkSSID()
                            if (ssid && ssid !== "") {
                                ssidField.text = ssid
                            } else {
                                console.log("No network SSID available")
                            }
                        } else {
                            console.log("NetworkListener not accessible through EventManager")
                        }
                    }
                }
            }
        }
    }
    
    
    Component {
        id: systemConfig
        
        ColumnLayout {
            spacing: 12
            width: parent.width
            
            RowLayout {
                Layout.fillWidth: true
                spacing: 12
                
                Text {
                    text: "Mode"
                    font.pixelSize: theme.fontSizeSm
                    color: theme.textColor
                    Layout.preferredWidth: 100
                }
                
                Column {
                    spacing: 8
                    
                    Component.onCompleted: {
                        if (!currentMode || currentMode === "") {
                            updateConfig("mode", "sleep")
                        }
                    }
                    
                    Row {
                        spacing: 8
                        
                        Rectangle {
                            id: sleepRadioIndicator
                            width: 20
                            height: 20
                            radius: 10
                            border.color: (currentMode !== "wake") ? theme.accentColor : theme.borderColor
                            border.width: 2
                            color: (currentMode !== "wake") ? theme.accentColor : "transparent"
                            
                            Rectangle {
                                anchors.centerIn: parent
                                width: 8
                                height: 8
                                radius: 4
                                color: (currentMode !== "wake") ? "#ffffff" : "transparent"
                            }
                            
                            MouseArea {
                                anchors.fill: parent
                                onClicked: {
                                    updateConfig("mode", "sleep")
                                }
                            }
                        }
                        
                        Text {
                            text: "Sleep"
                            font.pixelSize: theme.fontSizeMd
                            color: theme.textColor
                            verticalAlignment: Text.AlignVCenter
                            height: sleepRadioIndicator.height
                            
                            MouseArea {
                                anchors.fill: parent
                                onClicked: {
                                    updateConfig("mode", "sleep")
                                }
                            }
                        }
                    }
                    
                    Row {
                        spacing: 8
                        
                        Rectangle {
                            id: wakeRadioIndicator
                            width: 20
                            height: 20
                            radius: 10
                            border.color: (currentMode === "wake") ? theme.accentColor : theme.borderColor
                            border.width: 2
                            color: (currentMode === "wake") ? theme.accentColor : "transparent"
                            
                            Rectangle {
                                anchors.centerIn: parent
                                width: 8
                                height: 8
                                radius: 4
                                color: (currentMode === "wake") ? "#ffffff" : "transparent"
                            }
                            
                            MouseArea {
                                anchors.fill: parent
                                onClicked: {
                                    updateConfig("mode", "wake")
                                }
                            }
                        }
                        
                        Text {
                            text: "Wake"
                            font.pixelSize: theme.fontSizeMd
                            color: theme.textColor
                            verticalAlignment: Text.AlignVCenter
                            height: wakeRadioIndicator.height
                            
                            MouseArea {
                                anchors.fill: parent
                                onClicked: {
                                    updateConfig("mode", "wake")
                                }
                            }
                        }
                    }
                }
            }
        }
    }
    
    
    Component {
        id: batteryConfig
        
        ColumnLayout {
            spacing: 12
            width: parent.width
            
            RowLayout {
                Layout.fillWidth: true
                spacing: 12
                
                Text {
                    text: "Mode"
                    font.pixelSize: theme.fontSizeSm
                    color: theme.textColor
                    Layout.preferredWidth: 100
                }
                
                Column {
                    spacing: 8
                    
                    Component.onCompleted: {
                        if (!currentMode || currentMode === "") {
                            updateConfig("mode", "low")
                        }
                    }
                    
                    Row {
                        spacing: 8
                        
                        Rectangle {
                            id: lowRadioIndicator
                            width: 20
                            height: 20
                            radius: 10
                            border.color: (currentMode !== "charging") ? theme.accentColor : theme.borderColor
                            border.width: 2
                            color: (currentMode !== "charging") ? theme.accentColor : "transparent"
                            
                            Rectangle {
                                anchors.centerIn: parent
                                width: 8
                                height: 8
                                radius: 4
                                color: (currentMode !== "charging") ? "#ffffff" : "transparent"
                            }
                            
                            MouseArea {
                                anchors.fill: parent
                                onClicked: {
                                    updateConfig("mode", "low")
                                }
                            }
                        }
                        
                        Text {
                            text: "Low"
                            font.pixelSize: theme.fontSizeMd
                            color: theme.textColor
                            verticalAlignment: Text.AlignVCenter
                            height: lowRadioIndicator.height
                            
                            MouseArea {
                                anchors.fill: parent
                                onClicked: {
                                    updateConfig("mode", "low")
                                }
                            }
                        }
                    }
                    
                    Row {
                        spacing: 8
                        
                        Rectangle {
                            id: chargingRadioIndicator
                            width: 20
                            height: 20
                            radius: 10
                            border.color: (currentMode === "charging") ? theme.accentColor : theme.borderColor
                            border.width: 2
                            color: (currentMode === "charging") ? theme.accentColor : "transparent"
                            
                            Rectangle {
                                anchors.centerIn: parent
                                width: 8
                                height: 8
                                radius: 4
                                color: (currentMode === "charging") ? "#ffffff" : "transparent"
                            }
                            
                            MouseArea {
                                anchors.fill: parent
                                onClicked: {
                                    updateConfig("mode", "charging")
                                }
                            }
                        }
                        
                        Text {
                            text: "Charging"
                            font.pixelSize: theme.fontSizeMd
                            color: theme.textColor
                            verticalAlignment: Text.AlignVCenter
                            height: chargingRadioIndicator.height
                            
                            MouseArea {
                                anchors.fill: parent
                                onClicked: {
                                    updateConfig("mode", "charging")
                                }
                            }
                        }
                    }
                }
            }
        }
    }
    
    
    Component {
        id: screenConfig
        
        ColumnLayout {
            spacing: 12
            width: parent.width
            
            RowLayout {
                Layout.fillWidth: true
                spacing: 12
                
                Text {
                    text: "Mode"
                    font.pixelSize: theme.fontSizeSm
                    color: theme.textColor
                    Layout.preferredWidth: 100
                }
                
                Column {
                    spacing: 8
                    
                    Component.onCompleted: {
                        if (!currentMode || currentMode === "") {
                            updateConfig("mode", "lock")
                        }
                    }
                    
                    Row {
                        spacing: 8
                        
                        Rectangle {
                            id: lockRadioIndicator
                            width: 20
                            height: 20
                            radius: 10
                            border.color: (currentMode !== "unlock") ? theme.accentColor : theme.borderColor
                            border.width: 2
                            color: (currentMode !== "unlock") ? theme.accentColor : "transparent"
                            
                            Rectangle {
                                anchors.centerIn: parent
                                width: 8
                                height: 8
                                radius: 4
                                color: (currentMode !== "unlock") ? "#ffffff" : "transparent"
                            }
                            
                            MouseArea {
                                anchors.fill: parent
                                onClicked: {
                                    updateConfig("mode", "lock")
                                }
                            }
                        }
                        
                        Text {
                            text: "Lock"
                            font.pixelSize: theme.fontSizeMd
                            color: theme.textColor
                            verticalAlignment: Text.AlignVCenter
                            height: lockRadioIndicator.height
                            
                            MouseArea {
                                anchors.fill: parent
                                onClicked: {
                                    updateConfig("mode", "lock")
                                }
                            }
                        }
                    }
                    
                    Row {
                        spacing: 8
                        
                        Rectangle {
                            id: unlockRadioIndicator
                            width: 20
                            height: 20
                            radius: 10
                            border.color: (currentMode === "unlock") ? theme.accentColor : theme.borderColor
                            border.width: 2
                            color: (currentMode === "unlock") ? theme.accentColor : "transparent"
                            
                            Rectangle {
                                anchors.centerIn: parent
                                width: 8
                                height: 8
                                radius: 4
                                color: (currentMode === "unlock") ? "#ffffff" : "transparent"
                            }
                            
                            MouseArea {
                                anchors.fill: parent
                                onClicked: {
                                    updateConfig("mode", "unlock")
                                }
                            }
                        }
                        
                        Text {
                            text: "Unlock"
                            font.pixelSize: theme.fontSizeMd
                            color: theme.textColor
                            verticalAlignment: Text.AlignVCenter
                            height: unlockRadioIndicator.height
                            
                            MouseArea {
                                anchors.fill: parent
                                onClicked: {
                                    updateConfig("mode", "unlock")
                                }
                            }
                        }
                    }
                }
            }
        }
    }
    
    
    Component {
        id: systemEventConfig
        
        Text {
            text: {
                if (!triggerData || !triggerData.trigger_type) return ""
                
                if (triggerData.trigger_type === "startup") {
                    return "Script will run when the application starts."
                }
                return ""
            }
            font.pixelSize: theme.fontSizeSm
            color: theme.secondaryTextColor
            font.italic: true
            wrapMode: Text.WordWrap
            width: parent.width
        }
    }
}
