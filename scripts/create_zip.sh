#!/bin/bash
# create ZIP package for TaskForge on Windows

set -e

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
PROJECT_ROOT="$(cd "$SCRIPT_DIR/.." && pwd)"
BUILD_DIR="$PROJECT_ROOT/build"
APP_NAME="TaskForge"
ZIP_NAME="TaskForge"
VERSION="${1:-0.0.1}"

echo "Creating ZIP package for TaskForge v$VERSION..."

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

# remove existing ZIP if it exists
if [ -f "$ZIP_NAME-$VERSION-windows.zip" ]; then
    echo "Removing existing ZIP file..."
    rm -f "$ZIP_NAME-$VERSION-windows.zip"
fi

# create temporary directory for packaging
TEMP_DIR="$BUILD_DIR/zip_temp"
rm -rf "$TEMP_DIR"
mkdir -p "$TEMP_DIR"

# copy executable
cp "$EXECUTABLE_PATH" "$TEMP_DIR/"

# copy Qt DLLs (if they exist)
if [ -d "bin/Release" ]; then
    # Copy all DLLs from the Release directory
    find "bin/Release" -name "*.dll" -exec cp {} "$TEMP_DIR/" \;
elif [ -d "Release" ]; then
    # Copy all DLLs from the Release directory
    find "Release" -name "*.dll" -exec cp {} "$TEMP_DIR/" \;
fi

# create ZIP file
cd "$TEMP_DIR"
if command -v zip >/dev/null 2>&1; then
    # Use zip if available (Linux/macOS)
    zip -r "../$ZIP_NAME-$VERSION-windows.zip" ./*
else
    # Use PowerShell on Windows
    powershell -Command "Compress-Archive -Path '.\*' -DestinationPath '../$ZIP_NAME-$VERSION-windows.zip' -Force"
fi
cd "$BUILD_DIR"

# cleanup
rm -rf "$TEMP_DIR"

echo "✅ ZIP created: $BUILD_DIR/$ZIP_NAME-$VERSION-windows.zip"
