#!/usr/bin/env bash

set -euo pipefail

if [ $# -lt 1 ]; then
    echo "Usage: $0 <project_root>"
    exit 1
fi


# --------------------------------------------------
# Configuration
# --------------------------------------------------

PROJECT_ROOT="$(realpath "$1")"

BUILD_DIR="$PROJECT_ROOT/build/AppImage-Release"
APPDIR="$BUILD_DIR/AppDir"

BIN_NAME="barrysteamcleaner"
APP_NAME="BarrySteamCleaner"

QT_VERSION="6.10.2"
QT_ROOT="/opt/Qt/${QT_VERSION}/gcc_64"


# --------------------------------------------------
# Version
# --------------------------------------------------

APP_VERSION=$(grep "project(BarrySteamCleaner VERSION" \
    "$PROJECT_ROOT/CMakeLists.txt" \
    | sed -E 's/.*VERSION ([0-9]+\.[0-9]+\.[0-9]+).*/\1/')


if [ -z "$APP_VERSION" ]; then
    echo "Error: Could not determine application version"
    exit 1
fi


echo "================================"
echo "Building $APP_NAME"
echo "Version: $APP_VERSION"
echo "Project: $PROJECT_ROOT"
echo "Build:   $BUILD_DIR"
echo "AppDir:  $APPDIR"
echo "================================"


# --------------------------------------------------
# Validate files
# --------------------------------------------------

if [ ! -f "$BUILD_DIR/$BIN_NAME" ]; then
    echo "Error: Binary not found:"
    echo "  $BUILD_DIR/$BIN_NAME"
    exit 1
fi


if [ ! -f "$PROJECT_ROOT/AppDir/usr/share/applications/$BIN_NAME.desktop" ]; then
    echo "Error: Desktop file missing"
    exit 1
fi


# --------------------------------------------------
# Prepare AppDir
# --------------------------------------------------

echo "Preparing AppDir..."

mkdir -p "$APPDIR"

rsync -a --delete \
    "$PROJECT_ROOT/AppDir/" \
    "$APPDIR/"


# --------------------------------------------------
# Copy application
# --------------------------------------------------

echo "Copying binary..."

mkdir -p "$APPDIR/usr/bin"

cp \
    "$BUILD_DIR/$BIN_NAME" \
    "$APPDIR/usr/bin/"


# --------------------------------------------------
# License
# --------------------------------------------------

if [ -f "$PROJECT_ROOT/LICENSE" ]; then
    echo "Copying license..."
    cp "$PROJECT_ROOT/LICENSE" "$APPDIR/LICENSE"
fi


# --------------------------------------------------
# Update desktop version
# --------------------------------------------------

DESKTOP_FILE="$APPDIR/usr/share/applications/$BIN_NAME.desktop"

sed -i \
    "s/{APP_VERSION}/$APP_VERSION/g" \
    "$DESKTOP_FILE"


# --------------------------------------------------
# linuxdeploy environment
# --------------------------------------------------

echo "Configuring linuxdeploy..."

export QMAKE="$QT_ROOT/bin/qmake"

export EXTRA_PLATFORM_PLUGINS="libqwayland.so"

export EXTRA_QT_MODULES="waylandcompositor"

export QML_SOURCES_PATHS="$PROJECT_ROOT/qml"

export QT_PLUGIN_PATH="$QT_ROOT/plugins"

export DEPLOY_PLATFORM_THEMES=true


# --------------------------------------------------
# Deploy Qt
# --------------------------------------------------

echo "Running linuxdeploy Qt plugin..."

linuxdeploy \
    --appdir="$APPDIR" \
    --plugin qt


# --------------------------------------------------
# Create AppImage
# --------------------------------------------------

echo "Creating AppImage..."

cd "$BUILD_DIR"

rm -f "$BUILD_DIR"/*.AppImage


linuxdeploy \
    --appdir="$APPDIR" \
    --output appimage


# --------------------------------------------------
# Rename output
# --------------------------------------------------

GENERATED=$(find "$BUILD_DIR" \
    -maxdepth 1 \
    -name "*.AppImage" \
    | head -n1)


if [ -z "$GENERATED" ]; then
    echo "Error: AppImage was not generated"
    exit 1
fi


ARCH=$(basename "$GENERATED" \
    | sed -E 's/.*-([^-]+)\.AppImage/\1/')


FINAL_NAME="$BUILD_DIR/${APP_NAME}-v${APP_VERSION}-${ARCH}.AppImage"


mv "$GENERATED" "$FINAL_NAME"


echo
echo "================================"
echo "AppImage created:"
echo "$FINAL_NAME"
echo "================================"