import TaskForge 1.0
import QtQuick 2.15
import QtQuick.Controls 2.15

ComboBox {
    id: control
    
    
    property var theme: (typeof ThemeManager !== 'undefined' && ThemeManager.currentTheme) ? ThemeManager.currentTheme : {
        editableFieldBackground: "#ffffff",
        editableFieldBorder: "#cccccc",
        textColor: "#000000",
        fieldBackground: "#f5f5f5",
        cardBackground: "#ffffff"
    }
    property color backgroundColor: theme.editableFieldBackground || "#ffffff"
    property color borderColor: theme.editableFieldBorder || "#cccccc"
    property color textColor: theme.textColor || "#000000"
    property color arrowColor: theme.textColor || "#000000"
    property color hoverBackgroundColor: theme.fieldBackground || "#f5f5f5"
    property color popupBackgroundColor: theme.cardBackground || "#ffffff"
    property color highlightColor: "#007acc"
    
    
    property int borderWidth: 1
    property int borderRadius: 4
    property bool isSearchable: false  
    
    
    displayText: {
        if (currentIndex >= 0 && currentIndex < count) {
            if (textRole) {
                var item = model[currentIndex]
                if (typeof item === 'object' && item !== null) {
                    return item[textRole] || ""
                }
            }
            return currentText
        }
        return ""
    }
    
    implicitHeight: 28
    topPadding: 6
    bottomPadding: 6
    leftPadding: 12
    rightPadding: 12
    
    background: Rectangle {
        color: control.hovered ? hoverBackgroundColor : backgroundColor
        border.color: control.activeFocus ? highlightColor : borderColor
        border.width: control.activeFocus ? 2 : borderWidth
        radius: borderRadius
    }
    
    contentItem: Loader {
        sourceComponent: (control.editable && control.isSearchable) ? editableComponent : staticComponent
    }
    
    
    Component {
        id: staticComponent
        Text {
            text: control.displayText
            color: textColor
            font.pixelSize: 12
            horizontalAlignment: Text.AlignLeft
            verticalAlignment: Text.AlignVCenter
            elide: Text.ElideRight
        }
    }
    
    
    Component {
        id: editableComponent
        TextInput {
            id: textInputItem
            text: control.editText
            color: textColor
            font.pixelSize: 12
            horizontalAlignment: Text.AlignLeft
            verticalAlignment: Text.AlignVCenter
            selectByMouse: true
            clip: true
            
            
            property string userText: ""
            
            
            
            MouseArea {
                anchors.fill: parent
                acceptedButtons: Qt.LeftButton
                onClicked: {
                    if (control.isSearchable) {
                        textInputItem.forceActiveFocus()
                        Qt.callLater(function() {
                            
                            if (!control.popup.visible) {
                                control.popup.open()
                            } else {
                                
                                control.popup.close()
                                Qt.callLater(function() {
                                    control.popup.open()
                                })
                            }
                        })
                    }
                }
            }
            
            onTextChanged: {
                if (activeFocus && text !== userText) {
                    
                    userText = text
                    control.editText = text
                }
            }
            
            
            Keys.onReturnPressed: {
                console.log("[SectionComboBox] Enter pressed, editText:", control.editText)
                
                if (control.isSearchable) {
                    
                    
                }
            }
            
            Keys.onEnterPressed: Keys.onReturnPressed
            
            
            Connections {
                target: control
                function onEditTextChanged() {
                    if (!textInputItem.activeFocus) {
                        textInputItem.userText = control.editText
                        textInputItem.text = control.editText
                    } else {
                        if (textInputItem.text !== control.editText) {
                            textInputItem.userText = control.editText
                            textInputItem.text = control.editText
                        }
                    }
                }
            }
        }
    }
    
    
    indicator: Rectangle {
        x: control.width - width - 8
        y: control.topPadding + (control.availableHeight - height) / 2
        width: 20
        height: 20
        color: "transparent"
        
        
        Canvas {
            anchors.fill: parent
            onPaint: {
                var ctx = getContext("2d")
                ctx.reset()
                ctx.strokeStyle = control.arrowColor
                ctx.lineWidth = 2
                ctx.lineCap = "round"
                ctx.lineJoin = "round"
                
                
                var centerX = width / 2
                var centerY = height / 2
                var arrowSize = 4
                
                ctx.beginPath()
                ctx.moveTo(centerX - arrowSize, centerY - arrowSize / 2)
                ctx.lineTo(centerX, centerY + arrowSize / 2)
                ctx.lineTo(centerX + arrowSize, centerY - arrowSize / 2)
                ctx.stroke()
            }
        }
    }
    
    
    popup: Popup {
        y: control.height
        width: control.width
        height: Math.min(contentItem.implicitHeight, 300)  
        padding: 1
        
        contentItem: ListView {
            clip: true
            implicitHeight: contentHeight
            model: control.popup.visible ? control.delegateModel : null
            currentIndex: control.highlightedIndex
            
            ScrollIndicator.vertical: ScrollIndicator { }
        }
        
        background: Rectangle {
            color: popupBackgroundColor
            border.color: borderColor
            border.width: 1
            radius: borderRadius
        }
    }
    
    
    delegate: ItemDelegate {
        width: control.width
        height: 40
        topPadding: 8
        bottomPadding: 8
        leftPadding: 12
        rightPadding: 12
        
        contentItem: Text {
            text: {
                
                if (control.textRole) {
                    
                    if (typeof modelData === 'object' && modelData !== null) {
                        
                        return modelData[control.textRole] || ""
                    } else if (typeof model !== 'undefined') {
                        
                        return model[control.textRole] || ""
                    }
                }
                
                return typeof modelData === 'string' ? modelData : (modelData ? modelData.toString() : "")
            }
            color: textColor
            font.pixelSize: 12
            elide: Text.ElideRight
            verticalAlignment: Text.AlignVCenter
        }
        highlighted: control.highlightedIndex === index
        background: Rectangle {
            color: highlighted ? highlightColor : (parent.hovered ? hoverBackgroundColor : "transparent")
            opacity: highlighted ? 0.15 : (parent.hovered ? 0.8 : 1.0)
        }
    }
}

