#!/bin/sh
# Build the release zip from dist/.
# Usage: tools/package.sh <version> <arch> <outdir>
#   version  e.g. 0.1.0 or 0.1.0-rc.1 (without the leading "v")
#   arch     i686 (CPU=6r) or i586 (CPU=5r)
# Expects dist/glide2x.dll, dist/glide3x.dll, dist/voodoo-osd.exe and dist/glideovl.ini
# (produced by "make dist").
# Output:  <outdir>/voodoo-osd-<version>-win9x-<arch>.zip
set -eu

if [ "$#" -ne 3 ]; then
    echo "usage: $0 <version> <arch> <outdir>" >&2
    exit 2
fi
version=$1
arch=$2
outdir=$3

case $version in
    *[!0-9A-Za-z.+-]* | '') echo "error: bad version '$version'" >&2; exit 2 ;;
esac
case $arch in
    i686 | i586) ;;
    *) echo "error: bad arch '$arch'" >&2; exit 2 ;;
esac

for f in dist/glide2x.dll dist/glide3x.dll dist/voodoo-osd.exe dist/glideovl.ini LICENSE THIRD_PARTY_NOTICES.md; do
    [ -f "$f" ] || { echo "error: missing $f" >&2; exit 1; }
done

name="voodoo-osd-${version}-win9x-${arch}"
stage=$(mktemp -d)
trap 'rm -rf "$stage"' EXIT
pkg="$stage/$name"
mkdir -p "$pkg" "$outdir"

cp dist/glide2x.dll "$pkg/glide2x.dll"
cp dist/glide3x.dll "$pkg/glide3x.dll"
cp dist/voodoo-osd.exe "$pkg/voodoo-osd.exe"
# Windows 98 text files use CRLF line endings.
crlf() { sed -e 's/\r$//' -e 's/$/\r/' "$1" > "$2"; }
crlf dist/glideovl.ini "$pkg/glideovl.ini"
crlf LICENSE "$pkg/LICENSE"
crlf THIRD_PARTY_NOTICES.md "$pkg/THIRD_PARTY_NOTICES"

cat > "$stage/README.txt.lf" <<EOF
voodoo-osd $version ($arch)
==============================

On-screen stats overlay for 3dfx Glide 2.x and 3.x games on Windows 9x/ME.

INSTALL, WITH THE CONFIGURATION TOOL
  Copy this whole folder to a place of your own, for example C:\\Software\\voodoo-osd
  (not to C:\\WINDOWS). Open voodoo-osd.exe, go to the Install tab, choose the
  game's .exe and press Install. It copies glide2x.dll and/or glide3x.dll and
  a glideovl.ini to the game folder, never replaces a DLL that is not voodoo-osd,
  and never touches C:\\WINDOWS\\SYSTEM. The other tabs change the settings
  (corner, colors, lines, keys, folders) with a live preview. Close it when done:
  nothing stays running.

INSTALL, WITHOUT IT
  Copy glideovl.ini and the DLL your game uses into the GAME folder, next to the
  game .exe: glide2x.dll for Glide 2.x games, glide3x.dll for Glide 3.x games.
  If you do not know which, copy both.
  NEVER replace the DLLs in C:\\WINDOWS\\SYSTEM: the proxy needs them.

UNINSTALL
  With the tool: Install tab, Uninstall. By hand: delete glide2x.dll, glide3x.dll,
  glideovl.ini, glideovl.log and the voodoo-osd folder from the game folder.

FILES THE GAME WRITES
  With the tool, benchmarks and screenshots go to the Benchmarks and Screenshots
  folders next to voodoo-osd.exe, one folder per game. Without it, to a
  voodoo-osd folder inside the game folder.

KEYS (the game receives them too; change them with the tool or in glideovl.ini)
  Alt+R    show or hide the overlay
  Alt+F11  start or stop a benchmark recording
  Alt+F1   take a screenshot
  Shift+1  measure what drawing the overlay costs (see glideovl.log)

VERIFY THIS DOWNLOAD
  sha256sum -c SHA256SUMS
  gh attestation verify <zip> --repo j0rd4nc0d3s/voodoo-osd

Some antivirus products may flag proxy DLLs. Only use files downloaded from
https://github.com/j0rd4nc0d3s/voodoo-osd/releases and verify them.

Project: https://github.com/j0rd4nc0d3s/voodoo-osd
License: MIT (see LICENSE)
EOF
crlf "$stage/README.txt.lf" "$pkg/README.txt"

# Reproducible archive: fixed timestamps (commit time), sorted entries.
epoch=${SOURCE_DATE_EPOCH:-$(git log -1 --format=%ct 2>/dev/null || echo 315532800)}
out="$(cd "$outdir" && pwd)/$name.zip"
rm -f "$out"
python3 -I - "$stage" "$name" "$out" "$epoch" <<'PY'
import os, sys, time, zipfile
stage, name, out, epoch = sys.argv[1], sys.argv[2], sys.argv[3], int(sys.argv[4])
date_time = time.gmtime(max(epoch, 315532800))[:6]
root = os.path.join(stage, name)
with zipfile.ZipFile(out, "w", zipfile.ZIP_DEFLATED) as z:
    for fn in sorted(os.listdir(root)):
        info = zipfile.ZipInfo(name + "/" + fn, date_time)
        info.compress_type = zipfile.ZIP_DEFLATED
        info.external_attr = 0o644 << 16
        with open(os.path.join(root, fn), "rb") as f:
            z.writestr(info, f.read())
PY
echo "$out"
