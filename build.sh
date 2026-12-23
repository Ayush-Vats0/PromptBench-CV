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

"${PYTHON}" -m pip install -r "${PROJECT_ROOT}/requirements.txt"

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

export PYTHONPATH="${PROJECT_ROOT}/src:${BUILD_DIR}/python${PYTHONPATH:+:${PYTHONPATH}}"

"${PYTHON}" -m pytest -v "${PROJECT_ROOT}/tests"

echo
echo "=================================================="
echo " BUILD AND TEST COMPLETED SUCCESSFULLY"
echo "=================================================="

echo
read -r -p "Would you like to launch PromptBench-CV now? (y/n): " RUN_APP

case "${RUN_APP,,}" in
    y|yes)
        echo
        echo "Launching PromptBench-CV..."
        echo

        "${PYTHON}" -m promptbench_cv.cli
        ;;
    n|no)
        echo
        echo "Application launch skipped."
        echo "You can launch it later using:"
        echo "PYTHONPATH=src:build/python .venv/bin/python -m promptbench_cv.cli"
        ;;
    *)
        echo
        echo "Invalid choice. Application launch skipped."
        echo "You can launch it later using:"
        echo "PYTHONPATH=src:build/python .venv/bin/python -m promptbench_cv.cli"
        ;;
esac

