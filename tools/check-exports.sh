#!/bin/sh
# Compare the export table of a built DLL with a reference list.
# Usage: tools/check-exports.sh <dll> <exports.txt>
# exports.txt holds one exported name per line. Names are normalised by
# removing a leading '_' and a trailing '@N' (stdcall decoration).
set -eu

if [ "$#" -ne 2 ]; then
    echo "usage: $0 <dll> <exports.txt>" >&2
    exit 2
fi
dll=$1
ref=$2

tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT

normalise() { sed -e 's/\r$//' -e 's/^_//' -e 's/@[0-9]*$//' | grep -v '^$' | sort -u; }

# The export table lines from objdump look like: "[ 12] +base[ 13] 0000 Name"
objdump -p "$dll" | awk '/\[Ordinal\/Name Pointer\] Table/{f=1;next} f&&/^\t\[/{print $NF} f&&!/^\t\[/&&NF==0{f=0}' | normalise > "$tmp/built"
normalise < "$ref" > "$tmp/ref"

if [ ! -s "$tmp/built" ]; then
    echo "error: no exports found in $dll" >&2
    exit 1
fi

if diff -u "$tmp/ref" "$tmp/built"; then
    echo "exports match ($(wc -l < "$tmp/ref") names)"
else
    echo "error: exports differ from $ref (- missing, + extra)" >&2
    exit 1
fi
