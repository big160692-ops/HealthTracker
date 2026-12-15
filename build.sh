#!/bin/bash
# HealthTracker cross-platform build script for Linux and macOS
# Usage: ./build.sh [Debug|Release] [clean]

set -e

BUILD_TYPE="${1:-Release}"
CLEAN_BUILD="${2:-}"

PROJECT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
BUILD_DIR="${PROJECT_DIR}/build"

echo "========================================="
echo "HealthTracker Build Script"
echo "Platform: $(uname -s)"
echo "Build Type: ${BUILD_TYPE}"
echo "========================================="

# Check for required tools
check_tool() {
    if ! command -v "$1" &> /dev/null; then
        echo "ERROR: $1 not found. Please install $1."
        exit 1
    fi
}

check_tool cmake
check_tool python3

# Check for Qt6
if ! pkg-config --exists Qt6Widgets Qt6Network Qt6Svg 2>/dev/null; then
    echo "WARNING: Qt6 development packages not found via pkg-config."
    echo "You may need to set CMAKE_PREFIX_PATH to your Qt6 installation."
    echo "Example: export CMAKE_PREFIX_PATH=/opt/Qt/6.8.3/gcc_64"
fi

# Clean build directory if requested
if [[ "${CLEAN_BUILD}" == "clean" ]]; then
    echo "Cleaning build directory..."
    rm -rf "${BUILD_DIR}"
fi

# Create build directory
mkdir -p "${BUILD_DIR}"
cd "${BUILD_DIR}"

# Configure with CMake
echo "Configuring with CMake..."
CMAKE_ARGS=(
    -DCMAKE_BUILD_TYPE="${BUILD_TYPE}"
    -DCMAKE_CXX_COMPILER=g++
)

# Try to find Qt6 automatically, allow override via CMAKE_PREFIX_PATH
if [[ -n "${CMAKE_PREFIX_PATH}" ]]; then
    CMAKE_ARGS+=(-DCMAKE_PREFIX_PATH="${CMAKE_PREFIX_PATH}")
fi

cmake "${PROJECT_DIR}" "${CMAKE_ARGS[@]}"

# Build
echo "Building..."
cmake --build . --config "${BUILD_TYPE}" --parallel $(nproc 2>/dev/null || sysctl -n hw.ncpu 2>/dev/null || echo 4)

echo ""
echo "========================================="
echo "Build successful!"
echo "Executable: ${BUILD_DIR}/HealthTracker"
echo "========================================="

# Run tests if they exist
if [[ -f "${PROJECT_DIR}/backend/test_health_api.py" ]]; then
    echo ""
    echo "Running Python backend tests..."
    cd "${PROJECT_DIR}"
    python3 -m unittest discover -s backend -p "test_*.py" -v
fi

echo ""
echo "To run HealthTracker:"
echo "  cd ${BUILD_DIR}"
echo "  ./HealthTracker"
echo ""
echo "To package for distribution:"
echo "  Linux:   Use linuxdeployqt or create AppImage manually"
echo "  macOS:   Use macdeployqt to create .app bundle"