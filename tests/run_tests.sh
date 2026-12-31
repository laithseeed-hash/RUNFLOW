#!/usr/bin/env bash
# Builds and runs the host unit tests for the RUNFLOW core.
set -euo pipefail
cd "$(dirname "$0")/.."

CXX_BIN="${CXX:-g++}"
OUT="${TMPDIR:-/tmp}/runflow_core_tests"
mkdir -p build-tests

"$CXX_BIN" -std=c++20 -O2 -Wall -Wextra -Wpedantic \
    -o "$OUT" \
    tests/core_tests.cpp \
    src/core/Json.cpp \
    src/core/Format.cpp \
    src/core/Themes.cpp \
    src/core/Analytics.cpp \
    src/core/Store.cpp

"$OUT"
