#!/usr/bin/env bash
# Builds the engine's Datafile (src/engine/Datafile.cpp) and checks it:
# VanillaDatafile on small archives, good and broken, Datafile (lookups,
# text, XML) over an archive held in memory, and
# VanillaDatafile.createWithDefaultPath. With a real ftl.dat, it also reads
# every file of it and parses its XML. Runs in Docker (tests/common.sh).
# Usage: tests/datafile/run.sh [path/to/ftl.dat]
set -euo pipefail
source "$(dirname "$0")/../common.sh"

build_test "$OUT/datafile_test" tests/datafile/datafile_test.cpp

if "$OUT/datafile_test" "$OUT" "$@"; then
    echo "OK"
else
    echo "FAILED"
    exit 1
fi
