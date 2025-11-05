#!/bin/bash
# create macOS PKG installer for TaskForge

set -e

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
PROJECT_ROOT="$(cd "$SCRIPT_DIR/.." && pwd)"
BUILD_DIR="$PROJECT_ROOT/build"
APP_NAME="TaskForge"
PKG_NAME="TaskForge"
VERSION="${1:-0.0.1}"

echo "Creating PKG installer for TaskForge v$VERSION..."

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

# remove existing PKG if it exists
if [ -f "$PKG_NAME-$VERSION-macos.pkg" ]; then
    echo "Removing existing PKG file..."
    rm -f "$PKG_NAME-$VERSION-macos.pkg"
fi

# create temporary directory for package contents
PKG_ROOT="$BUILD_DIR/pkg_root"
rm -rf "$PKG_ROOT"
mkdir -p "$PKG_ROOT/Applications"

# copy app to package root
cp -R "$APP_BUNDLE" "$PKG_ROOT/Applications/"

# create component plist
COMPONENT_PLIST="$BUILD_DIR/component.plist"
cat > "$COMPONENT_PLIST" << EOF
<?xml version="1.0" encoding="UTF-8"?>
<!DOCTYPE plist PUBLIC "-//Apple//DTD PLIST 1.0//EN" "http://www.apple.com/DTDs/PropertyList-1.0.dtd">
<plist version="1.0">
<array>
    <dict>
        <key>BundleHasStrictIdentifier</key>
        <true/>
        <key>BundleIsRelocatable</key>
        <false/>
        <key>BundleIsVersionChecked</key>
        <true/>
        <key>BundleOverwriteAction</key>
        <string>upgrade</string>
        <key>RootRelativeBundlePath</key>
        <string>Applications/$(basename "$APP_BUNDLE")</string>
    </dict>
</array>
</plist>
EOF

# create package
pkgbuild \
    --root "$PKG_ROOT" \
    --component-plist "$COMPONENT_PLIST" \
    --identifier "com.reddeertech.taskforge" \
    --version "$VERSION" \
    --install-location "/" \
    "$PKG_NAME-$VERSION-component.pkg"

# create distribution plist
DIST_PLIST="$BUILD_DIR/distribution.plist"
cat > "$DIST_PLIST" << EOF
<?xml version="1.0" encoding="UTF-8"?>
<!DOCTYPE plist PUBLIC "-//Apple//DTD PLIST 1.0//EN" "http://www.apple.com/DTDs/PropertyList-1.0.dtd">
<plist version="1.0">
<dict>
    <key>identifier</key>
    <string>com.reddeertech.taskforge</string>
    <key>version</key>
    <string>$VERSION</string>
    <key>title</key>
    <string>TaskForge</string>
    <key>distribution</key>
    <string>TaskForge Distribution</string>
    <key>install-location</key>
    <string>/</string>
    <key>domains</key>
    <array>
        <string>local</string>
    </array>
    <key>options</key>
    <dict>
        <key>hostArchitectures</key>
        <array>
            <string>x86_64</string>
            <string>arm64</string>
        </array>
    </dict>
    <key>choices</key>
    <array>
        <dict>
            <key>choiceIdentifier</key>
            <string>com.reddeertech.taskforge</string>
            <key>choiceAttribute</key>
            <string>selected</string>
            <key>choiceTitle</key>
            <string>TaskForge</string>
        </dict>
    </array>
</dict>
</plist>
EOF

# create final installer (simplified approach)
productbuild \
    --package "$PKG_NAME-$VERSION-component.pkg" \
    "$PKG_NAME-$VERSION-macos.pkg"

# cleanup
rm -rf "$PKG_ROOT"
rm -f "$COMPONENT_PLIST" "$DIST_PLIST" "$PKG_NAME-$VERSION-component.pkg"

echo "✅ PKG installer created: $BUILD_DIR/$PKG_NAME-$VERSION-macos.pkg"

