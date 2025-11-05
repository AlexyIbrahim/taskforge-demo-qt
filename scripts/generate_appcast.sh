#!/bin/bash
# generate Sparkle appcast.xml for TaskForge releases (GitLab)

set -e

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
PROJECT_ROOT="$(cd "$SCRIPT_DIR/.." && pwd)"
VERSION="${1:-0.0.1}"
GITLAB_REPO="reddeer-tech/taskforge"
BUILD_DIR="$PROJECT_ROOT/build"

echo "Generating appcast files for v$VERSION..."

# check if Sparkle tools are available
SPARKLE_BIN="$PROJECT_ROOT/tools/bin"
if [ ! -f "$SPARKLE_BIN/generate_appcast" ] || [ ! -f "$SPARKLE_BIN/sign_update" ]; then
    echo "❌ Error: Sparkle tools not found at $SPARKLE_BIN"
    echo "   Run: cd $PROJECT_ROOT && make setup-sparkle-tools"
    exit 1
fi

# ensure DMG exists and is signed
DMG_FILE="$BUILD_DIR/TaskForge-$VERSION-macos.dmg"
if [ ! -f "$DMG_FILE" ]; then
    echo "❌ Error: DMG file not found at $DMG_FILE"
    echo "   Build the DMG first: make build-packages"
    exit 1
fi

echo "🔐 Signing DMG with EdDSA signature..."
"$SPARKLE_BIN/sign_update" "$DMG_FILE"

# create temporary appcast directory with proper structure
TEMP_DIR=$(mktemp -d)
APPCAST_DIR="$TEMP_DIR/appcast"
mkdir -p "$APPCAST_DIR"

# copy DMG to temp directory (generate_appcast needs them in the same dir)
cp "$DMG_FILE" "$APPCAST_DIR/"

# create release notes HTML
RELEASE_NOTES="$APPCAST_DIR/release-notes-$VERSION.html"
cat > "$RELEASE_NOTES" << EOF
<!DOCTYPE html>
<html>
<head>
    <meta charset="UTF-8">
    <title>TaskForge v$VERSION Release Notes</title>
    <style>
        body { font-family: -apple-system, BlinkMacSystemFont, "Segoe UI", Roboto, sans-serif; padding: 20px; }
        h1 { font-size: 24px; margin-bottom: 10px; }
        p { font-size: 14px; line-height: 1.6; }
        a { color: #007AFF; text-decoration: none; }
    </style>
</head>
<body>
    <h1>TaskForge v$VERSION</h1>
    <p>Cross-platform script manager for organizing and executing your scripts.</p>
    <p><a href="https://gitlab.com/$GITLAB_REPO/-/releases/v$VERSION">View full release notes on GitLab</a></p>
</body>
</html>
EOF

# generate appcast using Sparkle's tool (includes signatures automatically)
echo "📦 Generating appcast XML..."
cd "$APPCAST_DIR"
"$SPARKLE_BIN/generate_appcast" \
    --link "https://gitlab.com/$GITLAB_REPO/-/releases" \
    --release-notes-url-prefix "https://gitlab.com/$GITLAB_REPO/-/releases/v$VERSION/downloads/" \
    --download-url-prefix "https://gitlab.com/$GITLAB_REPO/-/releases/v$VERSION/downloads/" \
    "$APPCAST_DIR"

# copy generated appcast to build directory
if [ -f "$APPCAST_DIR/appcast.xml" ]; then
    cp "$APPCAST_DIR/appcast.xml" "$BUILD_DIR/appcast-macos.xml"
    # also copy release notes
    cp "$RELEASE_NOTES" "$BUILD_DIR/release-notes-$VERSION.html"
    echo "✅ Appcast generated with EdDSA signature:"
    echo "   - $BUILD_DIR/appcast-macos.xml"
    echo "   - $BUILD_DIR/release-notes-$VERSION.html"
else
    echo "❌ Error: Failed to generate appcast"
    rm -rf "$TEMP_DIR"
    exit 1
fi

# cleanup
rm -rf "$TEMP_DIR"

echo ""
echo "📝 Note: Upload these files to GitLab Releases:"
echo "   - appcast-macos.xml"
echo "   - release-notes-$VERSION.html"





