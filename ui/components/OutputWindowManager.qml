import QtQuick 2.15

QtObject {
    id: outputWindowManager
    
    property var windows: ({})  
    property var component: null
    
    Component.onCompleted: {
        
        component = Qt.createComponent("ScriptOutputWindow.qml")
        if (component.status === Component.Error) {
            console.error("Error loading ScriptOutputWindow:", component.errorString())
        }
    }
    
    function createWindow(scriptPath, scriptAlias, executedCommand, shouldShow) {
        console.log("createWindow called for:", scriptPath, scriptAlias, executedCommand, "shouldShow:", shouldShow)
        
        
        if (shouldShow === undefined) {
            shouldShow = true
        }
        
        if (windows[scriptPath]) {
            
            console.log("Window exists, loading logs from orchestrator")
            if (typeof scriptOrchestrator !== 'undefined') {
                var logs = scriptOrchestrator.getLogs(scriptPath)
                
                
                console.log("Loaded", logs ? logs.length : 0, "log lines from orchestrator")
                var terminal = getTerminalWidget(scriptPath)
                if (terminal && terminal.loadLogsFromHistory) {
                    terminal.loadLogsFromHistory(logs || [])
                    console.log("Loaded logs into terminal display")
                }
            }
            
            if (executedCommand !== undefined) {
                windows[scriptPath].executedCommand = executedCommand
            }
            
            if (shouldShow) {
            windows[scriptPath].show()
            windows[scriptPath].raise()
            windows[scriptPath].requestActivate()
            }
        } else {
            
            console.log("Creating new window (shouldShow:", shouldShow, ")")
            if (!component) {
                console.error("Component not loaded")
                return
            }
            
            if (component.status === Component.Ready) {
                
                var useTerminalMode = true
                console.log("Creating window with terminal mode:", useTerminalMode)
                
                var windowProps = {
                    scriptPath: scriptPath,
                    scriptAlias: scriptAlias,
                    tfUtilsRef: typeof tfUtils !== 'undefined' ? tfUtils : null,
                    useTerminal: useTerminalMode
                }
                
                if (executedCommand !== undefined) {
                    windowProps.executedCommand = executedCommand
                }
                
                var window = component.createObject(null, windowProps)
                
                if (window === null) {
                    console.error("Error creating window")
                    return
                }
                
                windows[scriptPath] = window
                
                
                
                
                if (shouldShow) {
                window.show()
                } else {
                    console.log("Window created but hidden (autoOpenOutput is false)")
                }
                
                
                window.windowClosed.connect(function() {
                    console.log("Window closed for:", scriptPath)
                    
                })
            } else {
                console.error("Component not ready:", component.status)
                if (component.status === Component.Error) {
                    console.error("Component error:", component.errorString())
                }
            }
        }
    }
    
    function getWindow(scriptPath) {
        return windows[scriptPath] || null
    }
    
    function getTerminalWidget(scriptPath) {
        
        var window = windows[scriptPath]
        if (!window) return null
        
        
        
        try {
            
            if (window.terminalWidget) {
                return window.terminalWidget
            }
            
            
            return null
        } catch (e) {
            console.error("Error accessing terminal widget:", e)
            return null
        }
    }
    
    function showWindow(scriptPath, scriptAlias, executedCommand) {
        console.log("[OutputWindowManager] showWindow called for:", scriptPath, scriptAlias, executedCommand)
        
        if (!scriptPath) {
            console.error("[OutputWindowManager] showWindow: scriptPath is empty!")
            return
        }
        
        
        if (windows[scriptPath]) {
            var window = windows[scriptPath]
            
            if (window && typeof window.show === 'function') {
                console.log("[OutputWindowManager] Window exists and is valid, showing it")
                if (executedCommand !== undefined) {
                    window.executedCommand = executedCommand
                }
                try {
                    window.show()
                    window.raise()
                    window.requestActivate()
                    return
                } catch (e) {
                    console.error("[OutputWindowManager] Error showing window:", e)
                    
                    delete windows[scriptPath]
                }
            } else {
                
                console.log("[OutputWindowManager] Window reference invalid, removing it")
                delete windows[scriptPath]
            }
        }
        
        
        console.log("[OutputWindowManager] Window doesn't exist or was invalid, creating it...")
        if (!scriptAlias) {
            console.warn("[OutputWindowManager] No scriptAlias provided, using scriptPath as alias")
            scriptAlias = scriptPath.split('/').pop() || "Script"
        }
        createWindow(scriptPath, scriptAlias, executedCommand)
    }
    
    function appendOutput(scriptPath, text, type) {
        if (windows[scriptPath]) {
            windows[scriptPath].appendOutput(text, type)
        }
    }
    
    function setProcessMasterFd(scriptPath, masterFd) {
        if (windows[scriptPath]) {
            windows[scriptPath].setProcessMasterFd(masterFd)
        }
    }
    
    function setRunningState(scriptPath, running) {
        if (windows[scriptPath]) {
            windows[scriptPath].setRunningState(running)
        }
    }
    
    function destroyWindow(scriptPath) {
        if (windows[scriptPath]) {
            windows[scriptPath].destroy()
            delete windows[scriptPath]
        }
    }
}


