import TaskForge 1.0
import QtQuick 2.15
import QtQuick.Controls 2.15
import QtQuick.Layouts 1.15

AIComboBox {
    id: control
    
    
    property string selectedSectionId: ""
    property string selectedSectionName: ""
    
    onSelectedSectionNameChanged: {
        console.log("[SectionComboBox] selectedSectionName changed to:", selectedSectionName)
    }
    
    
    property var allSections: []
    property var filteredModel: []
    property string filterText: ""
    property bool updatingModel: false  
    
    editable: true
    isSearchable: true  
    
    
    property bool hasUserInteracted: false
    
    
    onActiveFocusChanged: {
        if (activeFocus && !popup.visible && !isSelectingItem) {
            
            if (!hasUserInteracted) {
                hasUserInteracted = true
                console.log("[SectionComboBox] First click detected, marking as interacted")
            }
            console.log("[SectionComboBox] Gained focus, opening popup immediately")
            Qt.callLater(function() {
                if (activeFocus && !popup.visible && !isSelectingItem) {
                    popup.open()
                }
            })
        }
    }
    
    
    Connections {
        target: contentItem.item
        ignoreUnknownSignals: true
        function onActiveFocusChanged() {
            if (contentItem.item && contentItem.item.activeFocus && !popup.visible && !isSelectingItem) {
                console.log("[SectionComboBox] TextInput gained focus, opening popup")
                hasUserInteracted = true
                Qt.callLater(function() {
                    if (contentItem.item && contentItem.item.activeFocus && !popup.visible && !isSelectingItem) {
                        popup.open()
                    }
                })
            }
        }
    }
    
    
    MouseArea {
        anchors.fill: parent
        z: -1  
        acceptedButtons: Qt.LeftButton
        onClicked: {
            console.log("[SectionComboBox] MouseArea clicked, opening popup, popup.visible:", popup.visible, "activeFocus:", activeFocus)
            hasUserInteracted = true  
            forceActiveFocus()  
            Qt.callLater(function() {
                
                if (!popup.visible) {
                    console.log("[SectionComboBox] Opening popup from MouseArea click")
                    popup.open()
                } else {
                    
                    console.log("[SectionComboBox] Popup already visible, closing and reopening")
                    popup.close()
                    Qt.callLater(function() {
                        popup.open()
                    })
                }
            })
        }
    }
    
    
    popup.onOpened: {
        console.log("[SectionComboBox] Popup opened, selectedSectionName:", selectedSectionName, "hasUserInteracted:", hasUserInteracted, "isSelectingItem:", isSelectingItem, "editText:", editText, "filterText:", filterText)
        
        
        if (isSelectingItem) {
            console.log("[SectionComboBox] Selection in progress, preserving editText:", editText)
            return  
        }
        
        updatingModel = true
        
        
        
        
        if (isSelectingItem) {
            
            console.log("[SectionComboBox] Selection in progress, preserving editText:", editText)
        } else if (editText === selectedSectionName || editText.trim() === "") {
            
            filterText = ""
            
            if (editText === selectedSectionName) {
                
                console.log("[SectionComboBox] Initial click, showing all sections, preserving selectedSectionName in editText")
            } else {
                editText = ""
            }
        } else {
            
            filterText = editText
            console.log("[SectionComboBox] User was typing, preserving filter:", filterText)
        }
        
        
        currentIndex = -1
        
        console.log("[SectionComboBox] Popup opened with filterText:", filterText, "currentIndex:", currentIndex, "editText:", editText)
        updatingModel = false
        updateFilteredModel()
        console.log("[SectionComboBox] Updated model, sections count:", filteredModel.length)
        
        
        if (hasUserInteracted) {
            Qt.callLater(function() {
                if (contentItem.item && popup.visible && !isSelectingItem) {
                    console.log("[SectionComboBox] Focusing text input")
                    contentItem.item.forceActiveFocus()
                    
                    if (contentItem.item.userText !== undefined) {
                        contentItem.item.userText = ""
                    }
                }
            })
        }
    }
    
    
    property bool isSelectingItem: false
    
    
    popup.onClosed: {
        console.log("[SectionComboBox] Popup closed, editText:", editText, "filterText:", filterText, "isSelectingItem:", isSelectingItem, "activeFocus:", activeFocus, "selectedSectionId:", selectedSectionId, "selectedSectionName:", selectedSectionName)
        
        
        if (isSelectingItem) {
            console.log("[SectionComboBox] Item was selected, closing popup permanently, selectedSectionId:", selectedSectionId, "selectedSectionName:", selectedSectionName)
            updatingModel = true
            filterText = ""
            editText = selectedSectionName || ""
            updatingModel = false
            
            Qt.callLater(function() {
                console.log("[SectionComboBox] Resetting isSelectingItem to false")
                isSelectingItem = false
                console.log("[SectionComboBox] After resetting isSelectingItem - selectedSectionName:", selectedSectionName, "editText:", editText)
            })
            return
        }
        
        
        
        
        
        
        
        
        if (!activeFocus) {
            console.log("[SectionComboBox] Field lost focus, restoring section:", selectedSectionName, "and removing focus")
            updatingModel = true
            filterText = ""
            editText = selectedSectionName || ""
            updatingModel = false
            
            
            Qt.callLater(function() {
                if (contentItem.item) {
                    contentItem.item.focus = false
                }
                
                if (!activeFocus) {
                    focus = false
                }
            })
        } else {
            
            console.log("[SectionComboBox] Field still focused but popup closed (not actively typing)")
        }
    }
    
    
    function createNewSection(sectionName) {
        if (typeof SectionService !== 'undefined' && sectionName !== "") {
            var newSectionId = SectionService.createSection(sectionName)
            if (newSectionId !== "") {
                updatingModel = true
                filterText = ""
                
                
                reloadSections()
                
                selectedSectionId = newSectionId
                selectedSectionName = sectionName
                
                
                var foundIndex = -1
                for (var i = 0; i < allSections.length; i++) {
                    if (allSections[i]._id === newSectionId) {
                        foundIndex = i
                        break
                    }
                }
                if (foundIndex >= 0) {
                    currentIndex = foundIndex
                    editText = sectionName
                }
                
                updatingModel = false
                console.log("[SectionComboBox] Created and selected section:", sectionName)
            }
        }
    }
    
    
    Component.onCompleted: {
        console.log("[SectionComboBox] Component.onCompleted, reloading sections")
        reloadSections()
        
        hasUserInteracted = false
    }
    
    
    property bool isSettingProgrammatically: false
    
    
    onSelectedSectionIdChanged: {
        console.log("[SectionComboBox] selectedSectionId changed to:", selectedSectionId, "isSettingProgrammatically:", isSettingProgrammatically)
        if (selectedSectionId !== "" && isSettingProgrammatically) {
            
            hasUserInteracted = false
            isSelectingItem = false
            isSettingProgrammatically = false  
        }
    }
    
    
    function reloadSections() {
        if (typeof SectionService !== 'undefined') {
            allSections = SectionService.getAllSections()
            updateFilteredModel()
        }
    }
    
    
    function updateFilteredModel() {
        if (updatingModel) {
            console.log("[SectionComboBox] updateFilteredModel: updatingModel=true, skipping")
            return  
        }
        
        console.log("[SectionComboBox] updateFilteredModel: filterText =", filterText, "allSections.length =", allSections.length)
        updatingModel = true  
        
        var filtered = []
        var trimmedFilter = filterText.trim()
        var lowerFilter = trimmedFilter.toLowerCase()
        
        
        if (lowerFilter === "") {
            filtered = allSections.slice()  
            console.log("[SectionComboBox] No filter, showing all", filtered.length, "sections")
        } else {
            
            for (var i = 0; i < allSections.length; i++) {
                var section = allSections[i]
                var sectionName = section.name || ""
                
                if (sectionName.indexOf("+ Create new") >= 0) {
                    continue
                }
                if (sectionName.toLowerCase().indexOf(lowerFilter) >= 0) {
                    filtered.push(section)
                }
            }
            
            console.log("[SectionComboBox] Filtered to", filtered.length, "sections matching:", trimmedFilter)
            
            
            
            var hasExactMatch = false
            for (var j = 0; j < filtered.length; j++) {
                if (filtered[j].name.toLowerCase() === lowerFilter) {
                    hasExactMatch = true
                    break
                }
            }
            
            if (!hasExactMatch && trimmedFilter !== "" && trimmedFilter.indexOf("+ Create new") < 0) {
                filtered.push({
                    _id: "__create_new__",
                    name: "+ Create new \"" + trimmedFilter + "\""
                })
                console.log("[SectionComboBox] No exact match, added 'Create new' option")
            }
        }
        
        filteredModel = filtered
        
        
        
        
        model = filtered
        
        
        
        
        if (!isSelectingItem) {
            currentIndex = -1  
        }
        
        
        
        console.log("[SectionComboBox] Updated model with", filtered.length, "items, currentIndex:", currentIndex)
        
        
        if (selectedSectionId !== "" && filterText === "") {
            var foundSection = allSections.find(function(s) {
                var sectionId = s._id || ""
                if (typeof sectionId === 'string') {
                    sectionId = sectionId.replace(/[{}]/g, '')
                }
                var compareId = selectedSectionId || ""
                if (typeof compareId === 'string') {
                    compareId = compareId.replace(/[{}]/g, '')
                }
                return sectionId === compareId
            })
            if (foundSection) {
                selectedSectionName = foundSection.name
                
                if (editText !== selectedSectionName && !isSelectingItem) {
                    console.log("[SectionComboBox] Syncing editText to selectedSectionName:", selectedSectionName)
                    editText = selectedSectionName
                }
            }
        }
        
        updatingModel = false  
    }
    
    
    onEditTextChanged: {
        console.log("[SectionComboBox] onEditTextChanged: editText =", editText, "activeFocus:", activeFocus, "popup.visible:", popup.visible, "updatingModel:", updatingModel, "isSelectingItem:", isSelectingItem, "currentIndex:", currentIndex, "selectedSectionName:", selectedSectionName)
        
        
        if (isSelectingItem && updatingModel && selectedSectionName !== "" && editText !== selectedSectionName) {
            console.log("[SectionComboBox] CRITICAL: ComboBox reset editText during selection from", selectedSectionName, "to", editText, "! Fixing immediately...")
            
            editText = selectedSectionName
            console.log("[SectionComboBox] Fixed editText back to:", editText, "updatingModel remains:", updatingModel)
            return  
        }
        
        
        
        var shouldUpdateModel = !updatingModel
        
        if (!shouldUpdateModel) {
            console.log("[SectionComboBox] onEditTextChanged: updatingModel=true, skipping model update but checking popup")
        }
        
        
        if (editText !== "" && isSelectingItem && !updatingModel) {
            console.log("[SectionComboBox] User started typing, resetting isSelectingItem")
            isSelectingItem = false
        }
        
        
        if (editText !== "" && !hasUserInteracted && !updatingModel) {
            console.log("[SectionComboBox] User started typing, marking as interacted")
            hasUserInteracted = true
        }
        
        
        if (shouldUpdateModel) {
            filterText = editText
            updateFilteredModel()
        }
        
        
        
        var trimmedEditText = editText.trim()
        var hasAnyFocus = activeFocus || (contentItem.item && contentItem.item.activeFocus)
        
        if (trimmedEditText !== "" && !isSelectingItem && hasAnyFocus && !popup.visible) {
            console.log("[SectionComboBox] Typing detected - editText:", editText, "trimmed:", trimmedEditText, "activeFocus:", activeFocus, "contentItemFocus:", (contentItem.item ? contentItem.item.activeFocus : false), "hasAnyFocus:", hasAnyFocus, "popup.visible:", popup.visible, "isSelectingItem:", isSelectingItem)
            console.log("[SectionComboBox] Scheduling popup open")
            
            
            Qt.callLater(function() {
                
                var stillTyping = editText.trim() !== "" && !isSelectingItem
                var stillFocused = activeFocus || (contentItem.item && contentItem.item.activeFocus)
                
                if (stillTyping && stillFocused && !popup.visible) {
                    console.log("[SectionComboBox] Opening popup now!")
                    popup.open()
                    console.log("[SectionComboBox] Popup.open() called, popup.visible:", popup.visible)
                } else {
                    console.log("[SectionComboBox] Popup open cancelled - editText:", editText, "trimmed:", editText.trim(), "popup.visible:", popup.visible, "isSelectingItem:", isSelectingItem, "stillTyping:", stillTyping, "stillFocused:", stillFocused)
                }
            })
        } else if (popup.visible) {
            console.log("[SectionComboBox] Popup already visible")
        } else if (trimmedEditText === "") {
            
        } else {
            console.log("[SectionComboBox] NOT opening - hasAnyFocus:", hasAnyFocus, "popup.visible:", popup.visible, "isSelectingItem:", isSelectingItem)
        }
    }
    
    
    onActivated: {
        console.log("[SectionComboBox] onActivated: currentIndex =", currentIndex, "highlightedIndex =", highlightedIndex, "filteredModel.length =", filteredModel.length, "editText:", editText)
        
        var selectedSection = null
        var selectedIndex = -1
        
        
        if (currentIndex >= 0 && currentIndex < filteredModel.length) {
            selectedIndex = currentIndex
            selectedSection = filteredModel[selectedIndex]
            console.log("[SectionComboBox] Using currentIndex:", selectedIndex)
        } else if (highlightedIndex >= 0 && highlightedIndex < filteredModel.length) {
            
            selectedIndex = highlightedIndex
            selectedSection = filteredModel[selectedIndex]
            console.log("[SectionComboBox] Using highlightedIndex:", selectedIndex)
        } else {
            
            
            var searchText = editText.trim().toLowerCase()
            console.log("[SectionComboBox] Indices invalid, searching by text:", searchText)
            for (var i = 0; i < filteredModel.length; i++) {
                var section = filteredModel[i]
                var sectionName = (section.name || "").toLowerCase()
                
                if (sectionName === searchText || sectionName.indexOf(searchText) >= 0) {
                    selectedIndex = i
                    selectedSection = section
                    console.log("[SectionComboBox] Found section by text match at index:", selectedIndex, "name:", section.name)
                    break
                }
            }
        }
        
        if (selectedSection) {
            console.log("[SectionComboBox] Selected section:", selectedSection.name, "ID:", selectedSection._id)
            
            
            if (selectedSection._id === "__create_new__") {
                
                var createNewText = selectedSection.name
                var newSectionName = filterText.trim()
                
                
                if (newSectionName === "" || newSectionName.indexOf("+ Create new") >= 0) {
                    
                    var match = createNewText.match(/"([^"]+)"/)
                    if (match && match.length > 1) {
                        newSectionName = match[1].trim()
                    }
                }
                
                createNewSection(newSectionName)
                isSelectingItem = true  // Set flag AFTER creating section
            } else {
                console.log("[SectionComboBox] Selecting existing section:", selectedSection.name)
                isSelectingItem = true  // Set flag BEFORE updating to prevent popup from reopening
                updatingModel = true
                
                selectedSectionId = selectedSection._id
                selectedSectionName = selectedSection.name
                
                filterText = ""
                
                var sectionIndexInAll = -1
                for (var k = 0; k < allSections.length; k++) {
                    var sectionId = allSections[k]._id || ""
                    if (typeof sectionId === 'string') {
                        sectionId = sectionId.replace(/[{}]/g, '')
                    }
                    var compareId = selectedSection._id || ""
                    if (typeof compareId === 'string') {
                        compareId = compareId.replace(/[{}]/g, '')
                    }
                    if (sectionId === compareId) {
                        sectionIndexInAll = k
                        break
                    }
                }
                
                var filtered = allSections.slice()  // Copy array
                filteredModel = filtered
                
                console.log("[SectionComboBox] Building filtered model with", filtered.length, "sections")
                console.log("[SectionComboBox] Selected section ID:", selectedSection._id, "name:", selectedSection.name)
                console.log("[SectionComboBox] All sections:", allSections.map(function(s) { return s.name + " (" + s._id + ")" }))
                
                var finalIndex = -1
                if (sectionIndexInAll >= 0) {
                    for (var n = 0; n < filtered.length; n++) {
                        var modelSectionId = filtered[n]._id || ""
                        if (typeof modelSectionId === 'string') {
                            modelSectionId = modelSectionId.replace(/[{}]/g, '')
                        }
                        var compareId2 = selectedSection._id || ""
                        if (typeof compareId2 === 'string') {
                            compareId2 = compareId2.replace(/[{}]/g, '')
                        }
                        console.log("[SectionComboBox] Comparing filtered[" + n + "] =", filtered[n].name, "ID:", modelSectionId, "with selected ID:", compareId2)
                        if (modelSectionId === compareId2) {
                            finalIndex = n
                            console.log("[SectionComboBox] Found match at index", finalIndex)
                            break
                        }
                    }
                }
                
                console.log("[SectionComboBox] Final index for selected section:", finalIndex, "sectionIndexInAll:", sectionIndexInAll)
                
                var needsModelUpdate = (filteredModel.length !== filtered.length)
                console.log("[SectionComboBox] Model update needed:", needsModelUpdate, "current filteredModel.length:", filteredModel.length, "new filtered.length:", filtered.length)
                
                if (finalIndex >= 0) {
                    console.log("[SectionComboBox] Setting currentIndex to", finalIndex)
                    console.log("[SectionComboBox] Current editText before setting currentIndex:", editText)
                    currentIndex = finalIndex
                    console.log("[SectionComboBox] Set currentIndex to", currentIndex, "for section:", selectedSection.name)
                    console.log("[SectionComboBox] editText after setting currentIndex:", editText)
                } else {
                    currentIndex = -1
                    console.log("[SectionComboBox] Warning: Could not find section in filtered model")
                }
                
                if (needsModelUpdate) {
                    console.log("[SectionComboBox] Updating model to filtered, model length:", filtered.length)
                    updatingModel = true
                    model = filtered
                    updatingModel = false
                    console.log("[SectionComboBox] Model updated, currentIndex:", currentIndex, "editText:", editText)
                } else {
                    console.log("[SectionComboBox] Skipping model update - model already correct")
                }
                
                console.log("[SectionComboBox] Scheduling editText update in Qt.callLater")
                Qt.callLater(function() {
                    console.log("[SectionComboBox] Qt.callLater callback - BEFORE setting editText, current editText:", editText, "selectedSectionName:", selectedSectionName, "currentIndex:", currentIndex)
                    updatingModel = true
                    editText = selectedSection.name
                    updatingModel = false
                    console.log("[SectionComboBox] Selection complete, selectedSectionId:", selectedSectionId, "selectedSectionName:", selectedSectionName, "editText:", editText, "currentIndex:", currentIndex)
                    
                    Qt.callLater(function() {
                        console.log("[SectionComboBox] Second Qt.callLater - editText:", editText, "selectedSectionName:", selectedSectionName)
                        if (editText !== selectedSectionName) {
                            console.log("[SectionComboBox] Fixing editText mismatch - was:", editText, "should be:", selectedSectionName)
                            updatingModel = true
                            editText = selectedSectionName
                            updatingModel = false
                        }
                        console.log("[SectionComboBox] Final state - selectedSectionName:", selectedSectionName, "editText:", editText, "currentIndex:", currentIndex)
                    })
                })
            }
            
            Qt.callLater(function() {
                popup.close()
                Qt.callLater(function() {
                    if (editText !== selectedSectionName) {
                        console.log("[SectionComboBox] Ensuring editText is correct after popup close - was:", editText, "should be:", selectedSectionName)
                        updatingModel = true
                        editText = selectedSectionName
                        updatingModel = false
                    }
                    console.log("[SectionComboBox] Resetting isSelectingItem to false in onActivated")
                    isSelectingItem = false
                    console.log("[SectionComboBox] After popup close - selectedSectionName:", selectedSectionName, "editText:", editText, "isSelectingItem:", isSelectingItem)
                })
            })
        } else {
            console.log("[SectionComboBox] onActivated: Could not find selected section - currentIndex:", currentIndex, "highlightedIndex:", highlightedIndex, "filteredModel.length:", filteredModel.length, "editText:", editText)
        }
    }
    
    Connections {
        target: contentItem.item
        ignoreUnknownSignals: true
        function onReturnPressed() {
            console.log("[SectionComboBox] Enter key detected, filterText:", filterText, "filteredModel.length:", filteredModel.length)
            var trimmedText = filterText.trim()
            
            if (trimmedText === "" || trimmedText.indexOf("+ Create new") >= 0) {
                return  // Invalid text
            }
            
            var hasCreateNew = filteredModel.some(function(item) {
                return item._id === "__create_new__"
            })
            
            if (hasCreateNew) {
                console.log("[SectionComboBox] Enter pressed, creating section:", trimmedText)
                createNewSection(trimmedText)
                isSelectingItem = true  // Prevent reopening
                popup.close()
            } else if (filteredModel.length === 1) {
                var section = filteredModel[0]
                console.log("[SectionComboBox] Enter pressed, selecting existing section:", section.name, "ID:", section._id)
                isSelectingItem = true
                selectedSectionId = section._id
                selectedSectionName = section.name
                updatingModel = true
                filterText = ""
                editText = section.name
                updatingModel = false
                updateFilteredModel()
                popup.close()
            }
        }
    }
    
    function setSelectedSectionId(sectionId) {
        console.log("[SectionComboBox] setSelectedSectionId called with:", sectionId)
        isSettingProgrammatically = true  // Mark that this is a programmatic set
        var targetId = sectionId || ""
        
        if (targetId && typeof targetId === 'string') {
            targetId = targetId.replace(/[{}]/g, '')
        }
        
        if (targetId === "") {
            if (typeof SectionService !== 'undefined') {
                targetId = SectionService.getDefaultSectionId()
            } else {
                targetId = "00000000-0000-0000-0000-000000000000"
            }
        }
        
        reloadSections()
        
        Qt.callLater(function() {
            updatingModel = true
            
            if (allSections.length === 0) {
                reloadSections()
            }
            
            var foundSection = null
            
            foundSection = allSections.find(function(s) {
                var sectionId = s._id || ""
                if (typeof sectionId === 'string') {
                    sectionId = sectionId.replace(/[{}]/g, '')
                }
                return sectionId === targetId
            })
            
            if (!foundSection) {
                foundSection = allSections.find(function(s) {
                    var sectionId = s._id || ""
                    return sectionId === targetId || sectionId === "{" + targetId + "}" || sectionId.replace(/[{}]/g, '') === targetId
                })
            }
            
            if (foundSection) {
                var actualId = foundSection._id || targetId
                selectedSectionId = actualId.replace(/[{}]/g, '')  // Store without braces
                selectedSectionName = foundSection.name
                console.log("[SectionComboBox] Set section:", selectedSectionName, "ID:", selectedSectionId)
                
                for (var i = 0; i < allSections.length; i++) {
                    var compareId = allSections[i]._id || ""
                    if (typeof compareId === 'string') {
                        compareId = compareId.replace(/[{}]/g, '')
                    }
                    if (compareId === selectedSectionId) {
                        currentIndex = i
                        break
                    }
                }
                
                filterText = ""
                editText = foundSection.name  // Set editText explicitly
                updatingModel = false
                isSettingProgrammatically = false
                console.log("[SectionComboBox] setSelectedSectionId complete, selectedSectionId:", selectedSectionId, "selectedSectionName:", selectedSectionName)
            } else {
                console.log("[SectionComboBox] Section not found with ID:", targetId, "allSections.length:", allSections.length, "available IDs:", allSections.map(function(s) { return s._id }))
                var defaultId = (typeof SectionService !== 'undefined' ? SectionService.getDefaultSectionId() : "00000000-0000-0000-0000-000000000000")
                if (defaultId && typeof defaultId === 'string') {
                    defaultId = defaultId.replace(/[{}]/g, '')
                }
                
                var defaultSection = allSections.find(function(s) {
                    var sectionId = s._id || ""
                    if (typeof sectionId === 'string') {
                        sectionId = sectionId.replace(/[{}]/g, '')
                    }
                    return sectionId === defaultId
                })
                
                if (defaultSection) {
                    selectedSectionId = defaultId
                    selectedSectionName = defaultSection.name
                    filterText = ""
                    editText = defaultSection.name
                    updatingModel = false
                    isSettingProgrammatically = false
                    console.log("[SectionComboBox] Falling back to Default section:", selectedSectionName)
                } else {
                    selectedSectionId = defaultId
                    selectedSectionName = "Default"
                    filterText = ""
                    editText = "Default"
                    updatingModel = false
                    isSettingProgrammatically = false
                    console.log("[SectionComboBox] Using hardcoded Default fallback")
                }
            }
        })
    }
    
    textRole: "name"
    valueRole: "_id"
    
    displayText: {
        var result = ""
        if (selectedSectionName !== "") {
            result = selectedSectionName
        } else if (editText !== "") {
            result = editText
        } else {
            result = "Default"
        }
        return result
    }
}

