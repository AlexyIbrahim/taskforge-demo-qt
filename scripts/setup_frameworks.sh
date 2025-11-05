#!/bin/bash
# download and setup auto-update frameworks for TaskForge

set -e

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
PROJECT_ROOT="$(cd "$SCRIPT_DIR/.." && pwd)"
FRAMEWORKS_DIR="$PROJECT_ROOT/frameworks"

echo "Setting up auto-update frameworks for TaskForge..."

# create frameworks directory
mkdir -p "$FRAMEWORKS_DIR"

# detect platform
if [[ "$OSTYPE" == "darwin"* ]]; then
    PLATFORM="macos"
elif [[ "$OSTYPE" == "msys" || "$OSTYPE" == "win32" ]]; then
    PLATFORM="windows"
else
    PLATFORM="linux"
fi

echo "Detected platform: $PLATFORM"

# macOS Sparkle Framework
if [ "$PLATFORM" = "macos" ]; then
    echo "📱 Setting up Sparkle framework for macOS..."
    
    SPARKLE_VERSION="2.6.1"
    SPARKLE_URL="https://github.com/sparkle-project/Sparkle/releases/download/${SPARKLE_VERSION}/Sparkle-${SPARKLE_VERSION}.tar.xz"
    SPARKLE_DIR="$FRAMEWORKS_DIR/Sparkle.framework"
    
    if [ ! -d "$SPARKLE_DIR" ]; then
        echo "Downloading Sparkle $SPARKLE_VERSION..."
        cd "$FRAMEWORKS_DIR"
        
        # download Sparkle
        curl -L -o "Sparkle-${SPARKLE_VERSION}.tar.xz" "$SPARKLE_URL"
        
        # extract
        tar -xf "Sparkle-${SPARKLE_VERSION}.tar.xz"
        
        # verify extraction
        if [ -d "Sparkle.framework" ]; then
            echo "✅ Sparkle framework extracted successfully"
            rm -f "Sparkle-${SPARKLE_VERSION}.tar.xz"
        else
            echo "❌ Failed to extract Sparkle framework"
            exit 1
        fi
    else
        echo "✅ Sparkle framework already exists"
    fi
fi

# Windows WinSparkle
if [ "$PLATFORM" = "windows" ]; then
    echo "🪟 Setting up WinSparkle for Windows..."
    
    WINSPARKLE_VERSION="0.8.0"
    WINSPARKLE_URL="https://github.com/vslavik/winsparkle/releases/download/v${WINSPARKLE_VERSION}/WinSparkle-${WINSPARKLE_VERSION}.zip"
    WINSPARKLE_DIR="$FRAMEWORKS_DIR/WinSparkle"
    
    if [ ! -d "$WINSPARKLE_DIR" ]; then
        echo "Downloading WinSparkle $WINSPARKLE_VERSION..."
        cd "$FRAMEWORKS_DIR"
        
        # download WinSparkle
        curl -L -o "WinSparkle-${WINSPARKLE_VERSION}.zip" "$WINSPARKLE_URL"
        
        # extract
        unzip -q "WinSparkle-${WINSPARKLE_VERSION}.zip"
        
        # rename extracted directory to expected name
        if [ -d "WinSparkle-${WINSPARKLE_VERSION}" ]; then
            mv "WinSparkle-${WINSPARKLE_VERSION}" "WinSparkle"
        fi
        
        # verify extraction
        if [ -d "WinSparkle" ]; then
            echo "✅ WinSparkle extracted successfully"
            rm -f "WinSparkle-${WINSPARKLE_VERSION}.zip"
        else
            echo "❌ Failed to extract WinSparkle"
            exit 1
        fi
    else
        echo "✅ WinSparkle already exists"
    fi
fi

echo ""
echo "🎉 Framework setup complete!"
echo ""
echo "📁 Frameworks installed in: $FRAMEWORKS_DIR"
echo "   - Sparkle.framework/ (macOS auto-updates)"
echo "   - WinSparkle/ (Windows auto-updates)"
echo ""
echo "🔨 Next steps:"
echo "   1. Build the project: cmake --build . -j8"
echo "   2. Test auto-update functionality"
echo "   3. Create your first release!"
echo ""
echo "📖 For more information, see:"
echo "   - SETUP_INSTRUCTIONS.md"
echo "   - RELEASE.md"

