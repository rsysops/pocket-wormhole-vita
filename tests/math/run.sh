#!/usr/bin/env bash
# Builds the engine's points (src/engine/math/) and checks them against the
# parent's Kotlin: the arithmetic and its rounding, equality, hashes and
# names, the float points' Int coordinates, Direction's lookups and
# Rectangle. Runs in Docker (tests/common.sh).
# Usage: tests/math/run.sh
set -euo pipefail
source "$(dirname "$0")/../common.sh"

build_test "$OUT/math_test" tests/math/math_test.cpp

if "$OUT/math_test"; then
    echo "OK"
else
    echo "FAILED"
    exit 1
fi
