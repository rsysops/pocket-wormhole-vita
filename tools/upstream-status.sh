#!/usr/bin/env bash
# What the parent project (adamkulik/pocket-wormhole, remote "upstream") has
# changed since the commit the C++ port last caught up with (UPSTREAM_PORTED).
# See docs/PORTING.md for what to do with it.
#
#   tools/upstream-status.sh           its commits, each with the files it changed
#   tools/upstream-status.sh --files   each changed file once, with its C++
#                                      counterpart from docs/PORTING.md's map
#   tools/upstream-status.sh --no-fetch   (either way) don't fetch first
set -euo pipefail

cd "$(dirname "$0")/.."

MODE=commits
FETCH=1
for arg in "$@"; do
    case "$arg" in
        --files) MODE=files ;;
        --no-fetch) FETCH=0 ;;
        *) echo "usage: $0 [--files] [--no-fetch]" >&2; exit 2 ;;
    esac
done

if ! git remote get-url upstream >/dev/null 2>&1; then
    echo "No \"upstream\" remote. Add it with:" >&2
    echo "  git remote add upstream https://github.com/adamkulik/pocket-wormhole.git" >&2
    echo "  git remote set-url --push upstream no-push" >&2
    exit 1
fi
if [[ $FETCH -eq 1 ]]; then
    git fetch -q upstream
fi

PORTED=$(tr -d '[:space:]' < UPSTREAM_PORTED)
TIP=$(git rev-parse upstream/main)

if ! git merge-base --is-ancestor "$PORTED" "$TIP"; then
    echo "UPSTREAM_PORTED ($(git rev-parse --short "$PORTED")) is not in upstream/main's history:" >&2
    echo "the parent rewrote its history. Find the matching commit by hand." >&2
    exit 1
fi

COUNT=$(git rev-list --count "$PORTED..$TIP")
if [[ $COUNT -eq 0 ]]; then
    echo "Up to date with $(git rev-parse --short "$PORTED") ($(git log -1 --format=%ad --date=short "$PORTED"))."
    exit 0
fi

echo "upstream/main is $COUNT commit(s) past UPSTREAM_PORTED ($(git rev-parse --short "$PORTED"))."
if ! git merge-base --is-ancestor "$TIP" HEAD; then
    echo "Not merged into this branch yet: git merge upstream/main"
fi
echo

# The C++ counterpart of a parent file, from the map in docs/PORTING.md (its
# rows start with the parent's path in backquotes)
counterpart() {
    local file=$1 row
    case "$file" in
        app/src/main/java/com/pocketwormhole/android/* | app/src/main/java/org/lwjgl/* | \
        app/src/main/res/* | app/build.gradle.kts | app/libs/* | gradle* | *.gradle.kts | gradlew*)
            echo "Android only: not ported"
            return ;;
        app/*) ;;
        *)
            echo "not code: check by hand (README, NOTICE...)"
            return ;;
    esac
    row=$(grep -F "| \`$file\`" docs/PORTING.md | head -1 || true)
    if [[ -n "$row" ]]; then
        echo "$row" | awk -F'|' '{ gsub(/^ +| +$/, "", $3); print $3 }'
    else
        echo "not ported yet"
    fi
}

if [[ $MODE == commits ]]; then
    git log --reverse --date=short --format='%h %ad %an: %s' --name-status "$PORTED..$TIP"
else
    git diff --name-status "$PORTED" "$TIP" | while IFS=$'\t' read -r status file other; do
        # a rename: the new path, which the map should then use
        [[ -n "${other:-}" ]] && file="$other"
        printf '%-4s %s\n     -> %s\n' "${status:0:1}" "$file" "$(counterpart "$file")"
    done
fi
