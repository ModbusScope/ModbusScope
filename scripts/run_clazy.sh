#!/bin/bash
set -euo pipefail

SINGLE_FILE="${1:-}"

source "$(dirname "${BASH_SOURCE[0]}")/prepare_compile_db.sh"

echo "=== Running clazy ==="
if [[ -n "${SINGLE_FILE}" ]]; then
    OUTPUT=$(clazy-standalone --only-qt --header-filter="src/.*" -p "${BUILD_DIR}" "${SINGLE_FILE}" 2>&1 || true)
else
    OUTPUT=$(find "$(pwd)/src" -name "*.cpp" -print0 | \
        xargs -0 -P "$(nproc)" -I{} clazy-standalone --only-qt --header-filter="src/.*" -p "${BUILD_DIR}" {} 2>&1 || true)
fi

# Check for violations in project source files, ignoring vendored qcustomplot library
PROJECT_VIOLATIONS=$(echo "${OUTPUT}" | grep -E "^.+:[0-9]+:[0-9]+: (error|warning):" | grep -v "qcustomplot" || true)

if [[ -n "${PROJECT_VIOLATIONS}" ]]; then
    echo "${OUTPUT}"
    exit 1
fi
