#!/bin/bash
# create Linux DEB package for TaskForge

set -e

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
PROJECT_ROOT="$(cd "$SCRIPT_DIR/.." && pwd)"
BUILD_DIR="$PROJECT_ROOT/build"
APP_NAME="TaskForge"
DEB_NAME="taskforge"
VERSION="${1:-0.0.1}"

echo "Creating DEB package for TaskForge v$VERSION..."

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

# create package structure
DEB_ROOT="$BUILD_DIR/deb_root"
rm -rf "$DEB_ROOT"
mkdir -p "$DEB_ROOT/usr/bin"
mkdir -p "$DEB_ROOT/usr/share/applications"
mkdir -p "$DEB_ROOT/usr/share/pixmaps"
mkdir -p "$DEB_ROOT/DEBIAN"

# copy executable
cp "$EXECUTABLE_PATH" "$DEB_ROOT/usr/bin/taskforge"
chmod +x "$DEB_ROOT/usr/bin/taskforge"

# create desktop file
cat > "$DEB_ROOT/usr/share/applications/taskforge.desktop" << EOF
[Desktop Entry]
Type=Application
Name=TaskForge
Comment=Cross-platform script manager
Exec=taskforge
Icon=taskforge
Categories=Development;Utility;
StartupNotify=true
EOF

# copy icon
if [ -f "$PROJECT_ROOT/res/images/app-icon.png" ]; then
    cp "$PROJECT_ROOT/res/images/app-icon.png" "$DEB_ROOT/usr/share/pixmaps/taskforge.png"
else
    echo "Warning: App icon not found, using default"
fi

# create control file
cat > "$DEB_ROOT/DEBIAN/control" << EOF
Package: taskforge
Version: $VERSION
Section: devel
Priority: optional
Architecture: amd64
Depends: libc6, libqt6core6, libqt6gui6, libqt6qml6, libqt6quick6, libqt6sql6, libqt6network6, libqt6widgets6
Maintainer: Reddeer Tech <support@reddeertech.com>
Description: Cross-platform script manager
 TaskForge is a modern desktop application for managing and executing
 scripts across multiple platforms and languages. It provides an intuitive
 interface for organizing scripts, managing parameters, and monitoring
 execution with real-time output.
 .
 Features:
  * Multi-language support (Shell, Python, Ansible, Node.js)
  * Parameter injection and management
  * Real-time output with ANSI color support
  * Cross-platform compatibility
  * Auto-update system
EOF

# create postinst script
cat > "$DEB_ROOT/DEBIAN/postinst" << 'EOF'
#!/bin/bash
set -e

# Update desktop database
if command -v update-desktop-database >/dev/null 2>&1; then
    update-desktop-database /usr/share/applications
fi

# Update icon cache
if command -v gtk-update-icon-cache >/dev/null 2>&1; then
    gtk-update-icon-cache -f -t /usr/share/pixmaps
fi

exit 0
EOF
chmod +x "$DEB_ROOT/DEBIAN/postinst"

# create prerm script
cat > "$DEB_ROOT/DEBIAN/prerm" << 'EOF'
#!/bin/bash
set -e

# Remove desktop file
if [ "$1" = "remove" ]; then
    rm -f /usr/share/applications/taskforge.desktop
    if command -v update-desktop-database >/dev/null 2>&1; then
        update-desktop-database /usr/share/applications
    fi
fi

exit 0
EOF
chmod +x "$DEB_ROOT/DEBIAN/prerm"

# build DEB package
dpkg-deb --build "$DEB_ROOT" "$DEB_NAME-$VERSION-linux.deb"

# cleanup
rm -rf "$DEB_ROOT"

echo "✅ DEB package created: $BUILD_DIR/$DEB_NAME-$VERSION-linux.deb"

