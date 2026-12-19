#!/bin/sh
# Fetches SingleStepTests/65816 at the pinned commit into emu/suite/65816, which git ignores.
# The suite is about 460 MB to download and 2.6 GB checked out.
#
# Usage: scripts/fetch-suite.sh [REPOSITORY]
#   REPOSITORY defaults to the suite's GitHub repository. Any clone that contains the pinned
#   commit also works, given as a file:// URL.
set -eu

COMMIT=307c63f5673c8c6b861c52f71ddb89212a227480   # 2026-10-16, "Merge pull request #14"
REPOSITORY=${1:-https://github.com/SingleStepTests/65816.git}
EMU=$(cd "$(dirname "$0")/.." && pwd)
DEST="$EMU/suite/65816"

if [ -e "$DEST" ]; then
    if [ -d "$DEST/.git" ] && [ "$(git -C "$DEST" rev-parse HEAD)" = "$COMMIT" ]; then
        echo "The suite is already at $COMMIT in $DEST."
        exit 0
    fi
    echo "error: $DEST exists but isn't the suite at $COMMIT. Remove it and run this again." >&2
    exit 1
fi

mkdir -p "$DEST"
git -C "$DEST" init -q
git -C "$DEST" remote add origin "$REPOSITORY"
git -C "$DEST" fetch -q --depth 1 origin "$COMMIT"
git -C "$DEST" checkout -q --detach FETCH_HEAD

GOT=$(git -C "$DEST" rev-parse HEAD)
if [ "$GOT" != "$COMMIT" ]; then
    echo "error: fetched $GOT, not $COMMIT" >&2
    exit 1
fi
echo "Fetched the suite at $COMMIT into $DEST."
