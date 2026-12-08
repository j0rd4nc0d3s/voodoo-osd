#!/bin/sh
# Print the exported names of a PE DLL, one per line, sorted.
# Usage: tools/list-exports.sh <dll>
# OBJDUMP can point at a MinGW objdump if the system one cannot read PE files.
set -eu
dll=${1:?usage: $0 <dll>}
out=$("${OBJDUMP:-objdump}" -p "$dll" |
    awk '/\[Ordinal\/Name Pointer\] Table/{f=1;next} f&&/^\t\[/{print $NF} f&&NF==0{f=0}' |
    LC_ALL=C sort -u)
[ -n "$out" ] || { echo "error: no exports found in $dll" >&2; exit 1; }
printf '%s\n' "$out"
