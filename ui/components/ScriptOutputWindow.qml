import TaskForge 1.0
import TaskForge 1.0
import QtQuick 2.15
import QtQuick.Controls 2.15
import QtQuick.Layouts 1.15

Window {
    id: outputWindow
    width: 1100
    height: 800
    minimumWidth: 600
    minimumHeight: 400
    title: "Script Output: " + scriptAlias
    
    property string scriptPath: ""
    property string scriptAlias: ""
    property string executedCommand: ""  
    property bool isRunning: false
    property bool autoScroll: true
    property real savedScrollPosition: 0.0
    property bool useTerminal: true  
    
    
    property var theme: ThemeManager.currentTheme
    
    
    property var tfUtilsRef: typeof tfUtils !== 'undefined' ? tfUtils : null
    
    
    property var terminalWidget: outputLoader.item ? outputLoader.item.children[0] : null
    
    signal windowClosed()
    
    
    property bool terminalAvailable: true
    
    
    function startScriptInTerminal(scriptModel) {
        if (!terminalAvailable || !useTerminal || !outputLoader.item) {
            console.warn("Cannot start in terminal mode")
            return false
        }
        
        
        var terminal = outputLoader.item.children[0]
        if (!terminal || !terminal.startProcess) {
            console.error("TerminalWidget not found or startProcess method missing")
            return false
        }
        
        console.log("Starting script in terminal:", scriptModel.path)
        console.log("  Language:", scriptModel.language)
        console.log("  Launch command:", scriptModel.launchCommand)
        
        
        var command = scriptModel.launchCommand.trim()
        if (command.length === 0) {
            console.error("Empty launch command")
            return false
        }
        
        var firstSpace = command.indexOf(' ')
        var program = ""
        var args = []
        
        if (firstSpace === -1) {
            
            program = command
        } else {
            program = command.substring(0, firstSpace)
            var argsString = command.substring(firstSpace + 1).trim()
            if (argsString.length > 0) {
                
                
                args = [argsString] 
            }
        }
        
        
        
        if (args.length === 1 && args[0].indexOf(' ') >= 0) {
            args = args[0].split(' ')
        }
        
        console.log("  Program:", program)
        console.log("  Args:", JSON.stringify(args))
        
        
        var success = terminal.startProcess(program, args)
        if (success) {
            console.log("Terminal process started successfully")
            isRunning = true
        } else {
            console.error("Failed to start terminal process")
        }
        return success
    }
    
    Component.onCompleted: {
        console.log("ScriptOutputWindow initialized")
        console.log("  Terminal available:", terminalAvailable)
        console.log("  Use terminal:", useTerminal)
        console.log("  Mode:", terminalAvailable && useTerminal ? "Terminal" : "TextArea")
    }
    
    function scrollToBottom() {
        if (terminalAvailable && useTerminal && outputLoader.item) {
            var terminal = outputLoader.item.children[0]
            if (terminal && terminal.scrollToBottom) {
                terminal.scrollToBottom()
            }
        } else if (outputLoader.item && outputLoader.item.ScrollBar) {
            var scrollBar = outputLoader.item.ScrollBar.vertical
            if (scrollBar) {
                scrollBar.position = 1.0 - scrollBar.size
            }
        }
    }
    
    onWidthChanged: {
        if (!terminalAvailable || !useTerminal) {
            if (outputLoader.item && outputLoader.item.ScrollBar && outputLoader.item.ScrollBar.vertical && !autoScroll) {
                Qt.callLater(function() {
                    outputLoader.item.ScrollBar.vertical.position = savedScrollPosition
                })
            }
        }
    }
    
    onHeightChanged: {
        if (!terminalAvailable || !useTerminal) {
            if (outputLoader.item && outputLoader.item.ScrollBar && outputLoader.item.ScrollBar.vertical && !autoScroll) {
                Qt.callLater(function() {
                    outputLoader.item.ScrollBar.vertical.position = savedScrollPosition
                })
            }
        }
    }
    
    function appendOutput(text, type) {
        
        if (terminalAvailable && useTerminal && outputLoader.item) {
            var terminal = outputLoader.item.children[0]
            if (terminal && terminal.displayOutput) {
                terminal.displayOutput(text)
            }
            return
        }
        
        
        
        if (!outputLoader.item) {
            Qt.callLater(function() { appendOutput(text, type) })
            return
        }
        
        
        var scrollView = outputLoader.item
        var textArea = null
        
        
        if (scrollView.contentItem && scrollView.contentItem.children) {
            for (var i = 0; i < scrollView.contentItem.children.length; i++) {
                if (scrollView.contentItem.children[i].toString().indexOf("TextArea") >= 0) {
                    textArea = scrollView.contentItem.children[i]
                    break
                }
            }
        }
        
        if (!textArea) {
            console.warn("Could not find TextArea in ScrollView")
            return
        }
        
        var color = theme.textColor
        var prefix = ""
        
        if (type === "stderr") {
            color = "#dc3545"
            prefix = "[ERROR] "
        } else if (type === "system") {
            color = theme.secondaryTextColor
            prefix = "[INFO] "
        }
        
        var parsedText = text
        if (tfUtilsRef) {
            try {
                parsedText = tfUtilsRef.parseAnsiToHtml(text)
            } catch (e) {
                console.warn("ANSI parsing failed:", e, "- using plain text")
                parsedText = text
            }
        }
        
        var timestamp = Qt.formatTime(new Date(), "hh:mm:ss")
        var hasAnsiColors = text.indexOf("\x1B[") >= 0 || text.indexOf("\\033[") >= 0
        
        var line
        if (hasAnsiColors && tfUtilsRef) {
            line = `<span style="color: ${theme.secondaryTextColor}">[${timestamp}]</span> ${prefix}${parsedText}<br/>`
        } else {
            line = `<span style="color: ${theme.secondaryTextColor}">[${timestamp}]</span> <span style="color: ${color}">${prefix}${parsedText}</span><br/>`
        }
        
        textArea.text += line
        
        if (autoScroll) {
            scrollToBottom()
        }
    }
    
    function clearOutput() {
        if (terminalAvailable && useTerminal && outputLoader.item) {
            var terminal = outputLoader.item.children[0]
            if (terminal && terminal.clear) {
                terminal.clear()
            }
        } else if (outputLoader.item) {
            var scrollView = outputLoader.item
            if (scrollView.contentItem && scrollView.contentItem.children) {
                for (var i = 0; i < scrollView.contentItem.children.length; i++) {
                    if (scrollView.contentItem.children[i].toString().indexOf("TextArea") >= 0) {
                        scrollView.contentItem.children[i].text = ""
                        break
                    }
                }
            }
        }
    }
    
    function setRunningState(running) {
        isRunning = running
        if (!running && (!terminalAvailable || !useTerminal)) {
            appendOutput("Script execution completed.", "system")
        }
    }
    
    function setProcessMasterFd(masterFd) {
        if (terminalAvailable && useTerminal && outputLoader.item) {
            var terminal = outputLoader.item.children[0]
            if (terminal && terminal.setProcessMasterFd) {
                terminal.setProcessMasterFd(masterFd)
            }
        }
    }
    
    onClosing: function(close) {
        close.accepted = false  
        outputWindow.hide()     
        windowClosed()
    }
    
    Rectangle {
        anchors.fill: parent
        color: theme.backgroundColor
        
        ColumnLayout {
            anchors.fill: parent
            spacing: 0
            
            
            Rectangle {
                Layout.fillWidth: true
                Layout.preferredHeight: {
                    if (executedCommand === "") return 60
                    
                    
                    var baseHeight = 44
                    var cmdHeight = commandText && commandText.visible ? commandText.implicitHeight : 0
                    if (cmdHeight === 0 && executedCommand !== "") {
                        
                        cmdHeight = 16  
                    }
                    return baseHeight + cmdHeight + 16  
                }
                color: theme.cardBackground
                border.color: theme.borderColor
                border.width: 1
                
                RowLayout {
                    id: headerRowLayout
                    anchors.fill: parent
                    anchors.margins: theme.spacingMd
                    spacing: theme.spacingMd
                    
                    Rectangle {
                        width: 4
                        height: 24
                        color: isRunning ? "#28a745" : theme.primaryColor
                        radius: 2
                    }
                    
                    Item {
                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        
                        Column {
                            anchors.left: parent.left
                            anchors.right: parent.right
                            anchors.verticalCenter: parent.verticalCenter
                            anchors.leftMargin: 0
                            anchors.rightMargin: 0
                            spacing: 4
                    
                    Text {
                        text: scriptAlias
                        font.pixelSize: theme.fontSizeLg
                        font.bold: true
                        color: theme.textColor
                                width: parent.width
                            }
                            
                            
                            Text {
                                id: commandText
                                visible: executedCommand !== ""
                                text: executedCommand
                                font.pixelSize: theme.fontSizeMd
                                font.family: "Monaco, 'Courier New', monospace"
                                color: theme.secondaryTextColor
                                wrapMode: Text.Wrap
                                width: parent.width
                            }
                        }
                    }
                    
                    Rectangle {
                        visible: isRunning
                        height: 24
                        width: runningLabel.width + 16
                        color: "#28a745"
                        radius: 12
                        
                        Text {
                            id: runningLabel
                            anchors.centerIn: parent
                            text: "Running"
                            font.pixelSize: theme.fontSizeSm
                            color: "#ffffff"
                        }
                    }
                    
                    Item { Layout.fillWidth: true }
                    
                    AICheckBox {
                        id: autoScrollCheckbox
                        text: "Auto-scroll"
                        checked: autoScroll
                        onCheckedChanged: autoScroll = checked
                    }
                }
            }
            
            
            Loader {
                id: outputLoader
                Layout.fillWidth: true
                Layout.fillHeight: true
                
                sourceComponent: terminalComponent
                
                onLoaded: {
                    console.log("Output component loaded: TerminalWidget")
                }
            }
            
            
            Component {
                id: terminalComponent
                
                FocusScope {
                    id: terminalContainer
                    focus: true  
                    
                    TerminalWidget {
                        id: terminalWidget
                        anchors.fill: parent
                        anchors.rightMargin: scrollBar.width
                        colorScheme: ThemeManager.currentMode === ThemeManager.Dark ? "dark" : "light"
                        fontSize: 12
                        autoScroll: autoScrollCheckbox.checked
                        scriptPath: outputWindow.scriptPath
                        
                        
                        focus: true  
                        activeFocusOnTab: true
                        
                        
                        z: 1
                        
                        
                        Component.onCompleted: {
                            terminalWidget.forceActiveFocus()
                            console.log("TerminalWidget focus forced on load")
                        }
                        
                        
                        
                    }
                    
                    ScrollBar {
                        id: scrollBar
                        anchors.right: parent.right
                        anchors.top: parent.top
                        anchors.bottom: parent.bottom
                        
                        orientation: Qt.Vertical
                        policy: ScrollBar.AlwaysOn
                        
                        
                        size: {
                            if (!terminalWidget) return 0.5
                            var totalLines = terminalWidget.lineCount || 1
                            var visibleLines = terminalWidget.visibleLineCount || 1
                            return Math.min(1.0, visibleLines / Math.max(1, totalLines))
                        }
                        
                        
                        property int maxScroll: {
                            if (!terminalWidget) return 1
                            var totalLines = terminalWidget.lineCount || 1
                            var visibleLines = terminalWidget.visibleLineCount || 1
                            return Math.max(0, totalLines - visibleLines)
                        }
                        
                        property bool isUserDragging: false
                        property int lastTerminalScrollOffset: -1
                        
                        
                        function updatePositionFromTerminal() {
                            if (!terminalWidget || isUserDragging || pressed) return
                            var scrollOffset = terminalWidget.scrollOffset || 0
                            if (scrollOffset === lastTerminalScrollOffset) return
                            
                            var totalLines = terminalWidget.lineCount || 1
                            var visibleLines = terminalWidget.visibleLineCount || 1
                            var maxScroll = Math.max(0, totalLines - visibleLines)
                            var newPosition = maxScroll > 0 ? scrollOffset / maxScroll : 0
                            
                            
                            if (Math.abs(position - newPosition) > 0.001) {
                                position = newPosition
                            }
                            lastTerminalScrollOffset = scrollOffset
                        }
                        
                        
                        Component.onCompleted: {
                            updatePositionFromTerminal()
                        }
                        
                        
                        onPositionChanged: {
                            if (pressed && terminalWidget && !isUserDragging) {
                                isUserDragging = true
                                var totalLines = terminalWidget.lineCount || 1
                                var visibleLines = terminalWidget.visibleLineCount || 1
                                var maxScroll = Math.max(0, totalLines - visibleLines)
                                var newScrollOffset = Math.round(position * maxScroll)
                                terminalWidget.scrollOffset = newScrollOffset
                                lastTerminalScrollOffset = newScrollOffset
                            }
                        }
                        
                        onPressedChanged: {
                            if (pressed) {
                                isUserDragging = true
                            } else {
                                isUserDragging = false
                                Qt.callLater(function() {
                                    updatePositionFromTerminal()
                                })
                            }
                        }
                        
                        
                        Connections {
                            target: terminalWidget
                            function onScrollOffsetChanged() {
                                if (!scrollBar.pressed && !scrollBar.isUserDragging) {
                                    scrollBar.updatePositionFromTerminal()
                                }
                            }
                        }
                        
                        contentItem: Rectangle {
                            implicitWidth: 8
                            radius: 4
                            color: scrollBar.pressed ? theme.primaryColor : (scrollBar.hovered ? theme.secondaryTextColor : theme.borderColor)
                            
                            Behavior on color {
                                ColorAnimation { duration: 150 }
                            }
                        }
                        
                        background: Rectangle {
                            implicitWidth: 8
                            color: theme.backgroundColor
                            opacity: 0.3
                            radius: 4
                        }
                    }
                }
            }
            
            
            
            
            Rectangle {
                Layout.fillWidth: true
                height: 60
                color: theme.cardBackground
                border.color: theme.borderColor
                border.width: 1
                
                RowLayout {
                    anchors.fill: parent
                    anchors.margins: theme.spacingMd
                    spacing: theme.spacingSm
                    
                    Button {
                        text: "Clear"
                        onClicked: clearOutput()
                        background: Rectangle {
                            color: parent.hovered ? (ThemeManager.currentMode === ThemeManager.Dark ? Qt.lighter(theme.cardBackground, 1.2) : "#f8f9fa") : theme.cardBackground
                            border.color: theme.borderColor
                            border.width: 1
                            radius: theme.radiusSm
                        }
                        contentItem: Text {
                            text: parent.text
                            color: theme.textColor
                            horizontalAlignment: Text.AlignHCenter
                            verticalAlignment: Text.AlignVCenter
                        }
                    }
                    
                    Button {
                        id: copyButton
                        text: copySuccess ? "✓ Copied!" : "Copy to Clipboard"
                        property bool copySuccess: false
                        
                        onClicked: {
                            
                            if (outputLoader.item && outputLoader.item.children[0]) {
                                outputLoader.item.children[0].copyToClipboard()
                            }
                            
                            copySuccess = true
                            copySuccessTimer.restart()
                        }
                        
                        Timer {
                            id: copySuccessTimer
                            interval: 2000
                            onTriggered: copyButton.copySuccess = false
                        }
                        
                        background: Rectangle {
                            color: parent.hovered ? (ThemeManager.currentMode === ThemeManager.Dark ? Qt.lighter(theme.cardBackground, 1.2) : "#f8f9fa") : theme.cardBackground
                            border.color: theme.borderColor
                            border.width: 1
                            radius: theme.radiusSm
                        }
                        contentItem: Text {
                            text: parent.text
                            color: theme.textColor
                            horizontalAlignment: Text.AlignHCenter
                            verticalAlignment: Text.AlignVCenter
                        }
                    }
                    
                    Button {
                        visible: isRunning
                        text: "■ Stop"
                        
                        onClicked: {
                            if (typeof scriptOrchestrator !== 'undefined') {
                                scriptOrchestrator.stopScript(scriptPath)
                            }
                        }
                        
                        background: Rectangle {
                            color: parent.hovered ? "#d32f2f" : "#dc3545"
                            border.color: parent.hovered ? "#c62828" : "#dc3545"
                            border.width: 1
                            radius: theme.radiusSm
                        }
                        contentItem: Text {
                            text: parent.text
                            color: "#ffffff"
                            font.bold: true
                            horizontalAlignment: Text.AlignHCenter
                            verticalAlignment: Text.AlignVCenter
                        }
                    }
                    
                    Item { Layout.fillWidth: true }
                    
                    Text {
                        visible: isRunning
                        text: "Script is running in background"
                        font.pixelSize: theme.fontSizeSm
                        color: theme.secondaryTextColor
                    }
                    
                    Button {
                        text: "Close"
                        onClicked: outputWindow.hide()
                        background: Rectangle {
                            color: parent.hovered ? theme.primaryHover : theme.primaryColor
                            radius: theme.radiusSm
                        }
                        contentItem: Text {
                            text: parent.text
                            color: "#ffffff"
                            font.bold: true
                            horizontalAlignment: Text.AlignHCenter
                            verticalAlignment: Text.AlignVCenter
                        }
                    }
                }
            }
        }
    }
}

