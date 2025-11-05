import TaskForge 1.0
import QtQuick 2.15
import QtQuick.Controls 2.15
import QtQuick.Layouts 1.15

Rectangle {
    id: header
    color: ThemeManager.currentTheme.cardBackground
    
    Rectangle {
        anchors.bottom: parent.bottom
        anchors.left: parent.left
        anchors.right: parent.right
        height: 1
        color: ThemeManager.currentTheme.borderColor
    }

    property alias searchText: searchField.text
    property alias filterType: filterCombo.currentText
    property alias sortOrder: sortCombo.currentText
    
    signal searchChanged(string text)
    signal filterChanged(string filter)
    signal sortChanged(string sort)
    signal addScriptClicked()
    
    function emitAddScriptClicked() {
        console.log("ModernHeader: emitting addScriptClicked signal")
        addScriptClicked()
    }
    
    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 16
        spacing: 12
        
        RowLayout {
            Layout.fillWidth: true
            
            Text {
                text: "TaskForge"
                font.pixelSize: 24
                font.bold: true
                color: ThemeManager.currentTheme.textColor
            }
            
            Item { Layout.fillWidth: true }
            
            Row {
                spacing: 8
                
                Button {
                    text: "+ Add Script"
                    font.pixelSize: 12
                    font.bold: true
                    background: Rectangle {
                        color: ThemeManager.currentTheme.buttonPrimaryBackground
                        radius: 6
                        border.color: ThemeManager.currentTheme.buttonPrimaryBorder
                        border.width: 1
                    }
                    contentItem: Text {
                        text: parent.text
                        color: ThemeManager.currentTheme.buttonPrimaryText
                        font: parent.font
                        horizontalAlignment: Text.AlignHCenter
                        verticalAlignment: Text.AlignVCenter
                    }
                    onClicked: {
                        console.log("Add Script button clicked in ModernHeader")
                        header.emitAddScriptClicked()
                    }
                }
            }
        }
        
        RowLayout {
            Layout.fillWidth: true
            spacing: 12
            
            Rectangle {
                Layout.fillWidth: true
                Layout.preferredHeight: 36
                radius: 18
                color: ThemeManager.currentTheme.fieldBackground
                border.color: ThemeManager.currentTheme.fieldBorder
                border.width: 1
                
                RowLayout {
                    anchors.fill: parent
                    anchors.margins: 8
                    spacing: 8
                    
                    Text {
                        text: "🔍"
                        font.pixelSize: 14
                        color: ThemeManager.currentTheme.secondaryTextColor
                    }
                    
                    TextField {
                        id: searchField
                        Layout.fillWidth: true
                        placeholderText: "Search scripts..."
                        font.pixelSize: 14
                        color: ThemeManager.currentTheme.textColor
                        placeholderTextColor: ThemeManager.currentTheme.secondaryTextColor
                        background: Rectangle {
                            color: "transparent"
                        }
                        onTextChanged: header.searchChanged(text)
                    }
                }
            }
            
            ComboBox {
                id: filterCombo
                Layout.preferredWidth: 120
                model: ["All Types", "Python", "Bash", "JavaScript", "Ansible"]
                font.pixelSize: 12
                onCurrentTextChanged: header.filterChanged(currentText)
                
                background: Rectangle {
                    color: ThemeManager.currentTheme.fieldBackground
                    radius: 6
                    border.color: ThemeManager.currentTheme.fieldBorder
                    border.width: 1
                }
                
                contentItem: Text {
                    text: filterCombo.displayText
                    font: filterCombo.font
                    color: ThemeManager.currentTheme.textColor
                    verticalAlignment: Text.AlignVCenter
                    leftPadding: 8
                    rightPadding: filterCombo.indicator.width + filterCombo.spacing
                }
            }
            
            ComboBox {
                id: sortCombo
                Layout.preferredWidth: 120
                model: ["Name A-Z", "Name Z-A", "Last Run", "Success Rate", "Created Date"]
                font.pixelSize: 12
                onCurrentTextChanged: header.sortChanged(currentText)
                
                background: Rectangle {
                    color: ThemeManager.currentTheme.fieldBackground
                    radius: 6
                    border.color: ThemeManager.currentTheme.fieldBorder
                    border.width: 1
                }
                
                contentItem: Text {
                    text: sortCombo.displayText
                    font: sortCombo.font
                    color: ThemeManager.currentTheme.textColor
                    verticalAlignment: Text.AlignVCenter
                    leftPadding: 8
                    rightPadding: sortCombo.indicator.width + sortCombo.spacing
                }
            }
        }
    }
}

