#!/bin/bash
# create standalone EXE installer for TaskForge on Windows using NSIS

set -e

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
PROJECT_ROOT="$(cd "$SCRIPT_DIR/.." && pwd)"
BUILD_DIR="$PROJECT_ROOT/build"
APP_NAME="TaskForge"
EXE_NAME="TaskForge"
VERSION="${1:-0.0.1}"

echo "Creating standalone EXE installer for TaskForge v$VERSION..."

cd "$BUILD_DIR"

# Try to find executable in build directory or bin subdirectory
if [ -f "$APP_NAME.exe" ]; then
    EXECUTABLE_PATH="$APP_NAME.exe"
elif [ -f "bin/Release/$APP_NAME.exe" ]; then
    EXECUTABLE_PATH="bin/Release/$APP_NAME.exe"
elif [ -f "Release/$APP_NAME.exe" ]; then
    EXECUTABLE_PATH="Release/$APP_NAME.exe"
else
    echo "Error: $APP_NAME.exe not found in build directory"
    exit 1
fi

# Check if NSIS is available
if ! command -v makensis >/dev/null 2>&1; then
    echo "Error: NSIS (makensis) not found. Install from https://nsis.sourceforge.io/"
    echo "Or install via chocolatey: choco install nsis"
    exit 1
fi

# remove existing EXE if it exists
if [ -f "$EXE_NAME-$VERSION-windows.exe" ]; then
    echo "Removing existing EXE file..."
    rm -f "$EXE_NAME-$VERSION-windows.exe"
fi

# create temporary directory for packaging
TEMP_DIR="$BUILD_DIR/exe_temp"
rm -rf "$TEMP_DIR"
mkdir -p "$TEMP_DIR"

# copy executable
cp "$EXECUTABLE_PATH" "$TEMP_DIR/"

