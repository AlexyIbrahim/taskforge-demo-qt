import QtQuick 2.15
import QtQuick.Controls 2.15
import QtQuick.Layouts 1.15
import QtQuick.Window 2.15
import TaskForge
import "components"

Window {
    id: settingsWindow
    title: "Settings"
    width: 1200
    height: 800
    modality: Qt.ApplicationModal
    flags: Qt.Dialog
    visible: true
    
    
    WindowShortcuts {
        targetWindow: settingsWindow
    }
    
    
    onClosing: function(close) {
        close.accepted = true
        
        visible = false
    }
    
    
    Rectangle {
        anchors.fill: parent
        color: ThemeManager.currentTheme.backgroundColor
        
        RowLayout {
            anchors.fill: parent
            spacing: 0
            
            
            Rectangle {
                Layout.preferredWidth: 200
                Layout.fillHeight: true
                color: ThemeManager.currentTheme.backgroundColor
                
                
                Rectangle {
                    width: 1
                    height: parent.height
                    anchors.right: parent.right
                    color: ThemeManager.currentTheme.borderColor
                }
                
                ColumnLayout {
                    anchors.fill: parent
                    anchors.margins: 0
                    spacing: 0
                    
                    
                    Rectangle {
                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        color: "transparent"
                        
                        Column {
                            anchors.fill: parent
                            anchors.topMargin: 20
                            spacing: 0
                            
                            
                            Rectangle {
                                width: parent.width
                                height: 40
                                color: tabBar.currentIndex === 0 ? ThemeManager.currentTheme.primaryColor + "30" : "transparent"
                                
                                Text {
                                    anchors.left: parent.left
                                    anchors.leftMargin: 24
                                    anchors.verticalCenter: parent.verticalCenter
                                    text: "General"
                                    font.pixelSize: 14
                                    font.bold: tabBar.currentIndex === 0
                                    color: tabBar.currentIndex === 0 ? ThemeManager.currentTheme.primaryColor : ThemeManager.currentTheme.textColor
                                }
                                
                                MouseArea {
                                    anchors.fill: parent
                                    cursorShape: Qt.PointingHandCursor
                                    onClicked: tabBar.currentIndex = 0
                                }
                            }
                            
                            
                            Rectangle {
                                width: parent.width
                                height: 40
                                color: tabBar.currentIndex === 1 ? ThemeManager.currentTheme.primaryColor + "30" : "transparent"
                                
                                Text {
                                    anchors.left: parent.left
                                    anchors.leftMargin: 24
                                    anchors.verticalCenter: parent.verticalCenter
                                    text: "Sections"
                                    font.pixelSize: 14
                                    font.bold: tabBar.currentIndex === 1
                                    color: tabBar.currentIndex === 1 ? ThemeManager.currentTheme.primaryColor : ThemeManager.currentTheme.textColor
                                }
                                
                                MouseArea {
                                    anchors.fill: parent
                                    cursorShape: Qt.PointingHandCursor
                                    onClicked: tabBar.currentIndex = 1
                                }
                            }
                            
                            
                            Rectangle {
                                width: parent.width
                                height: 40
                                color: tabBar.currentIndex === 2 ? ThemeManager.currentTheme.primaryColor + "30" : "transparent"
                                
                                Text {
                                    anchors.left: parent.left
                                    anchors.leftMargin: 24
                                    anchors.verticalCenter: parent.verticalCenter
                                    text: "Advanced"
                                    font.pixelSize: 14
                                    font.bold: tabBar.currentIndex === 2
                                    color: tabBar.currentIndex === 2 ? ThemeManager.currentTheme.primaryColor : ThemeManager.currentTheme.textColor
                                }
                                
                                MouseArea {
                                    anchors.fill: parent
                                    cursorShape: Qt.PointingHandCursor
                                    onClicked: tabBar.currentIndex = 2
                                }
                            }
                            
                            
                            Rectangle {
                                width: parent.width
                                height: 40
                                color: tabBar.currentIndex === 3 ? ThemeManager.currentTheme.primaryColor + "30" : "transparent"
                                
                                Text {
                                    anchors.left: parent.left
                                    anchors.leftMargin: 24
                                    anchors.verticalCenter: parent.verticalCenter
                                    text: "Updates"
                                    font.pixelSize: 14
                                    font.bold: tabBar.currentIndex === 3
                                    color: tabBar.currentIndex === 3 ? ThemeManager.currentTheme.primaryColor : ThemeManager.currentTheme.textColor
                                }
                                
                                MouseArea {
                                    anchors.fill: parent
                                    cursorShape: Qt.PointingHandCursor
                                    onClicked: tabBar.currentIndex = 3
                                }
                            }
                        }
                    }
                }
            }
            
            
            Rectangle {
                Layout.fillWidth: true
                Layout.fillHeight: true
                color: ThemeManager.currentTheme.backgroundColor
                
                
                ScrollView {
                    anchors.fill: parent
                    contentWidth: width
                    
                    ColumnLayout {
                        width: parent.width
                        spacing: 0
                        
                        
                        StackLayout {
                            id: stackLayout
                            Layout.fillWidth: true
                            Layout.fillHeight: true
                            currentIndex: tabBar.currentIndex
                                
                                
                                ColumnLayout {
                                    spacing: 0
                                
                                
                                Rectangle {
                                    Layout.fillWidth: true
                                    Layout.preferredHeight: 200
                                    color: "transparent"
                                    
                                    ColumnLayout {
                                        anchors.fill: parent
                                        anchors.margins: 30
                                        spacing: 20
                                        
                                        Text {
                                            text: "Startup"
                                            font.pixelSize: 18
                                            font.bold: true
                                            color: ThemeManager.currentTheme.textColor
                                        }
                                        
                                        
                                        Row {
                                            spacing: 12
                                            
                                            AICheckBox {
                                                id: startAtLoginCheckbox
                                                text: "Launch TaskForge on system startup"
                                                
                                                Component.onCompleted: {
                                                    if (typeof autostartManager !== 'undefined') {
                                                        checked = autostartManager.enabled
                                                    }
                                                }
                                                
                                                onCheckedChanged: {
                                                    if (typeof autostartManager !== 'undefined' && checked !== autostartManager.enabled) {
                                                        autostartManager.enabled = checked
                                                    }
                                                }
                                            }
                                        }
                                        
                                        Text {
                                            text: "Automatically start TaskForge when you log in to your computer"
                                            font.pixelSize: 13
                                            color: ThemeManager.currentTheme.secondaryTextColor
                                            wrapMode: Text.WordWrap
                                            Layout.fillWidth: true
                                        }
                                    }
                                }
                            }
                            
                            
                            SectionsSettingsPanel {
                                id: sectionsPanel
                            }
                            
                            
                            ColumnLayout {
                                spacing: 0
                                
                                
                                Rectangle {
                                    Layout.fillWidth: true
                                    Layout.preferredHeight: 140
                                    color: "transparent"
                                    
                                    ColumnLayout {
                                        anchors.fill: parent
                                        anchors.margins: 30
                                        spacing: 12
                                            
                                        Text {
                                            text: "Script Directory"
                                            font.pixelSize: 16
                                            font.bold: true
                                            color: ThemeManager.currentTheme.textColor
                                        }
                                        
                                        Text {
                                            text: "location where TaskForge stores internal scripts and manages external ones."
                                            font.pixelSize: 13
                                            color: ThemeManager.currentTheme.secondaryTextColor
                                            wrapMode: Text.WordWrap
                                        }
                                        
                                        Rectangle {
                                            Layout.fillWidth: true
                                            height: 32
                                            radius: ThemeManager.currentTheme.radiusSm
                                            color: ThemeManager.currentTheme.editableFieldBackground
                                            border.color: ThemeManager.currentTheme.editableFieldBorder
                                            border.width: 1
                                            
                                            Text {
                                                anchors.fill: parent
                                                anchors.margins: 8
                                                anchors.leftMargin: 12
                                                anchors.rightMargin: 12
                                                text: scriptStorageManager.getScriptsDirectory()
                                                font.pixelSize: 13
                                                color: ThemeManager.currentTheme.textColor
                                                elide: Text.ElideLeft
                                                verticalAlignment: Text.AlignVCenter
                                            }
                                        }
                                        
                                        
                                        Button {
                                            Layout.preferredWidth: 120
                                            height: 28
                                            text: "Open Directory"
                                            font.pixelSize: 12
                                            background: Rectangle {
                                                color: parent.pressed ? ThemeManager.currentTheme.hoverColor : ThemeManager.currentTheme.editableFieldBackground
                                                radius: ThemeManager.currentTheme.radiusSm
                                                border.color: ThemeManager.currentTheme.editableFieldBorder
                                                border.width: 1
                                            }
                                            contentItem: Text {
                                                text: parent.text
                                                font: parent.font
                                                color: ThemeManager.currentTheme.textColor
                                                horizontalAlignment: Text.AlignHCenter
                                                verticalAlignment: Text.AlignVCenter
                                            }
                                            onClicked: {
                                                if (typeof tfUtils !== 'undefined') {
                                                    tfUtils.openFolder(scriptStorageManager.getScriptsDirectory())
                                                }
                                            }
                                        }
                                    }
                                }
                                
                                
                                Rectangle {
                                    Layout.fillWidth: true
                                    Layout.preferredHeight: 100
                                    Layout.topMargin: 20
                                    color: "transparent"
                                    
                                    ColumnLayout {
                                        anchors.fill: parent
                                        anchors.margins: 30
                                        spacing: 12
                                        
                                        Text {
                                            text: "Application Information"
                                            font.pixelSize: 16
                                            font.bold: true
                                            color: ThemeManager.currentTheme.textColor
                                        }
                                        
                                        RowLayout {
                                            Layout.fillWidth: true
                                            spacing: 40
                                            
                                            Column {
                                                spacing: 4
                                                
                                                Text {
                                                    text: "Version"
                                                    font.pixelSize: 13
                                                    color: ThemeManager.currentTheme.secondaryTextColor
                                                }
                                                
                                                Text {
                                                    text: updateManager.currentVersion
                                                    font.pixelSize: 14
                                                    color: ThemeManager.currentTheme.textColor
                                                }
                                            }
                                            
                                            Column {
                                                spacing: 4
                                                
                                                Text {
                                                    text: "Build"
                                                    font.pixelSize: 13
                                                    color: ThemeManager.currentTheme.secondaryTextColor
                                                }
                                                
                                                Text {
                                                    text: typeof tfUtils !== 'undefined' ? tfUtils.getBuildType() : "Unknown"
                                                    font.pixelSize: 14
                                                    color: ThemeManager.currentTheme.textColor
                                                }
                                            }
                                        }
                                    }
                                }
                                
                                
                                Rectangle {
                                    Layout.fillWidth: true
                                    Layout.preferredHeight: 120
                                    Layout.topMargin: 20
                                    color: "transparent"
                                    
                                    ColumnLayout {
                                        anchors.fill: parent
                                        anchors.margins: 30
                                        spacing: 12
                                        
                                        Text {
                                            text: "Database Management"
                                            font.pixelSize: 16
                                            font.bold: true
                                            color: ThemeManager.currentTheme.textColor
                                        }
                                        
                                        RowLayout {
                                            Layout.fillWidth: true
                                            spacing: 12
                                            
                                            Column {
                                                Layout.fillWidth: true
                                                spacing: 4
                                                
                                                Text {
                                                    text: "Clear Database"
                                                    font.pixelSize: 14
                                                    color: ThemeManager.currentTheme.textColor
                                                }
                                                
                                                Text {
                                                    text: "Delete all scripts, settings, and data. This cannot be undone."
                                                    font.pixelSize: 12
                                                    color: ThemeManager.currentTheme.errorColor
                                                    wrapMode: Text.WordWrap
                                                }
                                            }
                                            
                                            Button {
                                                Layout.preferredWidth: 140
                                                height: 32
                                                text: "Clear Database"
                                                font.pixelSize: 12
                                                background: Rectangle {
                                                    color: parent.pressed ? Qt.darker(ThemeManager.currentTheme.errorColor, 1.2) : "transparent"
                                                    radius: ThemeManager.currentTheme.radiusSm
                                                    border.color: ThemeManager.currentTheme.errorColor
                                                    border.width: 1
                                                }
                                                contentItem: Text {
                                                    text: parent.text
                                                    font: parent.font
                                                    color: ThemeManager.currentTheme.errorColor
                                                    horizontalAlignment: Text.AlignHCenter
                                                    verticalAlignment: Text.AlignVCenter
                                                }
                                                onClicked: clearDatabaseDialog.open()
                                            }
                                        }
                                    }
                                }
                            }
                            
                            
                            ColumnLayout {
                                spacing: 0
                                
                                
                                Rectangle {
                                    Layout.fillWidth: true
                                    Layout.preferredHeight: 400
                                    color: "transparent"
                                    
                                    ColumnLayout {
                                        anchors.fill: parent
                                        anchors.margins: 30
                                        spacing: 20
                                        
                                        UpdateSettingsPanel {
                                            Layout.fillWidth: true
                                        }
                                    }
                                }
                            }
                        }
                    }
                }
            }
        }
    }
    
    TabBar {
        id: tabBar
        visible: false
        currentIndex: 0
    }
    
    
    Dialog {
        id: clearDatabaseDialog
        title: "Clear Database?"
        modal: true
        anchors.centerIn: parent
        width: 450
        
        background: Rectangle {
            color: ThemeManager.currentTheme.backgroundColor
            border.color: ThemeManager.currentTheme.borderColor
            border.width: 1
            radius: 8
        }
        
        ColumnLayout {
            anchors.fill: parent
            spacing: 16
            
            Text {
                text: "⚠️ This will permanently delete:"
                font.pixelSize: 14
                font.bold: true
                color: ThemeManager.currentTheme.textColor
                Layout.fillWidth: true
            }
            
            Column {
                Layout.fillWidth: true
                spacing: 8
                
                Text {
                    text: "• All scripts and their configurations"
                    font.pixelSize: 13
                    color: ThemeManager.currentTheme.textColor
                }
                Text {
                    text: "• All event triggers"
                    font.pixelSize: 13
                    color: ThemeManager.currentTheme.textColor
                }
                Text {
                    text: "• All application settings"
                    font.pixelSize: 13
                    color: ThemeManager.currentTheme.textColor
                }
                Text {
                    text: "• Script execution history"
                    font.pixelSize: 13
                    color: ThemeManager.currentTheme.textColor
                }
            }
            
            Text {
                text: "This action cannot be undone."
                font.pixelSize: 13
                font.bold: true
                color: ThemeManager.currentTheme.errorColor
                Layout.fillWidth: true
                Layout.topMargin: 12
            }
            
            RowLayout {
                Layout.fillWidth: true
                Layout.topMargin: 16
                spacing: 12
                
                Item { Layout.fillWidth: true }
                
                Button {
                    text: "Cancel"
                    Layout.preferredWidth: 100
                    height: 32
                    background: Rectangle {
                        color: parent.pressed ? ThemeManager.currentTheme.hoverColor : "transparent"
                        radius: ThemeManager.currentTheme.radiusSm
                        border.color: ThemeManager.currentTheme.editableFieldBorder
                        border.width: 1
                    }
                    contentItem: Text {
                        text: parent.text
                        font.pixelSize: 12
                        color: ThemeManager.currentTheme.textColor
                        horizontalAlignment: Text.AlignHCenter
                        verticalAlignment: Text.AlignVCenter
                    }
                    onClicked: clearDatabaseDialog.close()
                }
                
                Button {
                    text: "Clear Database"
                    Layout.preferredWidth: 140
                    height: 32
                    background: Rectangle {
                        color: parent.pressed ? Qt.darker(ThemeManager.currentTheme.errorColor, 1.2) : ThemeManager.currentTheme.errorColor
                        radius: ThemeManager.currentTheme.radiusSm
                    }
                    contentItem: Text {
                        text: parent.text
                        font.pixelSize: 12
                        color: "white"
                        horizontalAlignment: Text.AlignHCenter
                        verticalAlignment: Text.AlignVCenter
                    }
                    onClicked: {
                        clearDatabaseDialog.close()
                        if (typeof tfUtils !== 'undefined') {
                            tfUtils.clearDatabase()
                            console.log("Database cleared successfully")
                        }
                    }
                }
            }
        }
    }
}