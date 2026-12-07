#!/bin/sh
# Check that src/exports.lst and src/exports3.lst are the union of the per-family
# lists in exports/. Needs no DLL, so CI can run it.
set -eu
cd "$(dirname "$0")/.."
status=0
for pair in "glide2x src/exports.lst" "glide3x src/exports3.lst"; do
    api=${pair% *}
    list=${pair#* }
    if ! cat exports/*."$api".lst | LC_ALL=C sort -u | diff -u "$list" -; then
        echo "error: $list is not the union of exports/*.$api.lst (run tools/extract-exports.sh)" >&2
        status=1
    fi
done
exit "$status"
