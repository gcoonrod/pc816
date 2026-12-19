#!/usr/bin/env bash
# Builds every logic/*.pld into its .jed with the galette version pinned in docs/tools.md
# (write-gal-equations design D9).
#
#   logic/build.sh           build each source in place, beside its .jed
#   logic/build.sh --check   build into a scratch directory and fail, naming the GAL, if any
#                            committed .jed differs from what its source builds to
#
# Exit status: 0 on success, 1 if a check or a build fails, 2 if galette is missing or not the pinned version.
set -euo pipefail

here=$(cd "$(dirname "$0")" && pwd)
root=$(dirname "$here")

check=0
case "${1:-}" in
  "") ;;
  --check) check=1 ;;
  *) echo "usage: logic/build.sh [--check]" >&2; exit 2 ;;
esac

# The pinned version is the third column of galette's row in docs/tools.md's tool table.
pinned=$(awk -F'|' '$2 ~ /^ *galette *$/ { gsub(/ /, "", $4); print $4; exit }' "$root/docs/tools.md")
if [[ -z "$pinned" ]]; then
  echo "build.sh: no galette row in docs/tools.md" >&2
  exit 2
fi
if ! command -v galette >/dev/null 2>&1; then
  echo "build.sh: galette not found; install it with: cargo install galette --version $pinned --locked" >&2
  exit 2
fi
have=$(galette --version | awk '{ print $2 }')
if [[ "$have" != "$pinned" ]]; then
  echo "build.sh: galette $have is installed, but docs/tools.md pins $pinned" >&2
  exit 2
fi

shopt -s nullglob
sources=("$here"/*.pld)
jeds=("$here"/*.jed)
if (( ${#sources[@]} == 0 && ${#jeds[@]} == 0 )); then
  echo "build.sh: no sources in logic/"
  exit 0
fi

failed=0
if (( check )); then
  scratch=$(mktemp -d)
  trap 'rm -rf "$scratch"' EXIT
  for src in ${sources[@]+"${sources[@]}"}; do
    name=$(basename "$src" .pld)
    cp "$src" "$scratch/$name.pld"
    if ! (cd "$scratch" && galette -c -f -p "$name.pld" >/dev/null); then
      echo "FAIL $name: galette could not build logic/$name.pld" >&2
      failed=1
    elif [[ ! -f "$here/$name.jed" ]]; then
      echo "FAIL $name: logic/$name.jed is not committed" >&2
      failed=1
    elif ! cmp -s "$scratch/$name.jed" "$here/$name.jed"; then
      echo "FAIL $name: logic/$name.jed is stale; run logic/build.sh" >&2
      failed=1
    else
      echo "ok   $name"
    fi
  done
  # A committed .jed with no source is stale too.
  for jed in ${jeds[@]+"${jeds[@]}"}; do
    name=$(basename "$jed" .jed)
    if [[ ! -f "$here/$name.pld" ]]; then
      echo "FAIL $name: logic/$name.jed has no source" >&2
      failed=1
    fi
  done
else
  for src in ${sources[@]+"${sources[@]}"}; do
    name=$(basename "$src" .pld)
    if (cd "$here" && galette "$name.pld" >/dev/null); then
      echo "built $name"
    else
      echo "FAIL $name: galette could not build logic/$name.pld" >&2
      failed=1
    fi
  done
fi
exit $failed
