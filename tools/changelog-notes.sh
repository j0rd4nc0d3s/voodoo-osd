#!/bin/sh
# Print the body of the CHANGELOG.md section for a version.
# Usage: tools/changelog-notes.sh <version> [changelog]   (version without leading "v")
# Exits 1 if the section is missing or empty.
set -eu
version=${1:?usage: $0 <version> [changelog]}
file=${2:-CHANGELOG.md}

notes=$(awk -v hdr="## [$version]" '
    index($0, hdr) == 1 { found = 1; next }
    found && /^## \[/ { exit }
    found && /^\[[^]]+\]: / { next }
    found { print }
' "$file")

# strip leading/trailing blank lines, fail if nothing is left
notes=$(printf '%s\n' "$notes" | sed -e '/./,$!d' | sed -e ':a' -e '/^\n*$/{$d;N;ba' -e '}')
if [ -z "$notes" ]; then
    echo "error: no CHANGELOG section for [$version] in $file" >&2
    exit 1
fi
printf '%s\n' "$notes"
