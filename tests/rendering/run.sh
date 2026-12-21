#!/usr/bin/env bash
# Builds the engine's renderer (src/engine/rendering, src/slick/opengl) and
# checks it: PNG decoding (every PNG colour type), the texture's
# premultiplied alpha and padding, then drawing with the parent's shaders
# on OpenGL ES 3 (Mesa's software renderer, offscreen): rectangles, lines,
# ovals, transforms, images (1:1, scaled, tinted, sub-images, pie slices),
# Datafile.readImage, and freeing textures. Runs in Docker (tests/common.sh).
# Usage: tests/rendering/run.sh
set -euo pipefail
source "$(dirname "$0")/../common.sh"

build_test "$OUT/rendering_test" tests/rendering/rendering_test.cpp

# Mesa's EGL without a display: software rendering, no GPU needed
if EGL_PLATFORM=surfaceless "$OUT/rendering_test" app/src/main/assets/resources; then
    echo "OK"
else
    echo "FAILED"
    exit 1
fi
