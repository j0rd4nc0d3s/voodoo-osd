#!/bin/sh
# Checks the version resource of a proxy DLL (the strings the configuration tool
# uses to know a DLL is ours) or of voodoo-osd.exe, and the numeric version.
# Usage: tools/check-version.sh <file> <glide2x|glide3x|voodoo-osd> [version]
#   version  as given to make, e.g. 0.3.0 or 0.4.0-rc.1 (default: not checked)
set -eu

if [ "$#" -lt 2 ] || [ "$#" -gt 3 ]; then
    echo "usage: $0 <dll> <glide2x|glide3x> [version]" >&2
    exit 2
fi
case $2 in
    glide2x | glide3x | voodoo-osd) ;;
    *) echo "error: bad API '$2'" >&2; exit 2 ;;
esac

python3 -I - "$1" "$2" "${3:-}" <<'PY'
import re
import struct
import sys

dll, api, version = sys.argv[1:4]
data = open(dll, "rb").read()
failed = False


def utf16(text):
    return re.escape(text.encode("utf-16le"))


def check_string(key, value):
    global failed
    # key, its end, up to 3 bytes of padding, the value, its end
    pattern = utf16(key) + b"\x00\x00(?:\x00\x00)?" + utf16(value) + b"\x00\x00"
    if re.search(pattern, data) is None:
        print("check-version: %s: %s is not '%s'" % (dll, key, value), file=sys.stderr)
        failed = True


check_string("ProductName", "voodoo-osd")
check_string("InternalName", api)
if api == "voodoo-osd":
    check_string("OriginalFilename", "voodoo-osd.exe")
    check_string("FileDescription", "voodoo-osd configuration tool")
else:
    check_string("OriginalFilename", api + ".dll")
    check_string("FileDescription", "voodoo-osd Glide %s.x proxy" % api[5])
if version:
    check_string("FileVersion", version)
    check_string("ProductVersion", version)
    nums = [int(n) if n.isdigit() else 0 for n in re.split(r"[.+-]", version)[:3]]
    nums += [0] * (3 - len(nums)) + [0]
    # the code compares the signature too: take the one that follows the resource's key
    key = data.find("VS_VERSION_INFO".encode("utf-16le"))
    at = data.find(struct.pack("<I", 0xFEEF04BD), key) if key >= 0 else -1
    if at < 0:
        print("check-version: %s: no fixed file information" % dll, file=sys.stderr)
        failed = True
    else:
        ms, ls = struct.unpack("<II", data[at + 8:at + 16])
        if (ms >> 16, ms & 0xFFFF, ls >> 16, ls & 0xFFFF) != tuple(nums):
            print("check-version: %s: FILEVERSION is %d.%d.%d.%d, not %s" %
                  ((dll, ms >> 16, ms & 0xFFFF, ls >> 16, ls & 0xFFFF, ".".join(map(str, nums)))),
                  file=sys.stderr)
            failed = True
if failed:
    sys.exit(1)
print("check-version: %s ok" % dll)
PY
