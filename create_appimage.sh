#!/bin/bash
# HealthTracker Linux AppImage creation script
# Requires: linuxdeployqt, appimagetool
# Usage: ./create_appimage.sh [path-to-build-dir]

set -e

BUILD_DIR="${1:-build}"
PROJECT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
FULL_BUILD_DIR="${PROJECT_DIR}/${BUILD_DIR}"

echo "========================================="
echo "HealthTracker AppImage Creation"
echo "========================================="

# Check for required tools
for tool in linuxdeployqt appimagetool; do
    if ! command -v "$tool" &> /dev/null; then
        echo "ERROR: $tool not found."
        echo "Install with: wget https://github.com/probonopd/linuxdeployqt/releases/download/continuous/linuxdeployqt-continuous-x86_64.AppImage"
        echo "             wget https://github.com/AppImage/AppImageKit/releases/download/continuous/appimagetool-x86_64.AppImage"
        exit 1
    fi
done

# Check build exists
if [[ ! -f "${FULL_BUILD_DIR}/HealthTracker" ]]; then
    echo "ERROR: HealthTracker executable not found at ${FULL_BUILD_DIR}/HealthTracker"
    echo "Run ./build.sh first"
    exit 1
fi

# Create AppDir structure
APPDIR="${PROJECT_DIR}/HealthTracker.AppDir"
rm -rf "${APPDIR}"
mkdir -p "${APPDIR}/usr/bin"
mkdir -p "${APPDIR}/usr/lib"
mkdir -p "${APPDIR}/usr/share/applications"
mkdir -p "${APPDIR}/usr/share/icons/hicolor/256x256/apps"

# Copy executable
cp "${FULL_BUILD_DIR}/HealthTracker" "${APPDIR}/usr/bin/"

# Copy Python backend
cp -r "${PROJECT_DIR}/backend" "${APPDIR}/usr/bin/"

# Create desktop file
cat > "${APPDIR}/usr/share/applications/healthtracker.desktop" << 'EOF'
[Desktop Entry]
Type=Application
Name=HealthTracker
Comment=Local-first health tracking desktop app
Exec=HealthTracker
Icon=healthtracker
Categories=Utility;MedicalSoftware;
Terminal=false
StartupNotify=true
EOF

# Create AppRun script
cat > "${APPDIR}/AppRun" << 'EOF'
#!/bin/bash
# AppRun entry point for AppImage
HERE="$(dirname "$(readlink -f "${0}")")"
export PATH="${HERE}/usr/bin:${PATH}"
export PYTHONPATH="${HERE}/usr/bin:${PYTHONPATH}"
export LD_LIBRARY_PATH="${HERE}/usr/lib:${LD_LIBRARY_PATH}"

# Find and run the executable
exec "${HERE}/usr/bin/HealthTracker" "$@"
EOF
chmod +x "${APPDIR}/AppRun"

# Create a simple icon (placeholder - replace with actual icon)
# For now, create a minimal PNG using ImageMagick if available
if command -v convert &> /dev/null; then
    convert -size 256x256 xc:#277fc3 -fill white -gravity center -pointsize 80 -annotate +0+0 "HT" "${APPDIR}/usr/share/icons/hicolor/256x256/apps/healthtracker.png"
    ln -sf usr/share/icons/hicolor/256x256/apps/healthtracker.png "${APPDIR}/healthtracker.png"
else
    echo "WARNING: ImageMagick not found, skipping icon creation"
    # Create a minimal placeholder
    printf '\x89PNG\r\n\x1a\n\x00\x00\x00\rIHDR\x00\x00\x01\x00\x00\x00\x01\x00\x08\x02\x00\x00\x00\x90wS\xde\x00\x00\x00\x0cIDAT\x08\xd7c\xf8\xff\xff?\x00\x05\xfe\x02\xfe\xdc\xccY\xe7\x00\x00\x00\x00IEND\xaeB`\x82' > "${APPDIR}/usr/share/icons/hicolor/256x256/apps/healthtracker.png"
    ln -sf usr/share/icons/hicolor/256x256/apps/healthtracker.png "${APPDIR}/healthtracker.png"
fi

# Run linuxdeployqt
echo "Running linuxdeployqt..."
linuxdeployqt "${APPDIR}/usr/share/applications/healthtracker.desktop" -appimage

# Move AppImage to project root
mv "${PROJECT_DIR}"/HealthTracker-*.AppImage "${PROJECT_DIR}/HealthTracker-linux.AppImage" 2>/dev/null || true

echo ""
echo "========================================="
echo "AppImage created successfully!"
echo "Location: ${PROJECT_DIR}/HealthTracker-linux.AppImage"
echo "========================================="