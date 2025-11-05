import QtQuick 2.15

QtObject {
    id: theme
    
    
    property color backgroundColor: "#ffffff"
    property color cardBackground: "#ffffff"
    property color textColor: "#000000"
    property color secondaryTextColor: "#666666"
    property color labelColor: "#495057"
    property color borderColor: "#e1e5e9"
    property color fieldBackground: "#f8f9fa"
    property color fieldBorder: "#dee2e6"
    property color editableFieldBackground: "#ffffff"
    property color editableFieldBorder: "#007acc"
    property color primaryColor: "#007acc"
    property color primaryHover: "#0056b3"
    property color accentColor: "#FF9800"
    property color successColor: "#4CAF50"
    property color errorColor: "#F44336"
    property color warningColor: "#FF9800"
    
    
    property color buttonPrimaryBackground: "#007acc"
    property color buttonPrimaryText: "#ffffff"
    property color buttonPrimaryBorder: "#005a9e"
    property color buttonSecondaryBackground: "#f8f9fa"
    property color buttonSecondaryText: "#495057"
    property color buttonSecondaryBorder: "#dee2e6"
    
    
    property int spacingXs: 4
    property int spacingSm: 8
    property int spacingMd: 16
    property int spacingLg: 24
    property int spacingXl: 32
    
    
    property int radiusSm: 4
    property int radiusMd: 8
    property int radiusLg: 12
    
    
    property int fontSizeXs: 10
    property int fontSizeSm: 12
    property int fontSizeMd: 14
    property int fontSizeLg: 16
    property int fontSizeXl: 20
    property int fontSizeXxl: 24
    
    property string fontFamily: "SF Pro Display, -apple-system, BlinkMacSystemFont, 'Segoe UI', Roboto, sans-serif"
    property string fontFamilyMono: "SF Mono, Monaco, 'Courier New', monospace"
}