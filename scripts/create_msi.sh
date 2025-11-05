#!/bin/bash
# create Windows MSI installer for TaskForge

set -e

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
PROJECT_ROOT="$(cd "$SCRIPT_DIR/.." && pwd)"
BUILD_DIR="$PROJECT_ROOT/build"
APP_NAME="TaskForge"
MSI_NAME="TaskForge"
VERSION="${1:-0.0.1}"

echo "Creating MSI installer for TaskForge v$VERSION..."

cd "$BUILD_DIR"

# Try to find executable in various locations
if [ -f "Release/$APP_NAME.exe" ]; then
    EXECUTABLE_PATH="Release/$APP_NAME.exe"
elif [ -f "bin/Release/$APP_NAME.exe" ]; then
    EXECUTABLE_PATH="bin/Release/$APP_NAME.exe"
else
    echo "Error: $APP_NAME.exe not found in build directory"
    exit 1
fi

# create WiX source file
WXS_FILE="$BUILD_DIR/TaskForge.wxs"
cat > "$WXS_FILE" << EOF
<?xml version="1.0" encoding="UTF-8"?>
<Wix xmlns="http://schemas.microsoft.com/wix/2006/wi">
  <Product Id="*" 
           Name="TaskForge" 
           Language="1033" 
           Version="$VERSION" 
           Manufacturer="Reddeer Tech" 
           UpgradeCode="12345678-1234-1234-1234-123456789012">
    
    <Package InstallerVersion="200" 
             Compressed="yes" 
             InstallScope="perMachine" 
             Description="TaskForge Script Manager" />
    
    <MajorUpgrade DowngradeErrorMessage="A newer version of [ProductName] is already installed." />
    <MediaTemplate EmbedCab="yes" />
    
    <Feature Id="ProductFeature" Title="TaskForge" Level="1">
      <ComponentGroupRef Id="ProductComponents" />
    </Feature>
    
    <Directory Id="TARGETDIR" Name="SourceDir">
      <Directory Id="ProgramFilesFolder">
        <Directory Id="INSTALLFOLDER" Name="TaskForge">
          <Component Id="MainExecutable" Guid="87654321-4321-4321-4321-210987654321">
            <File Id="TaskForgeEXE" 
                  Source="$EXECUTABLE_PATH" 
                  KeyPath="yes" />
          </Component>
        </Directory>
      </Directory>
      <Directory Id="ProgramMenuFolder">
        <Directory Id="ApplicationProgramsFolder" Name="TaskForge">
          <Component Id="ApplicationShortcut" Guid="11111111-1111-1111-1111-111111111111">
            <Shortcut Id="ApplicationStartMenuShortcut"
                      Name="TaskForge"
                      Description="TaskForge Script Manager"
                      Target="[#TaskForgeEXE]"
                      WorkingDirectory="INSTALLFOLDER"/>
            <RemoveFolder Id="ApplicationProgramsFolder" On="uninstall"/>
            <RegistryValue Root="HKCU" Key="Software\ReddeerTech\TaskForge" Name="installed" Type="integer" Value="1" KeyPath="yes"/>
          </Component>
        </Directory>
      </Directory>
    </Directory>
    
    <ComponentGroup Id="ProductComponents" Directory="INSTALLFOLDER">
      <ComponentRef Id="MainExecutable" />
      <ComponentRef Id="ApplicationShortcut" />
    </ComponentGroup>
  </Product>
</Wix>
EOF

# check if WiX is installed
if ! command -v candle &> /dev/null; then
    echo "Error: WiX Toolset not found. Please install WiX Toolset v3.11+"
    echo "Download from: https://wixtoolset.org/releases/"
    exit 1
fi

# compile WiX source
candle "$WXS_FILE" -out "$BUILD_DIR/TaskForge.wixobj"

# link MSI
light "$BUILD_DIR/TaskForge.wixobj" -out "$MSI_NAME-$VERSION-windows.msi"

# cleanup
rm -f "$WXS_FILE" "$BUILD_DIR/TaskForge.wixobj"

echo "✅ MSI installer created: $BUILD_DIR/$MSI_NAME-$VERSION-windows.msi"

