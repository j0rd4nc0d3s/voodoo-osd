#!/bin/sh
# Checks the README translations against README.md (the English reference):
#   - the six files exist;
#   - every translation starts with <!-- translated-from: README.md sha256:<hash> -->,
#     and the hash is that of the current README.md (a stale hash is a warning;
#     with --strict, which the release workflow uses, it is an error);
#   - the language line is identical in the six files;
#   - every internal (#anchor) and relative link of the six files works, with the
#     anchors GitHub builds from each file's own headings.
# Usage: tools/check-translations.sh [--strict]
# Needs python3 (standard library only). Run it from anywhere; it works on the repository root.
set -eu

strict=0
case "${1-}" in
    "") ;;
    --strict) strict=1 ;;
    *) echo "usage: $0 [--strict]" >&2; exit 2 ;;
esac

cd "$(dirname "$0")/.."
exec python3 -I - "$strict" <<'PY'
import hashlib
import os
import re
import sys

strict = sys.argv[1] == "1"
ci = os.environ.get("GITHUB_ACTIONS") == "true"

MAIN = "README.md"
TRANSLATIONS = ["README.es.md", "README.fr.md", "README.de.md", "README.it.md", "README.nl.md"]
LANG_START = '<p align="center"><a href="README.md">English</a>'
HASH_RE = re.compile(r"^<!-- translated-from: README\.md sha256:([0-9a-f]{64}) -->$")

errors = 0
warnings = 0


def report(kind, path, line, msg):
    global errors, warnings
    if kind == "error":
        errors += 1
    else:
        warnings += 1
    if ci:
        print("::%s file=%s,line=%d::%s" % (kind, path, line, msg))
    else:
        print("%s: %s:%d: %s" % (kind, path, line, msg), file=sys.stderr)


def read_lines(path):
    with open(path, "rb") as f:
        data = f.read()
    return data, data.decode("utf-8").split("\n")


def strip_fences(lines):
    """Yield (number, text, in_fence)."""
    fence = None
    for n, text in enumerate(lines, 1):
        m = re.match(r"^\s{0,3}(`{3,}|~{3,})", text)
        if m:
            mark = m.group(1)
            if fence is None:
                fence = mark[0] * 3
                yield n, text, True
                continue
            if mark[0] == fence[0] and len(mark) >= 3 and text.strip().strip(mark[0]) == "":
                fence = None
                yield n, text, True
                continue
        yield n, text, fence is not None


def slug(heading):
    s = re.sub(r"\[([^\]]*)\]\([^)]*\)", r"\1", heading)   # links: keep the text
    s = re.sub(r"<[^>]+>", "", s)                           # html tags
    s = s.replace("`", "").replace("*", "")
    s = s.strip().lower()
    s = re.sub(r"[^\w\- ]", "", s)                          # punctuation (Unicode letters stay)
    return s.replace(" ", "-")


def anchors_of(lines):
    found = set()
    count = {}
    for n, text, in_fence in strip_fences(lines):
        if in_fence:
            continue
        m = re.match(r"^ {0,3}#{1,6}\s+(.*?)\s*#*\s*$", text)
        if m:
            base = slug(m.group(1))
            k = count.get(base, 0)
            count[base] = k + 1
            found.add(base if k == 0 else "%s-%d" % (base, k))
        for a in re.findall(r'\b(?:id|name)="([^"]+)"', text):
            found.add(a)
    return found


def links_of(lines):
    out = []
    for n, text, in_fence in strip_fences(lines):
        if in_fence:
            continue
        no_code = re.sub(r"`[^`]*`", "", text)
        for t in re.findall(r"\]\(\s*<?([^)\s>]+)>?(?:\s+\"[^\"]*\")?\s*\)", no_code):
            out.append((n, t))
        for t in re.findall(r'\b(?:href|src)="([^"]+)"', no_code):
            out.append((n, t))
    return out


# --- the six files exist --------------------------------------------------
files = [MAIN] + TRANSLATIONS
content = {}
for f in files:
    if not os.path.isfile(f):
        report("error", f, 1, "missing: README.md and its five translations must all exist")
        continue
    content[f] = read_lines(f)

if MAIN in content:
    current = hashlib.sha256(content[MAIN][0]).hexdigest()
else:
    current = None

# --- hash line ---------------------------------------------------------------
for f in TRANSLATIONS:
    if f not in content:
        continue
    first = content[f][1][0]
    m = HASH_RE.match(first)
    if not m:
        report("error", f, 1, "the first line must be <!-- translated-from: README.md sha256:<hash of README.md> -->")
    elif current is not None and m.group(1) != current:
        report("error" if strict else "warning", f, 1,
               "translated from an older README.md (%s...): update the translation, or say in the PR that it is pending; "
               "then set the hash to %s" % (m.group(1)[:12], current))

# --- language line -----------------------------------------------------------
lang_lines = {}
for f in files:
    if f not in content:
        continue
    hits = [l for l in content[f][1] if l.startswith(LANG_START)]
    if len(hits) != 1:
        report("error", f, 1, "the language line (English · Español · ...) must appear exactly once, found %d" % len(hits))
    else:
        lang_lines[f] = hits[0]
if MAIN in lang_lines:
    for f in TRANSLATIONS:
        if f in lang_lines and lang_lines[f] != lang_lines[MAIN]:
            report("error", f, 1, "the language line differs from the one in README.md")

# --- links ---------------------------------------------------------------------
anchor_cache = {}


def anchors(path):
    if path not in anchor_cache:
        if path in content:
            lines = content[path][1]
        else:
            try:
                lines = read_lines(path)[1]
            except (OSError, UnicodeDecodeError):
                lines = []
        anchor_cache[path] = anchors_of(lines)
    return anchor_cache[path]


for f in files:
    if f not in content:
        continue
    base = os.path.dirname(f)
    for n, target in links_of(content[f][1]):
        if re.match(r"^[a-zA-Z][a-zA-Z0-9+.-]*:", target):
            continue                                        # http:, https:, mailto: ...
        path, _, frag = target.partition("#")
        if path == "":
            dest = f
        else:
            dest = os.path.normpath(os.path.join(base, path))
            if dest.startswith("..") or os.path.isabs(dest):
                report("error", f, n, "link leaves the repository: %s" % target)
                continue
            if not os.path.exists(dest):
                report("error", f, n, "broken link, no such file: %s" % target)
                continue
        if frag:
            if not (os.path.isfile(dest) and dest.endswith(".md")):
                report("error", f, n, "anchor on something that is not a Markdown file: %s" % target)
            elif frag not in anchors(dest):
                report("error", f, n, "broken anchor #%s in %s" % (frag, dest))

if errors:
    print("check-translations: %d error(s), %d warning(s)" % (errors, warnings), file=sys.stderr)
    sys.exit(1)
print("check-translations: ok (%d warning(s))" % warnings)
PY
