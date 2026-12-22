#!/usr/bin/env bash

set -Eeuo pipefail

# --------------------------------------------------
# PromptBench-CV: Build and Test
# --------------------------------------------------

PROJECT_ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
BUILD_DIR="${PROJECT_ROOT}/build"
VENV_DIR="${PROJECT_ROOT}/.venv"
PYTHON="${VENV_DIR}/bin/python"

echo "=================================================="
echo " PromptBench-CV - Build and Test"
echo "=================================================="

cd "${PROJECT_ROOT}"

# 1. Check system prerequisites
echo
echo "[1/6] Checking system prerequisites..."

for command in python3 cmake c++; do
    if ! command -v "${command}" >/dev/null 2>&1; then
        echo "ERROR: Required command not found: ${command}"
        exit 1
    fi
done

# 2. Create or reuse Python virtual environment
echo
echo "[2/6] Preparing Python virtual environment..."

if [[ ! -x "${PYTHON}" ]]; then
    python3 -m venv "${VENV_DIR}"
fi

# 3. Install Python build dependency
echo
echo "[3/6] Installing Python dependencies..."

"${PYTHON}" -m pip install --upgrade pybind11

PYBIND11_CMAKE_DIR="$("${PYTHON}" -m pybind11 --cmakedir)"

# 4. Configure and build C++ and Python extension
echo
echo "[4/6] Configuring and building project..."

cmake -S "${PROJECT_ROOT}" -B "${BUILD_DIR}" \
    -DPython_EXECUTABLE="${PYTHON}" \
    -Dpybind11_DIR="${PYBIND11_CMAKE_DIR}"

cmake --build "${BUILD_DIR}" --parallel

# 5. Run C++ tests
echo
echo "[5/6] Running C++ tests..."

ctest --test-dir "${BUILD_DIR}" --output-on-failure

# 6. Run Python tests
echo
echo "[6/6] Running Python tests..."

mapfile -d '' PYTHON_TESTS < <(
    find "${PROJECT_ROOT}/tests" \
        -maxdepth 1 \
        -type f \
        -name '*_test.py' \
        -print0 | sort -z
)

if [[ ${#PYTHON_TESTS[@]} -eq 0 ]]; then
    echo "ERROR: No Python test files were found."
    exit 1
fi

export PYTHONPATH="${PROJECT_ROOT}/src:${BUILD_DIR}/python${PYTHONPATH:+:${PYTHONPATH}}"

for test_file in "${PYTHON_TESTS[@]}"; do
    echo
    echo "Running: $(basename "${test_file}")"
    "${PYTHON}" "${test_file}"
done

echo
echo "=================================================="
echo " BUILD AND TEST COMPLETED SUCCESSFULLY"
echo "=================================================="

