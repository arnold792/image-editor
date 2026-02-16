#!/bin/bash

set -e

# Configuration
BUILD_TYPE="${1:-Release}"
BUILD_DIR="build"
INSTALL_DIR="install"

echo "Building Pro Image Editor (${BUILD_TYPE})..."

# Create build directory
mkdir -p ${BUILD_DIR}
cd ${BUILD_DIR}

# Configure with CMake
cmake .. \
    -DCMAKE_BUILD_TYPE=${BUILD_TYPE} \
    -DCMAKE_INSTALL_PREFIX=../${INSTALL_DIR} \
    -DBUILD_TESTS=ON \
    -DENABLE_PROFILING=OFF

# Build
cmake --build . --config ${BUILD_TYPE} -j$(nproc)

# Install
cmake --install . --config ${BUILD_TYPE}

cd ..

echo "Build complete!"
echo "Run: ./${INSTALL_DIR}/bin/ProImageEditor"
