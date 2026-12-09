#!/bin/sh
# Checks glideovl.ini and the option table in the README against the table in
# src/options.c, so the example file, the documentation and the code cannot drift.
# Usage: tools/check-ini.sh <dump-options program> [glideovl.ini] [README.md]
# (make check-ini builds the program and runs this.)
set -eu

if [ "$#" -lt 1 ] || [ "$#" -gt 3 ]; then
    echo "usage: $0 <dump-options> [glideovl.ini] [README.md]" >&2
    exit 2
fi
dump=$1
ini=${2:-glideovl.ini}
readme=${3:-README.md}

tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
"$dump" > "$tmp/table"

# glideovl.ini -> "section key value" (a commented ";key=value" counts as the
# default being shown); CRLF tolerated
awk '
    { sub(/\r$/, "") }
    /^\[[A-Za-z]+\]$/ { sec = substr($0, 2, length($0) - 2); next }
    /^;?[a-z_0-9]+=/ {
        line = $0
        commented = (substr(line, 1, 1) == ";")
        if (commented) line = substr(line, 2)
        i = index(line, "=")
        print sec, substr(line, 1, i - 1), (commented ? "c" : "a"), substr(line, i + 1)
    }
' "$ini" > "$tmp/ini"

status=0
fail() { echo "check-ini: $*" >&2; status=1; }

# every option: present in the INI with its default
while read -r sec key type def; do
    found=$(awk -v s="$sec" -v k="$key" '$1 == s && $2 == k { print; exit }' "$tmp/ini")
    if [ -z "$found" ]; then
        fail "[$sec] $key is in the table but not in $ini"
        continue
    fi
    value=$(printf '%s\n' "$found" | cut -d' ' -f4-)
    state=$(printf '%s\n' "$found" | cut -d' ' -f3)
    case $type in
        dir | dll)
            [ -z "$value" ] || fail "[$sec] $key: the example must show it empty"
            ;;
        *)
            [ "$state" = a ] || fail "[$sec] $key: only paths may be commented out"
            [ "$value" = "$def" ] || fail "[$sec] $key: $ini says '$value', the table '$def'"
            ;;
    esac
done < "$tmp/table"

# every key in the INI: in the table
while read -r sec key _ _; do
    awk -v s="$sec" -v k="$key" '$1 == s && $2 == k { f = 1 } END { exit !f }' "$tmp/table" ||
        fail "[$sec] $key is in $ini but not in the table"
done < "$tmp/ini"

# the README table: rows "| `[section] key` · `key2` | default | ..." name only real keys,
# and every key of the table is named in some row
awk '
    /^\| `\[[a-z]+\] / {
        row = $0
        sub(/^\| /, "", row)
        cell = row
        i = index(cell, " | ")
        cell = substr(cell, 1, i - 1)
        sec = ""
        n = split(cell, parts, "`")
        for (j = 2; j <= n; j += 2) {
            t = parts[j]
            if (substr(t, 1, 1) == "[") {
                sec = substr(t, 2, index(t, "]") - 2)
                t = substr(t, index(t, "]") + 2)
            }
            print sec, t
        }
    }
' "$readme" > "$tmp/readme"
while read -r sec key; do
    awk -v s="$sec" -v k="$key" '$1 == s && $2 == k { f = 1 } END { exit !f }' "$tmp/table" ||
        fail "README names [$sec] $key, which is not an option"
done < "$tmp/readme"
while read -r sec key _ _; do
    awk -v s="$sec" -v k="$key" '$1 == s && $2 == k { f = 1 } END { exit !f }' "$tmp/readme" ||
        fail "README does not describe [$sec] $key"
done < "$tmp/table"

[ "$status" -eq 0 ] && echo "check-ini: $(wc -l < "$tmp/table") options, $ini and $readme agree"
exit "$status"
