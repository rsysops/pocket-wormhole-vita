#!/usr/bin/env bash
# Builds the engine's PlatformSpecific (src/engine/sys/PlatformSpecific.cpp)
# and checks it: VitaPlatform's paths on the Vita and after setBaseDir, and
# its settings (touch UI, no save transfer, no running FTL). Runs in Docker
# (tests/common.sh).
# Usage: tests/platformspecific/run.sh
set -euo pipefail
source "$(dirname "$0")/../common.sh"

build_test "$OUT/platformspecific_test" tests/platformspecific/platformspecific_test.cpp

if "$OUT/platformspecific_test"; then
    echo "OK"
else
    echo "FAILED"
    exit 1
fi
