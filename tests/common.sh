# Sourced by each tests/<name>/run.sh, after "set -euo pipefail":
# - outside Docker, it runs the calling script again in the image of
#   tests/Dockerfile (tests/docker.sh), with the same arguments;
# - inside, it moves to the repository, makes $OUT (a temporary folder,
#   deleted on exit) and defines build_test.

if [[ -z "${IN_TEST_DOCKER:-}" ]]; then
    exec "$(dirname "${BASH_SOURCE[0]}")/docker.sh" "$0" "$@"
fi

cd "$(dirname "${BASH_SOURCE[0]}")/.."

OUT="$(mktemp -d)"
trap 'chmod -R u+rwx "$OUT"; rm -rf "$OUT"' EXIT

# build_test OUTPUT SOURCE...: builds a test with the whole engine (src/engine,
# src/slick, pugixml), with AddressSanitizer and UBSan, warnings as errors
build_test() {
    local output="$1"
    shift
    # shellcheck disable=SC2046
    g++ -std=c++17 -O2 -g -Wall -Wextra -Werror -fsanitize=address,undefined -fno-sanitize-recover=undefined \
        -Isrc -Itests -Ithird_party/pugixml \
        "$@" $(find src/engine src/slick -name '*.cpp' | sort) third_party/pugixml/pugixml.cpp \
        -lpng -lz -lEGL -lGLESv2 -o "$output"
}