# copy Qt DLLs and plugins
if [ -d "bin/Release" ]; then
    # Copy all DLLs from the Release directory
    find "bin/Release" -name "*.dll" -exec cp {} "$TEMP_DIR/" \;
    # Copy plugins
    if [ -d "bin/Release/platforms" ]; then
        mkdir -p "$TEMP_DIR/platforms"
        cp -r "bin/Release/platforms"/* "$TEMP_DIR/platforms/"
    fi
    if [ -d "bin/Release/imageformats" ]; then
        mkdir -p "$TEMP_DIR/imageformats"
        cp -r "bin/Release/imageformats"/* "$TEMP_DIR/imageformats/"
    fi
elif [ -d "Release" ]; then
    # Copy all DLLs from the Release directory
    find "Release" -name "*.dll" -exec cp {} "$TEMP_DIR/" \;
    # Copy plugins
    if [ -d "Release/platforms" ]; then
        mkdir -p "$TEMP_DIR/platforms"
        cp -r "Release/platforms"/* "$TEMP_DIR/platforms/"
    fi
    if [ -d "Release/imageformats" ]; then
        mkdir -p "$TEMP_DIR/imageformats"
        cp -r "Release/imageformats"/* "$TEMP_DIR/imageformats/"
    fi
fi

# Create NSIS script
cat > "$TEMP_DIR/TaskForge.nsi" << 'EOF'
!define APPNAME "TaskForge"
!define COMPANYNAME "Reddeer Tech"
!define DESCRIPTION "Cross-platform script manager application"
!define VERSIONMAJOR 0
!define VERSIONMINOR 0
!define VERSIONBUILD 71
!define HELPURL "https://github.com/reddeer-tech/TaskForge"
!define UPDATEURL "https://github.com/reddeer-tech/TaskForge/releases"
!define ABOUTURL "https://github.com/reddeer-tech/TaskForge"
!define INSTALLSIZE 50000

RequestExecutionLevel admin
InstallDir "$PROGRAMFILES\${APPNAME}"
Name "${APPNAME}"
outFile "TaskForge-0.0.71-windows.exe"

!include LogicLib.nsh

page directory
page instfiles

!macro VerifyUserIsAdmin
UserInfo::GetAccountType
pop $0
${If} $0 != "admin"
    messageBox mb_iconstop "Administrator rights required!"
    setErrorLevel 740
    quit
${EndIf}
!macroend

function .onInit
    setShellVarContext all
    !insertmacro VerifyUserIsAdmin
functionEnd

section "install"
    setOutPath $INSTDIR
    file /r "TaskForge.exe"
    file /r "*.dll"
    file /r "platforms"
    file /r "imageformats"
    
    writeUninstaller "$INSTDIR\uninstall.exe"
    
    createDirectory "$SMPROGRAMS\${APPNAME}"
    createShortCut "$SMPROGRAMS\${APPNAME}\${APPNAME}.lnk" "$INSTDIR\TaskForge.exe" "" "$INSTDIR\TaskForge.exe"
    createShortCut "$SMPROGRAMS\${APPNAME}\Uninstall.lnk" "$INSTDIR\uninstall.exe" "" "$INSTDIR\uninstall.exe"
    
    createShortCut "$DESKTOP\${APPNAME}.lnk" "$INSTDIR\TaskForge.exe" "" "$INSTDIR\TaskForge.exe"
    
    WriteRegStr HKLM "Software\Microsoft\Windows\CurrentVersion\Uninstall\${APPNAME}" "DisplayName" "${APPNAME}"
    WriteRegStr HKLM "Software\Microsoft\Windows\CurrentVersion\Uninstall\${APPNAME}" "UninstallString" "$\"$INSTDIR\uninstall.exe$\""
    WriteRegStr HKLM "Software\Microsoft\Windows\CurrentVersion\Uninstall\${APPNAME}" "InstallLocation" "$\"$INSTDIR$\""
    WriteRegStr HKLM "Software\Microsoft\Windows\CurrentVersion\Uninstall\${APPNAME}" "DisplayIcon" "$\"$INSTDIR\TaskForge.exe$\""
    WriteRegStr HKLM "Software\Microsoft\Windows\CurrentVersion\Uninstall\${APPNAME}" "Publisher" "${COMPANYNAME}"
    WriteRegStr HKLM "Software\Microsoft\Windows\CurrentVersion\Uninstall\${APPNAME}" "HelpLink" "${HELPURL}"
    WriteRegStr HKLM "Software\Microsoft\Windows\CurrentVersion\Uninstall\${APPNAME}" "URLUpdateInfo" "${UPDATEURL}"
    WriteRegStr HKLM "Software\Microsoft\Windows\CurrentVersion\Uninstall\${APPNAME}" "URLInfoAbout" "${ABOUTURL}"
    WriteRegStr HKLM "Software\Microsoft\Windows\CurrentVersion\Uninstall\${APPNAME}" "DisplayVersion" "${VERSIONMAJOR}.${VERSIONMINOR}.${VERSIONBUILD}"
    WriteRegDWORD HKLM "Software\Microsoft\Windows\CurrentVersion\Uninstall\${APPNAME}" "VersionMajor" ${VERSIONMAJOR}
    WriteRegDWORD HKLM "Software\Microsoft\Windows\CurrentVersion\Uninstall\${APPNAME}" "VersionMinor" ${VERSIONMINOR}
    WriteRegDWORD HKLM "Software\Microsoft\Windows\CurrentVersion\Uninstall\${APPNAME}" "NoModify" 1
    WriteRegDWORD HKLM "Software\Microsoft\Windows\CurrentVersion\Uninstall\${APPNAME}" "NoRepair" 1
    WriteRegDWORD HKLM "Software\Microsoft\Windows\CurrentVersion\Uninstall\${APPNAME}" "EstimatedSize" ${INSTALLSIZE}
sectionEnd

section "uninstall"
    delete "$INSTDIR\TaskForge.exe"
    delete "$INSTDIR\uninstall.exe"
    rmDir /r "$INSTDIR\platforms"
    rmDir /r "$INSTDIR\imageformats"
    delete "$INSTDIR\*.dll"
    rmDir "$INSTDIR"
    
    delete "$SMPROGRAMS\${APPNAME}\${APPNAME}.lnk"
    delete "$SMPROGRAMS\${APPNAME}\Uninstall.lnk"
    rmDir "$SMPROGRAMS\${APPNAME}"
    
    delete "$DESKTOP\${APPNAME}.lnk"
    
    DeleteRegKey HKLM "Software\Microsoft\Windows\CurrentVersion\Uninstall\${APPNAME}"
sectionEnd
EOF

# Update version in NSIS script
sed -i "s/0\.0\.71/$VERSION/g" "$TEMP_DIR/TaskForge.nsi"

# Run NSIS to create installer
echo "Running NSIS to create installer..."
cd "$TEMP_DIR"
makensis TaskForge.nsi

# Move the created EXE to build directory
if [ -f "TaskForge-$VERSION-windows.exe" ]; then
    mv "TaskForge-$VERSION-windows.exe" "$BUILD_DIR/"
    echo "✅ EXE installer created: $BUILD_DIR/TaskForge-$VERSION-windows.exe"
else
    echo "❌ Failed to create EXE installer"
    exit 1
fi

cd "$BUILD_DIR"

# cleanup
rm -rf "$TEMP_DIR"

echo "✅ Standalone EXE installer created successfully!"




