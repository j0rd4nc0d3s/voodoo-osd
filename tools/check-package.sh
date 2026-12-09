#!/bin/sh
# Checks a release zip: exactly the expected files, and the DLLs and the tool in it
# are byte for byte the ones of dist/ (what the version checks and CI looked at).
# Usage: tools/check-package.sh <zip> [dist-folder]
set -eu

if [ "$#" -lt 1 ] || [ "$#" -gt 2 ]; then
    echo "usage: $0 <zip> [dist-folder]" >&2
    exit 2
fi
python3 -I - "$1" "${2:-dist}" <<'PY'
import os
import sys
import zipfile

zip_path, dist = sys.argv[1:3]
name = os.path.basename(zip_path)[:-4]
want = {"glide2x.dll", "glide3x.dll", "voodoo-osd.exe", "glideovl.ini", "LICENSE",
        "THIRD_PARTY_NOTICES", "README.txt"}
failed = False
with zipfile.ZipFile(zip_path) as z:
    have = set()
    for info in z.infolist():
        if not info.filename.startswith(name + "/") or info.filename.count("/") != 1:
            print("check-package: unexpected entry %s" % info.filename, file=sys.stderr)
            failed = True
            continue
        have.add(info.filename.split("/", 1)[1])
    if have != want:
        print("check-package: files are %s, expected %s" % (sorted(have), sorted(want)), file=sys.stderr)
        failed = True
    for f in ("glide2x.dll", "glide3x.dll", "voodoo-osd.exe"):
        inside = z.read(name + "/" + f) if f in have else None
        with open(os.path.join(dist, f), "rb") as d:
            if inside != d.read():
                print("check-package: %s in the zip is not the one in %s" % (f, dist), file=sys.stderr)
                failed = True
    if "voodoo-osd.exe" in have and not z.read(name + "/voodoo-osd.exe").startswith(b"MZ"):
        print("check-package: voodoo-osd.exe is not an executable", file=sys.stderr)
        failed = True
if failed:
    sys.exit(1)
print("check-package: %s ok" % os.path.basename(zip_path))
PY
