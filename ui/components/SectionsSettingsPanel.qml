import TaskForge 1.0
import QtQuick 2.15
import QtQuick.Controls 2.15
import QtQuick.Layouts 1.15
import QtQuick.Window 2.15

ColumnLayout {
    id: root
    spacing: 0
    
    property var sections: []
    property var editingSectionId: ""
    
    
    Component.onCompleted: {
        reloadSections()
    }
    
    function reloadSections() {
        console.log("[SectionsSettingsPanel] reloadSections() called")
        if (typeof SectionService !== 'undefined') {
            console.log("[SectionsSettingsPanel] SectionService is defined, calling getAllSections()")
            sections = SectionService.getAllSections()
            console.log("[SectionsSettingsPanel] Loaded", sections.length, "sections")
            console.log("[SectionsSettingsPanel] Sections data:", JSON.stringify(sections))
        } else {
            console.log("[SectionsSettingsPanel] ERROR: SectionService is undefined")
        }
    }
    
    
    Rectangle {
        Layout.fillWidth: true
        Layout.preferredHeight: 60
        color: "transparent"
        
        RowLayout {
            anchors.fill: parent
            anchors.leftMargin: 40
            anchors.rightMargin: 40
            spacing: 12
            
            Item { Layout.fillWidth: true }
            
            AIButton {
                Layout.preferredWidth: 120
                text: "+ Add Section"
                onClicked: {
                    addSectionDialog.open()
                }
            }
        }
    }
    
    
    ScrollView {
        id: sectionsScrollView
        Layout.fillWidth: true
        Layout.fillHeight: true
        clip: true
        
        Column {
            id: sectionsColumn
            width: sectionsScrollView.availableWidth
            leftPadding: 40
            rightPadding: 40
            topPadding: 20
            spacing: 12
            
            Component.onCompleted: {
                console.log("[SectionsSettingsPanel] Column created, sections.length:", sections.length)
                console.log("[SectionsSettingsPanel] Column width:", width, "parent width:", parent.width, "viewport width:", ScrollView.viewport ? ScrollView.viewport.width : "N/A")
            }
            
            onWidthChanged: {
                console.log("[SectionsSettingsPanel] Column width changed to:", width)
            }
            
            Repeater {
                model: sections
                
                delegate: Rectangle {
                    width: Math.max(0, sectionsColumn.width - sectionsColumn.leftPadding - sectionsColumn.rightPadding)
                    height: 60
                    color: ThemeManager.currentTheme.cardBackground
                    border.color: ThemeManager.currentTheme.borderColor
                    border.width: 1
                    radius: ThemeManager.currentTheme.radiusMd || 8
                    
                    property var sectionData: modelData
                    property bool isDefaultSection: sectionData && (function() {
                        var sectionId = sectionData._id || ""
                        var defaultId = SectionService.getDefaultSectionId()
                        
                        sectionId = sectionId.replace(/[{}]/g, '')
                        defaultId = defaultId.replace(/[{}]/g, '')
                        return sectionId === defaultId
                    })()
                    property bool isEditing: editingSectionId === sectionData._id
                    
                    Component.onCompleted: {
                        console.log("[SectionsSettingsPanel] Rectangle created, width:", width, "height:", height, "section:", sectionData ? sectionData.name : "null", "id:", sectionData ? sectionData._id : "null", "column width:", sectionsColumn.width)
                    }
                    
                    onWidthChanged: {
                        if (width > 0) {
                            console.log("[SectionsSettingsPanel] Rectangle width updated to:", width)
                        }
                    }
                    
                    RowLayout {
                        anchors.fill: parent
                        anchors.margins: 16
                        spacing: 12
                        
                        
                        Item {
                            Layout.fillWidth: true
                            Layout.preferredHeight: 28
                            
                            AITextField {
                                id: sectionNameField
                                anchors.fill: parent
                                text: sectionData ? sectionData.name : ""
                                enabled: isEditing && !isDefaultSection
                                visible: isEditing
                                
                                onEditingFinished: {
                                    if (isEditing && text.trim() !== "") {
                                        var success = SectionService.updateSection(sectionData._id, text.trim())
                                        if (success) {
                                            editingSectionId = ""
                                            reloadSections()
                                        }
                                    }
                                }
                            }
                            
                            Text {
                                anchors.fill: parent
                                anchors.leftMargin: 0
                                text: sectionData ? (sectionData.name || "Unnamed") : "Loading..."
                                font.pixelSize: 14
                                color: ThemeManager.currentTheme.textColor
                                verticalAlignment: Text.AlignVCenter
                                visible: !isEditing
                            }
                        }
                        
                        
                        AIButton {
                            text: isEditing ? "Save" : "Edit"
                            Layout.preferredWidth: 80
                            visible: !isDefaultSection
                            enabled: !isEditing || (sectionNameField.text.trim() !== "" && sectionNameField.text.trim() !== sectionData.name)
                            
                            onClicked: {
                                if (isEditing) {
                                    
                                    var success = SectionService.updateSection(sectionData._id, sectionNameField.text.trim())
                                    if (success) {
                                        editingSectionId = ""
                                        reloadSections()
                                    }
                                } else {
                                    
                                    editingSectionId = sectionData._id
                                }
                            }
                        }
                        
                        
                        AIButton {
                            text: "Delete"
                            variant: "danger"
                            Layout.preferredWidth: 80
                            visible: !isDefaultSection
                            enabled: !isEditing
                            
                            onClicked: {
                                
                                var scriptCount = SectionService.getScriptCountForSection(sectionData._id)
                                
                                if (scriptCount > 0) {
                                    
                                    deleteConfirmDialog.scriptCount = scriptCount
                                    deleteConfirmDialog.sectionName = sectionData.name
                                    deleteConfirmDialog.sectionId = sectionData._id
                                    deleteConfirmDialog.open()
                                } else {
                                    
                                    var deletedCount = SectionService.deleteSection(sectionData._id)
                                    if (deletedCount >= 0) {
                                        reloadSections()
                                    }
                                }
                            }
                        }
                    }
                    
                    
                    ToolTip {
                        visible: isDefaultSection && deleteMouseArea.containsMouse
                        text: "Cannot delete Default section"
                    }
                    
                    MouseArea {
                        id: deleteMouseArea
                        anchors.fill: parent
                        hoverEnabled: true
                        acceptedButtons: Qt.NoButton
                    }
                }
            }
        }
    }
    
    
    Popup {
        id: addSectionDialog
        width: 400
        implicitHeight: contentLayout.implicitHeight + 40
        modal: true
        anchors.centerIn: Overlay.overlay
        closePolicy: Popup.CloseOnEscape | Popup.CloseOnPressOutside
        
        background: Rectangle {
            color: ThemeManager.currentTheme.cardBackground
            border.color: ThemeManager.currentTheme.borderColor
            border.width: 1
            radius: ThemeManager.currentTheme.radiusMd || 8
        }
        
        ColumnLayout {
            id: contentLayout
            anchors.left: parent.left
            anchors.right: parent.right
            anchors.top: parent.top
            anchors.bottom: parent.bottom
            anchors.leftMargin: 20
            anchors.rightMargin: 20
            anchors.topMargin: 20
            anchors.bottomMargin: 20
            spacing: 16
            
            Text {
                text: "Section Name"
                font.pixelSize: 14
                font.bold: true
                color: ThemeManager.currentTheme.textColor
            }
            
            AITextField {
                id: newSectionNameField
                Layout.fillWidth: true
                placeholderText: "Enter section name"
                focus: true
                
                onAccepted: {
                    addSectionButton.clicked()
                }
            }
            
            Item {
                Layout.fillHeight: true
            }
            
            RowLayout {
                Layout.fillWidth: true
                spacing: 12
                
                Item { Layout.fillWidth: true }
                
                AIButton {
                    text: "Cancel"
                    variant: "outline"
                    onClicked: {
                        newSectionNameField.text = ""
                        addSectionDialog.close()
                    }
                }
                
                AIButton {
                    id: addSectionButton
                    text: "Add"
                    enabled: newSectionNameField.text.trim() !== ""
                    
                    onClicked: {
                        var sectionId = SectionService.createSection(newSectionNameField.text.trim())
                        if (sectionId !== "") {
                            newSectionNameField.text = ""
                            addSectionDialog.close()
                            reloadSections()
                        }
                    }
                }
            }
        }
    }
    
    
    Popup {
        id: deleteConfirmDialog
        width: 400
        height: 200
        modal: true
        anchors.centerIn: Overlay.overlay
        closePolicy: Popup.CloseOnEscape | Popup.CloseOnPressOutside
        
        background: Rectangle {
            color: ThemeManager.currentTheme.cardBackground
            border.color: ThemeManager.currentTheme.borderColor
            border.width: 1
            radius: ThemeManager.currentTheme.radiusMd || 8
        }
        
        property int scriptCount: 0
        property string sectionName: ""
        property string sectionId: ""
        
        ColumnLayout {
            anchors.left: parent.left
            anchors.right: parent.right
            anchors.top: parent.top
            anchors.bottom: parent.bottom
            anchors.leftMargin: 20
            anchors.rightMargin: 20
            anchors.topMargin: 20
            anchors.bottomMargin: 20
            spacing: 16
            
            Text {
                Layout.fillWidth: true
                text: "Delete Section"
                font.pixelSize: 16
                font.bold: true
                color: ThemeManager.currentTheme.textColor
            }
            
            Text {
                Layout.fillWidth: true
                text: deleteConfirmDialog.scriptCount > 0 
                    ? "This section contains " + deleteConfirmDialog.scriptCount + " script(s). They will be moved to 'Default'. Delete anyway?"
                    : "Are you sure you want to delete \"" + deleteConfirmDialog.sectionName + "\"?"
                font.pixelSize: 14
                color: ThemeManager.currentTheme.textColor
                wrapMode: Text.WordWrap
                visible: true
            }
            
            RowLayout {
                Layout.fillWidth: true
                spacing: 12
                
                Item { Layout.fillWidth: true }
                
                AIButton {
                    text: "Cancel"
                    onClicked: {
                        deleteConfirmDialog.close()
                    }
                }
                
                AIButton {
                    text: "Delete"
                    variant: "danger"
                    onClicked: {
                        var deletedCount = SectionService.deleteSection(deleteConfirmDialog.sectionId)
                        if (deletedCount >= 0) {
                            reloadSections()
                            deleteConfirmDialog.close()
                        }
                    }
                }
            }
        }
    }
}

