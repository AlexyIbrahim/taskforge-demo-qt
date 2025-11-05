#!/bin/bash
# create macOS DMG installer for TaskForge

set -e

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
PROJECT_ROOT="$(cd "$SCRIPT_DIR/.." && pwd)"
BUILD_DIR="$PROJECT_ROOT/build"
APP_NAME="TaskForge"
DMG_NAME="TaskForge"
VERSION="${1:-0.0.1}"

echo "Creating DMG for TaskForge v$VERSION..."

cd "$BUILD_DIR"

# Try to find app bundle in build directory or bin subdirectory
if [ -d "$APP_NAME.app" ]; then
    APP_BUNDLE="$APP_NAME.app"
elif [ -d "bin/$APP_NAME.app" ]; then
    APP_BUNDLE="bin/$APP_NAME.app"
else
    echo "Error: $APP_NAME.app not found in build directory"
    exit 1
fi

# remove existing DMG if it exists
if [ -f "$DMG_NAME-$VERSION-macos.dmg" ]; then
    echo "Removing existing DMG file..."
    rm -f "$DMG_NAME-$VERSION-macos.dmg"
fi

# create DMG using create-dmg tool
# install with: brew install create-dmg
if ! command -v create-dmg &> /dev/null; then
    echo "Error: create-dmg not found. Install with: brew install create-dmg"
    exit 1
fi

create-dmg \
  --volname "TaskForge" \
  --volicon "$PROJECT_ROOT/res/images/app-icon.icns" \
  --window-pos 200 120 \
  --window-size 600 400 \
  --icon-size 100 \
  --icon "$(basename "$APP_BUNDLE")" 150 190 \
  --hide-extension "$(basename "$APP_BUNDLE")" \
  --app-drop-link 450 190 \
  --no-internet-enable \
  "$DMG_NAME-$VERSION-macos.dmg" \
  "$APP_BUNDLE"

# Remove quarantine attributes to prevent "damaged" error
echo "Removing quarantine attributes..."
xattr -d com.apple.quarantine "$DMG_NAME-$VERSION-macos.dmg" 2>/dev/null || true
xattr -d com.apple.provenance "$DMG_NAME-$VERSION-macos.dmg" 2>/dev/null || true

# Also remove quarantine from the app bundle itself
echo "Removing quarantine from app bundle..."
xattr -d com.apple.quarantine "$APP_BUNDLE" 2>/dev/null || true
xattr -d com.apple.provenance "$APP_BUNDLE" 2>/dev/null || true

# Unmount any mounted DMG volumes (in case macOS auto-mounted it)
echo "Checking for mounted DMG volumes..."
if [ -d "/Volumes/TaskForge" ]; then
    echo "Ejecting mounted DMG..."
    hdiutil detach "/Volumes/TaskForge" -quiet 2>/dev/null || true
    echo "✅ DMG ejected"
fi

echo "✅ DMG created: $BUILD_DIR/$DMG_NAME-$VERSION-macos.dmg"

