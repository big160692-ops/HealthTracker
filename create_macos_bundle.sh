#!/bin/bash
# HealthTracker macOS .app bundle creation script
# Requires: macdeployqt (from Qt installation)
# Usage: ./create_macos_bundle.sh [path-to-build-dir] [path-to-qt]

set -e

BUILD_DIR="${1:-build}"
QT_PATH="${2:-/opt/Qt/6.8.3/macos}"
PROJECT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
FULL_BUILD_DIR="${PROJECT_DIR}/${BUILD_DIR}"

echo "========================================="
echo "HealthTracker macOS Bundle Creation"
echo "========================================="

# Check for macdeployqt
MACDEPLOYQT="${QT_PATH}/bin/macdeployqt"
if [[ ! -f "${MACDEPLOYQT}" ]]; then
    echo "ERROR: macdeployqt not found at ${MACDEPLOYQT}"
    echo "Specify Qt path as second argument: ./create_macos_bundle.sh build /path/to/Qt/6.8.3/macos"
    exit 1
fi

# Check build exists
if [[ ! -f "${FULL_BUILD_DIR}/HealthTracker" ]]; then
    echo "ERROR: HealthTracker executable not found at ${FULL_BUILD_DIR}/HealthTracker"
    echo "Run ./build.sh first"
    exit 1
fi

# Create app bundle structure
APP_DIR="${PROJECT_DIR}/HealthTracker.app"
CONTENTS_DIR="${APP_DIR}/Contents"
MACOS_DIR="${CONTENTS_DIR}/MacOS"
RESOURCES_DIR="${CONTENTS_DIR}/Resources"
FRAMEWORKS_DIR="${CONTENTS_DIR}/Frameworks"

rm -rf "${APP_DIR}"
mkdir -p "${MACOS_DIR}"
mkdir -p "${RESOURCES_DIR}"
mkdir -p "${FRAMEWORKS_DIR}"

# Copy executable
cp "${FULL_BUILD_DIR}/HealthTracker" "${MACOS_DIR}/"

# Copy Python backend
cp -r "${PROJECT_DIR}/backend" "${MACOS_DIR}/"

# Copy Info.plist
cp "${PROJECT_DIR}/Info.plist" "${CONTENTS_DIR}/"

# Create PkgInfo
echo "APPL????" > "${CONTENTS_DIR}/PkgInfo"

# Create icon (placeholder - replace with actual .icns)
# For now, create a simple icon using sips if available
if command -v sips &> /dev/null; then
    ICONSET_DIR="${RESOURCES_DIR}/AppIcon.iconset"
    mkdir -p "${ICONSET_DIR}"
    # Create a simple blue square icon as placeholder
    for size in 16 32 64 128 256 512 1024; do
        sips -s format png --resampleHeightWidth ${size} ${size} \
            /System/Library/CoreServices/CoreTypes.bundle/Contents/Resources/GenericApplicationIcon.icns \
            --out "${ICONSET_DIR}/icon_${size}x${size}.png" 2>/dev/null || true
    done
    # Convert to icns
    iconutil -c icns "${ICONSET_DIR}" -o "${RESOURCES_DIR}/appicon.icns" 2>/dev/null || true
    rm -rf "${ICONSET_DIR}"
fi

# Run macdeployqt to bundle Qt frameworks
echo "Running macdeployqt..."
"${MACDEPLOYQT}" "${APP_DIR}" -verbose=2

# Fix Python backend path in the bundled app
# The app will look for backend in Contents/MacOS/backend
echo "Bundle created at ${APP_DIR}"

# Create DMG (optional)
if command -v hdiutil &> /dev/null; then
    echo "Creating DMG..."
    hdiutil create -volname "HealthTracker" -srcfolder "${APP_DIR}" -ov -format UDZO "${PROJECT_DIR}/HealthTracker-macos.dmg"
    echo "DMG created at ${PROJECT_DIR}/HealthTracker-macos.dmg"
fi

echo ""
echo "========================================="
echo "macOS bundle created successfully!"
echo "Location: ${APP_DIR}"
echo "========================================="