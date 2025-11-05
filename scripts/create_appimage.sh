#!/bin/bash
# create Linux AppImage for TaskForge

set -e

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
PROJECT_ROOT="$(cd "$SCRIPT_DIR/.." && pwd)"
BUILD_DIR="$PROJECT_ROOT/build"
APP_NAME="TaskForge"
APPIMAGE_NAME="TaskForge"
VERSION="${1:-0.0.1}"

echo "Creating AppImage for TaskForge v$VERSION..."

cd "$BUILD_DIR"

# Try to find executable in build directory or bin subdirectory
if [ -f "$APP_NAME" ]; then
    EXECUTABLE_PATH="$APP_NAME"
elif [ -f "bin/$APP_NAME" ]; then
    EXECUTABLE_PATH="bin/$APP_NAME"
else
    echo "Error: $APP_NAME executable not found in build directory"
    exit 1
fi

# check if linuxdeploy is available
if ! command -v linuxdeploy &> /dev/null; then
    echo "Error: linuxdeploy not found. Please install linuxdeploy"
    echo "Download from: https://github.com/linuxdeploy/linuxdeploy/releases"
    echo "Make executable: chmod +x linuxdeploy-x86_64.AppImage"
    echo "Create symlink: ln -s linuxdeploy-x86_64.AppImage linuxdeploy"
    exit 1
fi

# create AppDir structure
APPDIR="$BUILD_DIR/TaskForge.AppDir"
rm -rf "$APPDIR"
mkdir -p "$APPDIR"

# copy executable
cp "$EXECUTABLE_PATH" "$APPDIR/$APP_NAME"

# create AppRun script
cat > "$APPDIR/AppRun" << 'EOF'
#!/bin/bash
HERE="$(dirname "$(readlink -f "${0}")")"
exec "${HERE}/TaskForge" "$@"
EOF
chmod +x "$APPDIR/AppRun"

# create desktop file
cat > "$APPDIR/TaskForge.desktop" << EOF
[Desktop Entry]
Type=Application
Name=TaskForge
Comment=Cross-platform script manager
Exec=TaskForge
Icon=TaskForge
Categories=Development;Utility;
StartupNotify=true
EOF

# copy icon (use 512x512 version for AppImage)
if [ -f "$PROJECT_ROOT/res/images/app-icon-512.png" ]; then
    cp "$PROJECT_ROOT/res/images/app-icon-512.png" "$APPDIR/TaskForge.png"
elif [ -f "$PROJECT_ROOT/res/images/app-icon.png" ]; then
    # fallback to main icon if 512x512 version doesn't exist
    cp "$PROJECT_ROOT/res/images/app-icon.png" "$APPDIR/TaskForge.png"
else
    echo "Warning: App icon not found, using default"
fi

# create AppImage using linuxdeploy
linuxdeploy \
    --appdir "$APPDIR" \
    --executable "$APPDIR/$APP_NAME" \
    --desktop-file "$APPDIR/TaskForge.desktop" \
    --icon-file "$APPDIR/TaskForge.png" \
    --output appimage

# rename to include version
if [ -f "$APPIMAGE_NAME-x86_64.AppImage" ]; then
    mv "$APPIMAGE_NAME-x86_64.AppImage" "$APPIMAGE_NAME-$VERSION-linux.AppImage"
    echo "✅ AppImage created: $BUILD_DIR/$APPIMAGE_NAME-$VERSION-linux.AppImage"
else
    echo "Error: AppImage creation failed"
    exit 1
fi

# cleanup
rm -rf "$APPDIR"

