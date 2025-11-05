import TaskForge 1.0
import QtQuick 2.15
import QtQuick.Controls 2.15
import QtQuick.Layouts 1.15

Rectangle {
    id: control
    
    
    property var theme: ThemeManager.currentTheme
    property color cardBackground: theme.cardBackground || "#ffffff"
    property color borderColor: theme.borderColor || "#e0e0e0"
    
    
    property string paramName: ""
    property string paramDisplayName: ""
    property string paramType: "string"
    property string paramDescription: ""
    property bool paramRequired: false
    property string paramDefault: ""
    property bool paramIsFromPlaceholder: false
    
    
    signal parameterChanged()
    signal removeRequested()
    
    implicitHeight: paramContent.implicitHeight + 20
    color: cardBackground
    radius: 4
    border.color: borderColor
    border.width: 1
    
    ColumnLayout {
        id: paramContent
        anchors.fill: parent
        anchors.margins: 12
        spacing: 8
        
        
        RowLayout {
            Layout.fillWidth: true
            spacing: 8
            
            
            ColumnLayout {
                Layout.preferredWidth: 140
                spacing: 4
                
                AILabel {
                    text: "Parameter Name"
                    variant: "small"
                    color: theme.secondaryTextColor
                }
                
                AITextField {
                    id: nameField
                    Layout.fillWidth: true
                    placeholderText: "param_name"
                    text: control.paramName
                    readOnly: control.paramIsFromPlaceholder
                    backgroundColor: control.paramIsFromPlaceholder ? theme.fieldBackground : theme.editableFieldBackground
                    onTextChanged: {
                        if (!control.paramIsFromPlaceholder) {
                            control.paramName = text
                            control.parameterChanged()
                        }
                    }
                }
            }
            
            
            ColumnLayout {
                Layout.fillWidth: true
                spacing: 4
                
                AILabel {
                    text: "Display Name"
                    variant: "small"
                    color: theme.secondaryTextColor
                }
                
                AITextField {
                    id: displayNameField
                    Layout.fillWidth: true
                    placeholderText: "Friendly name for UI"
                    text: control.paramDisplayName
                    onTextChanged: {
                        control.paramDisplayName = text
                        control.parameterChanged()
                    }
                }
            }
            
            
            ColumnLayout {
                Layout.preferredWidth: 110
                spacing: 4
                
                AILabel {
                    text: "Type"
                    variant: "small"
                    color: theme.secondaryTextColor
                }
                
                AIComboBox {
                    id: typeCombo
                    Layout.fillWidth: true
                    model: ["string", "int", "bool", "file", "directory"]
                    currentIndex: model.indexOf(control.paramType)
                    onCurrentTextChanged: {
                        control.paramType = currentText
                        control.parameterChanged()
                    }
                }
            }
            
            
            RowLayout {
                spacing: 8
                
                AICheckBox {
                    id: requiredCheck
                    text: "Required"
                    checked: control.paramRequired
                    onCheckedChanged: {
                        control.paramRequired = checked
                        control.parameterChanged()
                    }
                }
                
                AICloseButton {
                    onClicked: control.removeRequested()
                }
            }
        }
        
        
        ColumnLayout {
            Layout.fillWidth: true
            spacing: 4
            
            AILabel {
                text: "Default Value"
                variant: "small"
                color: theme.secondaryTextColor
            }
            
            AITextField {
                id: defaultField
                Layout.fillWidth: true
                placeholderText: "Optional default value"
                text: control.paramDefault
                onTextChanged: {
                    control.paramDefault = text
                    control.parameterChanged()
                }
            }
        }
        
        
        ColumnLayout {
            Layout.fillWidth: true
            spacing: 4
            
            AILabel {
                text: "Description"
                variant: "small"
                color: theme.secondaryTextColor
            }
            
            AITextField {
                id: descriptionField
                Layout.fillWidth: true
                placeholderText: "Help text for this parameter"
                text: control.paramDescription
                onTextChanged: {
                    control.paramDescription = text
                    control.parameterChanged()
                }
            }
        }
    }
}

