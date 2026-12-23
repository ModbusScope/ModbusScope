#!/bin/bash
# Configure the build and generate the files needed for static analysis.
# Sourced by the lint scripts; sets BUILD_DIR.

BUILD_DIR="${BUILD_DIR:-build}"
QT_PREFIX="${QT_PREFIX:-/opt/qt/6.8.3/gcc_64}"

echo "=== Configuring (compile_commands.json) ==="
cmake -GNinja \
    -DCMAKE_PREFIX_PATH="${QT_PREFIX}" \
    -B "${BUILD_DIR}"

echo "=== Generating autogen headers ==="
ninja -C "${BUILD_DIR}" src/ScopeSource_autogen
