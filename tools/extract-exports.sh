#!/bin/sh
# Regenerate the export lists from the real 3dfx DLLs (which are never committed).
#   ref/<family>/glide2x[_<variant>].dll -> exports/<family>[-<variant>].glide2x.lst
#   ref/<family>/glide3x[_<variant>].dll -> exports/<family>[-<variant>].glide3x.lst
# Then src/exports.lst (glide2x) and src/exports3.lst (glide3x) become the union
# of those lists. Lists are only function names.
# Usage: tools/extract-exports.sh [--check] [refdir]
#   --check  change nothing; fail if a list differs from what the DLLs say
set -eu
check=0
if [ "${1:-}" = --check ]; then
    check=1
    shift
fi
cd "$(dirname "$0")/.."
ref=${1:-ref}

tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
found=0
for dll in "$ref"/*/glide[23]x*.dll; do
    [ -f "$dll" ] || continue
    family=$(basename "$(dirname "$dll")")
    base=$(basename "$dll" .dll)
    api=${base%%_*}
    variant=${base#"$api"}
    variant=${variant#_}
    tools/list-exports.sh "$dll" > "$tmp/$family${variant:+-$variant}.$api.lst"
    found=$((found + 1))
done
[ "$found" -gt 0 ] || { echo "error: no glide2x/glide3x DLL under $ref/*/" >&2; exit 1; }

if [ "$check" -eq 1 ]; then
    status=0
    for f in "$tmp"/*.lst; do
        diff -u "exports/$(basename "$f")" "$f" || status=1
    done
    [ "$status" -eq 0 ] || { echo "error: exports/ is out of date" >&2; exit 1; }
    echo "exports/ matches $found DLLs"
    exit 0
fi
mkdir -p exports
cp "$tmp"/*.lst exports/
LC_ALL=C sort -u exports/*.glide2x.lst > src/exports.lst
LC_ALL=C sort -u exports/*.glide3x.lst > src/exports3.lst
echo "$found DLLs; src/exports.lst: $(wc -l < src/exports.lst), src/exports3.lst: $(wc -l < src/exports3.lst)"
