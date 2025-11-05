import TaskForge 1.0
import QtQuick 2.15
import QtQuick.Controls 2.15
import QtQuick.Layouts 1.15
import "components"
import "add_script"

Item {
    id: scriptsView
    
    property string searchText: ""
    property string currentFilterType: "All Types"
    property string currentSortOrder: "Name A-Z"
    property int totalScripts: 0
    property int runningScripts: 0
    property int scheduledScripts: 0
    
    
    property bool parameterPanelVisible: false
    property var currentParameterScript: null
    
    
    property var theme: ThemeManager.currentTheme
    
    
    property var outputWindowManagerRef: outputWindowManager
    
    
    property alias scriptReviewForm: scriptReviewForm
    
    function reloadList() {
        console.log("ScriptsView: reloadList() called")
        scriptViewDataModel.reloadData();
        
        
        sectionsRepeater.model = null;
        sectionsRepeater.model = scriptViewDataModel.getSections();
        
        updateStats();
        console.log("ScriptsView: reloadList() completed, total scripts:", totalScripts)
    }
    
    function updateStats() {
        totalScripts = scriptViewDataModel.rowCount();
        runningScripts = 0;
        scheduledScripts = 0;
    }
    
    function getCurrentTime() {
        var now = new Date();
        return now.toLocaleTimeString();
    }
    
    function showParameterPanel(scriptModel) {
        currentParameterScript = scriptModel
        parameterPanelVisible = true
        parameterPanel.open()
    }

    Connections {
        target: tfUtils
        function onScriptAddedToDB(path) {
            reloadList()
        }
        function onScriptUpdated(path) {
            scriptViewDataModel.refreshScript(path)
        }
        function onScriptDeleted(path) {
            console.log("ScriptsView: Received scriptDeleted signal for:", path)
            reloadList()
        }
    }
    
    
    Connections {
        target: scriptOrchestrator
        
        function onOpenOutputWindow(scriptPath, scriptAlias, executedCommand, shouldShow) {
            console.log("Opening output window for:", scriptAlias, "shouldShow:", shouldShow)
            outputWindowManager.createWindow(scriptPath, scriptAlias, executedCommand, shouldShow)
        }
        
        function onScriptRunningStateChanged(path, isRunning) {
            console.log("ScriptsView: Script running state changed:", path, isRunning)
            scriptViewDataModel.updateScriptRunningState(path, isRunning)
        }
        
        function onScriptPtyMasterFd(scriptPath, masterFd) {
            console.log("Received PTY master FD for:", scriptPath, "FD:", masterFd)
            outputWindowManager.setProcessMasterFd(scriptPath, masterFd)
        }
        
        function onScriptOutput(scriptPath, output) {
            outputWindowManager.appendOutput(scriptPath, output, "stdout")
        }
        
        function onScriptError(scriptPath, error) {
            outputWindowManager.appendOutput(scriptPath, error, "stderr")
        }
        
        function onScriptFinished(scriptPath, success) {
            outputWindowManager.setRunningState(scriptPath, false)
        }
    }

    Component.onCompleted: function() {
        reloadList()
        sectionsRepeater.model = scriptViewDataModel.getSections()
    }
    
    
    Rectangle {
        anchors.fill: parent
        color: theme.backgroundColor
    }
    
    ColumnLayout {
        id: mainContent
        anchors.fill: parent
        anchors.leftMargin: parameterPanelVisible ? -parent.width * 0.05 : 0
        spacing: 0
        
        Behavior on anchors.leftMargin {
            NumberAnimation { duration: 300; easing.type: Easing.InOutQuad }
        }
        
        ModernHeader {
            id: header
            Layout.fillWidth: true
            Layout.preferredHeight: 100
            
            onSearchChanged: function(text) {
                searchText = text;
                scriptViewDataModel.setSearchFilter(text);
                sectionsRepeater.model = scriptViewDataModel.getSections();
            }
            
            onFilterChanged: function(filter) {
                currentFilterType = filter;
            }
            
            onSortChanged: function(sort) {
                currentSortOrder = sort;
            }
            
            onAddScriptClicked: function() {
                console.log("Add script button clicked - opening blank script form")
                scriptReviewForm.loadBlankTask()
            }
        }
        
        ScrollView {
            id: scrollView
            Layout.fillWidth: true
            Layout.fillHeight: true
            clip: true
            contentWidth: availableWidth
            
            Column {
                id: scriptsColumn
                width: scrollView.availableWidth - 32
                leftPadding: 16
                rightPadding: 16
                topPadding: 16
                bottomPadding: 16
                spacing: 20
                
                Repeater {
                    id: sectionsRepeater
                    model: scriptViewDataModel.getSections()
                    
                    delegate: Column {
                        id: sectionColumn
                        width: parent.width
                        spacing: 12
                        
                        property string sectionName: modelData
                        property bool sectionExpanded: scriptViewDataModel.isSectionExpanded(sectionName)
                        
                        
                        Rectangle {
                            width: parent.width
                            height: 40
                            color: ThemeManager.currentTheme.cardBackground
                            radius: 8
                            border.color: ThemeManager.currentTheme.borderColor
                            border.width: 1
                            
                            Row {
                                anchors.fill: parent
                                anchors.margins: 12
                                spacing: 8
                                
                                
                                Text {
                                    text: sectionExpanded ? "▼" : "▶"
                                    font.pixelSize: 12
                                    color: ThemeManager.currentTheme.textColor
                                    anchors.verticalCenter: parent.verticalCenter
                                }
                                
                                
                                Text {
                                    text: sectionName
                                    font.pixelSize: 16
                                    font.bold: true
                                    color: ThemeManager.currentTheme.textColor
                                    anchors.verticalCenter: parent.verticalCenter
                                }
                                
                                
                                Text {
                                    text: "(" + scriptViewDataModel.getScriptsForSection(sectionName).length + ")"
                                    font.pixelSize: 14
                                    color: ThemeManager.currentTheme.secondaryTextColor
                                    anchors.verticalCenter: parent.verticalCenter
                                }
                            }
                            
                            MouseArea {
                                anchors.fill: parent
                                cursorShape: Qt.PointingHandCursor
                                onClicked: {
                                    sectionColumn.sectionExpanded = !sectionColumn.sectionExpanded
                                    scriptViewDataModel.setSectionExpanded(sectionName, sectionColumn.sectionExpanded)
                                }
                            }
                        }
                        
                       GridLayout {
                           id: scriptGrid
                           visible: sectionExpanded
                           width: parent.width
                           columns: 2
                           rowSpacing: 12
                           columnSpacing: 12

                           Repeater {
                               model: scriptViewDataModel.getScriptsForSection(sectionName)

                               delegate: ModernScriptCard {
                                   Layout.fillWidth: true
                                   Layout.minimumWidth: 200
                                   Layout.preferredHeight: 120
                                   scriptModel: modelData
                                   isSelected: false
                                   hasSchedule: false
                                  outputWindowManager: scriptsView.outputWindowManagerRef

                                   onShowParameterDialog: function(model) {
                                       showParameterPanel(model)
                                   }

                                   onEditScriptRequested: function(model) {
                                       console.log("Edit script requested for:", model.alias)
                                       console.log("Loading script by ID:", model._id)
                                       scriptReviewForm.loadExistingScriptById(model._id)
                                   }
                               }
                           }
                       }
                    }
                }
            }
        }
        
        ModernStatusBar {
            id: statusBar
            Layout.fillWidth: true
            Layout.preferredHeight: 40
            totalScripts: scriptsView.totalScripts
            runningScripts: scriptsView.runningScripts
            scheduledScripts: scriptsView.scheduledScripts
            lastUpdate: getCurrentTime()
        }
        
    }
    
    
    SmartScriptFilePicker {
        id: scriptFilePicker
        onFileSelected: function(path) {
            
            var localPath = path.toString().replace("file://", "")
            console.log("Converted path:", localPath)
            
            var metadata = tfUtils.detectScriptMetadata(localPath)
            console.log("Detected metadata:", JSON.stringify(metadata))
            scriptReviewForm.loadMetadata(metadata, localPath, false)
        }
        onManualEntryRequested: function() {
            manualScriptEditor.show()
        }
    }
    
    
    ManualScriptEditor {
        id: manualScriptEditor
        onScriptSaved: function(content, filename) {
            
            var savedPath = tfUtils.saveManualScript(content, filename)
            
            var metadata = tfUtils.detectScriptMetadata(content)
            
            scriptReviewForm.loadMetadata(metadata, savedPath, true)
        }
    }
    
    
    ScriptReviewForm {
        id: scriptReviewForm
        onScriptSaved: {
            console.log("Script saved successfully")
            reloadList()  
        }
    }
    
    
    ScriptParameterPopup {
        id: scriptParameterPopup
        onAccepted: function(parameters) {
            console.log("Parameters collected from popup:", JSON.stringify(parameters))
            if (scriptParameterPopup.scriptModel) {
                scriptOrchestrator.startScriptWithParameters(scriptParameterPopup.scriptModel, parameters)
            }
        }
        onRejected: function() {
            console.log("Parameter collection cancelled from popup")
        }
    }
    
    
    
    
    
    
    OutputWindowManager {
        id: outputWindowManager
    }
    
    
    SlidingParameterPanel {
        id: parameterPanel
        anchors.fill: parent
        scriptModel: currentParameterScript
        isOpen: parameterPanelVisible
        
        onAccepted: function(parameters) {
            console.log("Parameters collected from panel:", JSON.stringify(parameters))
            if (currentParameterScript) {
                scriptOrchestrator.startScriptWithParameters(currentParameterScript, parameters)
            }
            parameterPanelVisible = false
            currentParameterScript = null
        }
        
        onCancelled: {
            console.log("Parameter collection cancelled from panel")
            parameterPanelVisible = false
            currentParameterScript = null
        }
    }
    
}

