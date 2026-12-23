#!/bin/bash
set -euo pipefail

SINGLE_FILE="${1:-}"

source "$(dirname "${BASH_SOURCE[0]}")/prepare_compile_db.sh"

echo "=== Running clang-tidy ==="
if [[ -n "${SINGLE_FILE}" ]]; then
    clang-tidy -quiet -p "${BUILD_DIR}" "${SINGLE_FILE}"
else
    run-clang-tidy -quiet -p "${BUILD_DIR}" -j "$(nproc)" "$(pwd)/src/.*\.cpp\$"
fi
