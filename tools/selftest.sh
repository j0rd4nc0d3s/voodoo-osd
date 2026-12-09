#!/bin/sh
# End-to-end test of the proxy with a fake Glide, under Wine (i386). No 3dfx hardware.
# Usage: tools/selftest.sh [--update-reference]
# Needs: WATCOM set and $WATCOM/binl64 in PATH, the Glide headers
# (tools/fetch-glide-headers.sh), wine with 32-bit support.
set -eu

update=0
case "${1:-}" in
    "") ;;
    --update-reference) update=1 ;;
    *) echo "usage: $0 [--update-reference]" >&2; exit 2 ;;
esac

cd "$(dirname "$0")/.."
root=$(pwd)
out=$root/build/selftest
ref=$root/selftest/reference

: "${WATCOM:?WATCOM is not set; see CONTRIBUTING.md}"
command -v wine >/dev/null || { echo "error: wine not found; see CONTRIBUTING.md" >&2; exit 2; }
command -v winepath >/dev/null || { echo "error: winepath not found" >&2; exit 2; }

echo "== build"
make --no-print-directory CPU=6r all >/dev/null
tools/check-version.sh build/6r/glide2x.dll glide2x dev >/dev/null
tools/check-version.sh build/6r/glide3x.dll glide3x dev >/dev/null
mkdir -p "$out"
# build_fake <name> <export list> <version minor> [2|3|wrapper]: a fake "real"
# DLL that exports exactly that list, and the test game that goes with it.
build_fake() {
    v=$out/$1
    mkdir -p "$v"
    api=${4:-2}
    defs=""
    inc=third_party/glide2x/sst1
    impl=selftest/implemented.lst
    full=src/exports.lst
    major=2
    case $api in
        3) defs="-dFK_GLIDE3"; inc=third_party/glide3x/h5; impl=selftest/implemented3.lst
           full=src/exports3.lst; major=3 ;;
        wrapper) defs="-dFK_WRAPPER" ;;
    esac
    awk -v mode=asm -v partial=1 -f selftest/gen-fake.awk "$impl" "$2" > "$v/fake_stubs.asm"
    awk -v mode=table -v partial=1 -f selftest/gen-fake.awk "$impl" "$2" > "$v/fake_table.h"
    {
        echo "static const struct { const char *name; unsigned argbytes; } fk_missing[] = {"
        LC_ALL=C sort -u "$2" | LC_ALL=C comm -13 - "$full" |
            awk -F@ '{ printf "    { \"%s\", %d },\n", $0, $NF }'
        echo "    { 0, 0 }"
        echo "};"
    } > "$v/fake_missing.h"
    # shellcheck disable=SC2086
    wcc386 $cflags $defs -i="$inc" -i="$v" -fo="$v/fakeglide.obj" selftest/fakeglide.c
    wasm -zq -fo="$v/fake_stubs.obj" "$v/fake_stubs.asm"
    wrc -q -r -bt=nt -dFK_MAJOR="$major" -dFK_MINOR="$3" -i="$WATCOM/h" -i="$WATCOM/h/nt" \
        -fo="$v/fakeglide.res" selftest/fakeglide.rc
    {
        echo "system nt_dll"
        echo "option quiet, nodefaultlibs, start='_DllEntry@12'"
        echo "option resource=$v/fakeglide.res"
        echo "libpath $WATCOM/lib386/nt"
        echo "libpath $WATCOM/lib386"
        echo "library kernel32"
        echo "file $v/fakeglide.obj"
        echo "file $v/fake_stubs.obj"
        awk -v mode=lnk -f tools/gen-exports.awk "$2"
        echo "name $v/fakeglide.dll"
    } > "$v/fakeglide.lnk"
    wlink @"$v/fakeglide.lnk"
    # shellcheck disable=SC2086
    wcc386 $cflags $defs -i="$inc" -i="$v" -fo="$v/fakegame.obj" selftest/fakegame.c
    wlink system nt option quiet, nodefaultlibs, start="'_start@0'" \
        libpath "$WATCOM/lib386/nt" libpath "$WATCOM/lib386" library kernel32, user32 \
        file "$v/fakegame.obj" name "$v/fakegame.exe"
    tools/check-exports.sh "$v/fakeglide.dll" "$2"
}
cflags="-zq -bt=nt -6r -ox -s -zl -wx -we -i=selftest -i=$WATCOM/h -i=$WATCOM/h/nt"
build_fake union src/exports.lst 99
build_fake sst1 exports/sst1.glide2x.lst 48
build_fake rush exports/rush-single.glide2x.lst 48
build_fake cvg exports/cvg.glide2x.lst 56
build_fake banshee exports/h3-banshee.glide2x.lst 61
build_fake voodoo3 exports/h3-voodoo3.glide2x.lst 61
build_fake h5 exports/h5.glide2x.lst 61
build_fake wrapper exports/h5.glide2x.lst 61 wrapper
build_fake g3-union src/exports3.lst 99 3
build_fake g3-cvg exports/cvg.glide3x.lst 3 3
build_fake g3-banshee exports/h3-banshee.glide3x.lst 10 3
build_fake g3-voodoo3 exports/h3-voodoo3.glide3x.lst 10 3
build_fake g3-h5 exports/h5.glide3x.lst 10 3

# The proxy must not use the FPU: it would be the game's (control word, stack).
tab=$(printf '\t')
for obj in build/6r/g[23]/*.obj; do
    # wdis puts a tab between the bytes of an instruction and its mnemonic
    if wdis "$obj" | grep -Eq "^[0-9A-F]{4} +[0-9A-F ]+$tab+f[a-z0-9]+($tab|\$)"; then
        echo "error: x87 instructions in $obj" >&2
        exit 1
    fi
done

tmp=$(mktemp -d)
cleanup() {
    wineserver -k 2>/dev/null || true
    rm -rf "$tmp"
}
trap cleanup EXIT INT TERM
export WINEPREFIX="$tmp/prefix" WINEDEBUG=-all WINEDLLOVERRIDES="mscoree,mshtml="
echo "== wine prefix"
wine wineboot -i >/dev/null 2>&1 || { echo "error: cannot create a Wine prefix" >&2; exit 2; }

# pci <device id>|none: what the registry of the Wine prefix says is installed.
# By default a Voodoo2 (0002), which Glide 2 itself reports as a Voodoo.
pci_key='HKLM\SYSTEM\CurrentControlSet\Enum\PCI'
pci() {
    for d in 0001 0002 0003 0005 0009; do
        wine reg delete "$pci_key\VEN_121A&DEV_$d" /f >/dev/null 2>&1 || true
    done
    [ "$1" = none ] ||
        wine reg add "$pci_key\VEN_121A&DEV_$1" /f >/dev/null 2>&1 ||
        { echo "error: cannot write the test registry key" >&2; exit 2; }
}
pci 0002

# The configuration tool: its own tests (comments kept, only changed keys written,
# what the proxy reads is what was set) and the pictures of its preview.
echo "== tool"
tool=$out/tool
rm -rf "$tool"
mkdir -p "$tool/pkg" "$tool/foreign" "$tool/exes"
cp build/6r/glide2x.dll build/6r/glide3x.dll glideovl.ini "$tool/pkg/"   # what the release zip holds
cp "$out/union/fakeglide.dll" "$tool/foreign/glide2x.dll"                # a DLL that is not ours
cp "$out/union/fakegame.exe" "$tool/exes/fakegame2.exe"
cp "$out/g3-union/fakegame.exe" "$tool/exes/fakegame3.exe"
tools/check-version.sh build/6r/glide2x.dll glide2x dev >/dev/null
status=0
wine build/6r/voodoo-osd.exe /selftest "$(winepath -w "$tool")" || status=$?
cat "$tool/selftest.txt" 2>/dev/null || true
if [ "$status" -ne 0 ]; then
    echo "error: voodoo-osd.exe /selftest failed (exit status $status)" >&2
    exit 1
fi
# The window, driven with the messages a mouse would send: the buttons and the profile list.
gui="$tool/gui"
mkdir -p "$gui/games/Test Game"
cp build/6r/voodoo-osd.exe glideovl.ini "$gui/"
printf '[overlay]\r\ncorner=bl\r\n' > "$gui/games/Test Game/glideovl.ini"
printf '[installed]\r\ncount=1\r\ndir1=%s\r\n' "$(winepath -w "$gui/games/Test Game")" > "$gui/voodoo-osd.ini"
status=0
(cd "$gui" && timeout 60 wine voodoo-osd.exe /guitest) || status=$?
cat "$gui/selftest.txt" 2>/dev/null || true
if [ "$status" -ne 0 ]; then
    echo "error: voodoo-osd.exe /guitest failed (exit status $status)" >&2
    exit 1
fi
# The window opens and stays open on each tab (the person closes it, not a crash).
for page in 0 1 2 3; do
    status=0
    timeout 5 wine build/6r/voodoo-osd.exe /tab "$page" || status=$?
    if [ "$status" -ne 124 ]; then
        echo "error: voodoo-osd.exe /tab $page ended by itself (exit status $status)" >&2
        exit 1
    fi
done
# The preview must not change by accident: compare the pictures by checksum.
(cd "$tool" && sha256sum preview-*.bmp) > "$tool/preview.sha256"
if [ "$update" -eq 1 ]; then
    cp "$tool/preview.sha256" "$ref/tool-preview.sha256"
    echo "updated selftest/reference/tool-preview.sha256"
elif ! cmp -s "$tool/preview.sha256" "$ref/tool-preview.sha256"; then
    mkdir -p "$out/failed"
    cp "$tool"/preview-*.bmp "$out/failed/" 2>/dev/null || true
    echo "error: the preview pictures differ from selftest/reference/tool-preview.sha256" >&2
    echo "(got: build/selftest/failed/preview-*.bmp; run with --update-reference if intended)" >&2
    exit 1
fi
# What the tool wrote for the fake game, as lines for run_game.
tool_ini=$(awk '/^\[/ { next } { sub(/\r$/, ""); printf "%s\\r\\n", $0 }' "$tool/game/glideovl.ini")

failed=0
fake=union
fail() { echo "FAIL [$scenario]: $*" >&2; failed=1; }

# run_game <scenario> <overlay INI lines> [VAR=value ...]
run_game() {
    scenario=$1
    ini=$2
    shift 2
    dir=$tmp/$scenario
    mkdir -p "$dir/real"
    cp "build/6r/glide2x.dll" "$out/$fake/fakegame.exe" "$dir/"
    cp "$out/$fake/fakeglide.dll" "$dir/real/glide2x.dll"
    printf '[general]\r\nlog=1\r\nreal_dll=%s\r\n[overlay]\r\n' \
        "$(winepath -w "$dir/real/glide2x.dll")" > "$dir/glideovl.ini"
    printf '%b' "$ini" >> "$dir/glideovl.ini"
    echo "== $scenario"
    status=0
    (cd "$dir" && env "$@" timeout 120 wine fakegame.exe) || status=$?
    [ "$status" -eq 0 ] || fail "fakegame exit status $status"
    touch "$dir/glideovl.log" "$dir/fake.txt"
}

log_has() { grep -qF "$1" "$dir/glideovl.log" || fail "log lacks '$1'"; }
stat_of() { awk -v k="$1" '$1 == k { print $2 }' "$dir/fake.txt"; }
stat_is() { v=$(stat_of "$1"); [ "$v" = "$2" ] || fail "$1 = '$v', expected $2"; }
stat_gt0() { v=$(stat_of "$1"); [ "${v:-0}" -gt 0 ] || fail "$1 = '$v', expected > 0"; }

healthy_start() {
    log_has "real glide2x: "
    log_has "exports forwarded: $(grep -c . src/exports.lst)"
    log_has "exports missing: 0"
}

# The calls the game makes must reach the "real" DLL one to one.
forwarded() {
    stat_is init 1
    stat_is query 1
    stat_is select 1
    stat_is winopen 1
    stat_is winclose 1
    stat_is swap "$1"
    stat_is clear "$1"
    stat_is texmipmap 1
    stat_is texlevel 1
    stat_is stubcalls "$(($(grep -c . src/exports.lst) - $(grep -c . selftest/implemented.lst)))"
}

same_image() {
    if [ "$update" -eq 1 ]; then
        mkdir -p "$ref"
        cp "$dir/fake.bmp" "$ref/$1"
        echo "updated selftest/reference/$1"
    elif ! cmp -s "$dir/fake.bmp" "$ref/$1"; then
        mkdir -p "$out/failed"
        cp "$dir/fake.bmp" "$out/failed/$1" 2>/dev/null || true
        fail "image differs from selftest/reference/$1 (got: build/selftest/failed/$1)"
    fi
}

# Only lines whose content does not depend on timing or on the machine.
fixed='fps=0\r\nframetime=0\r\nram=0\r\ninfo=1\r\nresolution=1\r\nmemory=1\r\n'
# 80 frames x 10 ms: longer than the 500 ms the overlay needs to show its first text.
timing="SELFTEST_FRAMES=80 FAKEGLIDE_SWAP_US=10000"

# drawn_with <glide|lfb>: the log and the counters say which renderer did the work.
drawn_with() {
    log_has "overlay: renderer $1"
    stat_is bad_triangles 0
    if [ "$1" = glide ]; then
        stat_gt0 triangles
        stat_is lock 0
        # the game asks for the state twice per frame and never sets it
        g=$(stat_of getstate)
        n=$(stat_of swap)
        stat_is setstate "$((${g:-0} - 2 * ${n:-0}))"
        v=$(stat_of max_triangles_per_frame)
        [ "${v:-99999}" -le 6144 ] || fail "$v triangles in one frame, the limit is 6144"
    else
        stat_gt0 lock
        stat_is unlock "$(stat_of lock)"
        stat_is triangles 0
        stat_is setstate 0
    fi
    stat_gt0 pixels_in_corner
    stat_is pixels_elsewhere 0
}

# Both renderers and both origins must produce the very same picture.
for renderer in glide lfb; do
    for origin in 0 1 2; do
        for sli in 0 1; do
            # shellcheck disable=SC2086
            run_game "$renderer-sli$sli-origin$origin" "${fixed}renderer=$renderer\r\n" \
                $timing "FAKEGLIDE_SLI=$sli" "SELFTEST_ORIGIN=$origin"
            healthy_start
            log_has "overlay: real Glide version 2.99.0.1"
            log_has "overlay: hooks installed"
            forwarded 80
            drawn_with "$renderer"
            same_image "bg-$renderer-sli$sli.bmp"
        done
    done
done

# Corners and sizes without background: one reference for both renderers and origins.
plain="${fixed}background=0\r\n"
corner_no=0
for corner in tl tr bl br; do
    for size in 100 200; do
        for renderer in glide lfb; do
            for origin in 0 1; do
                # shellcheck disable=SC2086
                run_game "$corner-$size-$renderer-origin$origin" \
                    "${plain}renderer=$renderer\r\ncorner=$corner\r\nsize=$size\r\n" \
                    $timing "FAKEGLIDE_CORNER=$corner_no" "SELFTEST_ORIGIN=$origin"
                drawn_with "$renderer"
                same_image "$corner-$size.bmp"
            done
        done
    done
    corner_no=$((corner_no + 1))
done

# With background (blended by glide, stippled by lfb), far corner, color and margin.
# The same picture from a glideovl.ini written by the tool.
# shellcheck disable=SC2086
run_game "tool-bg-glide-br" "$tool_ini" $timing FAKEGLIDE_CORNER=3
drawn_with glide
same_image "bg-glide-br-yellow.bmp"

for renderer in glide lfb; do
    # shellcheck disable=SC2086
    run_game "bg-$renderer-br" \
        "${fixed}renderer=$renderer\r\ncorner=br\r\ncolor=yellow\r\nmargin=16\r\n" \
        $timing FAKEGLIDE_CORNER=3
    drawn_with "$renderer"
    same_image "bg-$renderer-br-yellow.bmp"

    # automatic size at 1024x768 is 200%
    # shellcheck disable=SC2086
    run_game "auto-1024-$renderer" "${plain}renderer=$renderer\r\n" $timing SELFTEST_RES=1
    drawn_with "$renderer"
    same_image "auto-1024.bmp"

    # a resolution change: the layout follows the new screen, nothing is left behind
    # shellcheck disable=SC2086
    run_game "reopen-$renderer" "${plain}renderer=$renderer\r\ncorner=br\r\n" \
        SELFTEST_FRAMES=200 FAKEGLIDE_SWAP_US=10000 SELFTEST_REOPEN=1 FAKEGLIDE_CORNER=3
    stat_is winopen 2
    stat_is bad_triangles 0
    stat_gt0 pixels_in_corner
    stat_is pixels_elsewhere 0
    same_image "reopen-br-1024.bmp"
done

# auto (the default) is glide
# shellcheck disable=SC2086
run_game renderer-default "$fixed" $timing
drawn_with glide

# shellcheck disable=SC2086
run_game all-lines 'info=1\r\nresolution=1\r\nmemory=1\r\nram=1\r\n' $timing
healthy_start
stat_gt0 pixels_in_corner
stat_is pixels_elsewhere 0

# shellcheck disable=SC2086
run_game passthrough 'enabled=0\r\n' $timing
healthy_start
log_has "overlay: disabled in INI (pure pass-through)"
forwarded 80
stat_is lock 0
stat_is unlock 0
stat_is pixels_in_corner 0
stat_is pixels_elsewhere 0

# A/B: swap = 10 ms, every overlay lock = 3 ms more, so the cost must come out near
# 3 ms/frame. The bounds are wide because CI machines are noisy.
ab="SELFTEST_FRAMES=300 FAKEGLIDE_SWAP_US=10000 FAKEGLIDE_LOCK_US=3000"
ab_ini="${fixed}renderer=lfb\r\n"
cost_between() {
    v=$(tr -d '\r' < "$dir/glideovl.log" | sed -n 's/^ab overlay cost: +\([0-9.]*\) ms.*/\1/p')
    awk -v v="${v:-0}" -v lo="$1" -v hi="$2" 'BEGIN { exit !(v >= lo && v <= hi) }' ||
        fail "overlay cost '$v' ms/frame, expected $1..$2"
}

# one toggle: ends in measure-only mode, with nothing on screen
# shellcheck disable=SC2086
run_game ab-off "$ab_ini" $ab SELFTEST_AB1=150
forwarded 300
log_has "ab segment 1 (overlay): "
log_has "ab segment 2 (measure only): "
log_has "ab total (overlay): "
log_has "ab total (measure only): "
cost_between 2.0 6.0
stat_is pixels_in_corner 0
v=$(stat_of lock)
[ "${v:-300}" -lt 150 ] || fail "lock = '$v': the overlay kept drawing in measure-only mode"

# two toggles: back to drawing
# shellcheck disable=SC2086
run_game ab-on-again "$ab_ini" $ab SELFTEST_AB1=120 SELFTEST_AB2=210
log_has "ab segment 3 (overlay): "
cost_between 2.0 6.0
same_image "bg-lfb-sli0.bmp"

# session statistics, with the optional line on screen
run_game stats '[stats]\r\nskip_seconds=0\r\nshow=1\r\n' SELFTEST_FRAMES=300 FAKEGLIDE_SWAP_US=10000
log_has "cpu: "
log_has "cpu: MHz, about "
for line in "session AVG FPS: " "session 1% LOW FPS: " "session 0.1% LOW FPS: " \
    "session MAX FPS (best second): " "session MIN FPS (worst second): "; do
    log_has "$line"
done
stat_is pixels_elsewhere 0

# without Shift+1 the log says nothing about A/B
# shellcheck disable=SC2086
run_game ab-unused "$fixed" $timing
if grep -q '^ab ' "$dir/glideovl.log"; then fail "A/B lines without pressing Shift+1"; fi

# ---- output folders ----
# wpath <unix path>: the Windows path, with the backslashes doubled for printf %b
wpath() { winepath -w "$1" | sed 's/\\/\\\\/g'; }

# shellcheck disable=SC2086
run_game output-default "$fixed" $timing
[ -d "$dir/voodoo-osd/Benchmarks" ] || fail "no default benchmarks folder"
[ -d "$dir/voodoo-osd/Screenshots" ] || fail "no default screenshots folder"
v=$(find "$dir/voodoo-osd" -type f | wc -l)
[ "$v" -eq 0 ] || fail "$v files left in the output folders"

# shellcheck disable=SC2086
run_game output-custom \
    "${fixed}[output]\r\nbenchmarks_dir=$(wpath "$tmp/my bench/a")\r\nscreenshots_dir=$(wpath "$tmp/shots")\r\n" \
    $timing
[ -d "$tmp/my bench/a" ] || fail "configured benchmarks folder not created"
[ -d "$tmp/shots" ] || fail "configured screenshots folder not created"
[ ! -d "$dir/voodoo-osd" ] || fail "default folders created although both are configured"

# shellcheck disable=SC2086
run_game output-invalid \
    "${fixed}[output]\r\nbenchmarks_dir=C:\\\\windows\\\\vo\r\nscreenshots_dir=..\\\\shots\r\n" \
    $timing
log_has "output: invalid value, using the default for benchmarks_dir"
log_has "output: reason: inside the Windows or system folder"
log_has "output: invalid value, using the default for screenshots_dir"
[ ! -e "$WINEPREFIX/drive_c/windows/vo" ] || fail "a folder was made inside C:\\windows"
[ -d "$dir/voodoo-osd/Benchmarks" ] || fail "no fallback benchmarks folder"
[ -d "$dir/voodoo-osd/Screenshots" ] || fail "no fallback screenshots folder"

# shellcheck disable=SC2086
run_game output-disabled 'enabled=0\r\n' $timing
[ ! -d "$dir/voodoo-osd" ] || fail "folders created in pass-through mode"

# ---- benchmark recording ----
# check_bench <folder>: one CSV and one summary that agree with each other
check_bench() {
    csv=$(find "$1" -name 'fakegame_*_frametimes.csv')
    txt=$(find "$1" -name 'fakegame_*_summary.txt')
    if [ ! -f "$csv" ] || [ ! -f "$txt" ]; then
        fail "expected one CSV and one summary in $1"
        return
    fi
    [ "$(head -n 1 "$csv" | tr -d '\r')" = "Frame, Time (ms)" ] || fail "wrong CSV header"
    [ "$(sed -n 2p "$csv" | tr -d '\r')" = "1, 0.000" ] || fail "the CSV does not start at 0"
    n=$(($(wc -l < "$csv") - 2))
    tr -d '\r' < "$txt" | grep -qx "Frames: $n" || fail "the summary does not say $n frames"
    # 10 ms per frame
    tr -d '\r' < "$csv" | awk -F', ' -v n="$n" 'END { a = $2 / n; exit !(a >= 9.5 && a <= 16) }' ||
        fail "average frame time in the CSV is not ~10 ms"
    for line in "Game: fakegame" "Glide: 2.99.0.1 (glide2x)" "Resolution: 640X480" \
        "CPU: " "OS: Windows" "1% LOW FPS: " "Worst frame ms: "; do
        grep -qF "$line" "$txt" || fail "summary lacks '$line'"
    done
}

bench_out=$tmp/bench-out
# shellcheck disable=SC2086
run_game bench "${fixed}[output]\r\nbenchmarks_dir=$(wpath "$bench_out")\r\n" \
    SELFTEST_FRAMES=500 FAKEGLIDE_SWAP_US=10000 SELFTEST_BENCH1=50 SELFTEST_BENCH2=420
check_bench "$bench_out"
log_has "benchmark: saved "
stat_is pixels_elsewhere 0

# still recording when the game closes
# shellcheck disable=SC2086
run_game bench-close "$fixed" SELFTEST_FRAMES=400 FAKEGLIDE_SWAP_US=10000 SELFTEST_BENCH1=50
check_bench "$dir/voodoo-osd/Benchmarks"

# ---- screenshots ----
# the_shot <folder> <extension>: the only picture there
the_shot() { find "$1" -name "fakegame_*.$2" 2>/dev/null | head -n 1; }
# picture <folder> <extension> <pattern16|pattern32|blue> <gamma>: every pixel
picture() {
    file=$(the_shot "$1" "$2")
    if [ -z "$file" ]; then
        fail "no .$2 screenshot in $1"
    else
        python3 -I tests/image_check.py --shot "$file" "$3" "$4" || fail "wrong picture $file"
    fi
}
shots="SELFTEST_FRAMES=200 FAKEGLIDE_SWAP_US=10000 SELFTEST_SHOT=100"
shot_dir=$tmp/shots-out

# nothing sets the gamma: 1.3, PNG, in the configured folder
# shellcheck disable=SC2086
run_game shot-png "${fixed}[output]\r\nscreenshots_dir=$(wpath "$shot_dir")\r\n[screenshot]\r\nformat=png\r\n" \
    $shots FAKEGLIDE_PATTERN=1
picture "$shot_dir" png pattern16 1.3
log_has "screenshot: saved "
log_has "screenshot: the driver's, gamma 1.300 1.300 1.300"

# the game sets 1.7
# shellcheck disable=SC2086
run_game shot-game-gamma "$fixed" $shots FAKEGLIDE_PATTERN=1 SELFTEST_GAMMA=1
picture "$dir/voodoo-osd/Screenshots" bmp pattern16 1.7
log_has "screenshot: set by the game"

# forced to 1.0: the raw frame buffer
# shellcheck disable=SC2086
run_game shot-raw "${fixed}[screenshot]\r\ngamma=1.0\r\n" $shots FAKEGLIDE_PATTERN=1 SELFTEST_GAMMA=1
picture "$dir/voodoo-osd/Screenshots" bmp pattern16 1.0

# a driver setting in the environment
# shellcheck disable=SC2086
run_game shot-env "$fixed" $shots FAKEGLIDE_PATTERN=1 SSTV2_GAMMA=2.2
picture "$dir/voodoo-osd/Screenshots" bmp pattern16 2.2

# clean by default: the overlay is on screen but not in the picture
# shellcheck disable=SC2086
run_game shot-clean "$fixed" $shots
picture "$dir/voodoo-osd/Screenshots" bmp blue 1.0
stat_gt0 pixels_in_corner

# include_overlay=1: now it is
# shellcheck disable=SC2086
run_game shot-overlay "${fixed}[screenshot]\r\ninclude_overlay=1\r\n" $shots
file=$(the_shot "$dir/voodoo-osd/Screenshots" bmp)
if [ -z "$file" ]; then
    fail "no screenshot with the overlay"
elif python3 -I tests/image_check.py --shot "$file" blue 1.0 >/dev/null 2>&1; then
    fail "the overlay is missing from the picture"
fi

# ---- every Glide 2.x family ----
# family <scenario> <fake build> <version> <card line> <export list> [VAR=value ...]
family() {
    name=$1
    fake=$2
    version=$3
    card=$4
    list=$5
    shift 5
    # shellcheck disable=SC2086
    run_game "$name" "$fixed" $timing "$@"
    log_has "overlay: real Glide version 2.$version.0.1"
    log_has "overlay: card $card"
    log_has "exports forwarded: $(grep -c . "$list")"
    log_has "exports missing: $(($(grep -c . src/exports.lst) - $(grep -c . "$list")))"
    for m in $(LC_ALL=C comm -13 "$list" src/exports.lst); do
        log_has "missing export (stub returns 0): $m"
    done
    drawn_with glide
}
pci 0001
family v1 sst1 48 "VOODOO 4MB SLI OFF" exports/sst1.glide2x.lst FAKEGLIDE_FAMILY=1
family v1-sli sst1 48 "2X VOODOO 4MB SLI" exports/sst1.glide2x.lst FAKEGLIDE_FAMILY=1 FAKEGLIDE_SLI=1
family rush rush 48 "VOODOO RUSH 6MB" exports/rush-single.glide2x.lst FAKEGLIDE_FAMILY=2
pci 0002
family v2 cvg 56 "VOODOO2 12MB SLI OFF" exports/cvg.glide2x.lst
family v2-sli cvg 56 "2X VOODOO2 12MB SLI" exports/cvg.glide2x.lst FAKEGLIDE_SLI=1
family v2-second-board cvg 56 "VOODOO2 12MB SLI OFF BOARD 2/2" exports/cvg.glide2x.lst \
    FAKEGLIDE_BOARDS=2 SELFTEST_BOARD=1
pci 0003
family banshee banshee 61 "BANSHEE UMA" exports/h3-banshee.glide2x.lst FAKEGLIDE_FAMILY=3
pci 0005
family voodoo3 voodoo3 61 "VOODOO3 UMA" exports/h3-voodoo3.glide2x.lst FAKEGLIDE_FAMILY=3
pci 0009
family vsa100 h5 61 "VOODOO4/5 UMA" exports/h5.glide2x.lst FAKEGLIDE_FAMILY=3
pci none
family unknown-uma h5 61 "BANSHEE OR LATER UMA" exports/h5.glide2x.lst FAKEGLIDE_FAMILY=3
# nothing on the PCI bus to go by: the name Glide gives
family v2-no-pci cvg 56 "VOODOO 12MB SLI OFF" exports/cvg.glide2x.lst
pci 0002

# ---- Glide 3.x ----
# run_game3 <scenario> <overlay INI lines> [VAR=value ...]; 'fake' names a g3 build
run_game3() {
    scenario=$1
    ini=$2
    shift 2
    dir=$tmp/$scenario
    mkdir -p "$dir/real"
    cp "build/6r/glide3x.dll" "$out/$fake/fakegame.exe" "$dir/"
    cp "$out/$fake/fakeglide.dll" "$dir/real/glide3x.dll"
    printf '[general]\r\nlog=1\r\nreal_dll3=%s\r\n[overlay]\r\n' \
        "$(winepath -w "$dir/real/glide3x.dll")" > "$dir/glideovl.ini"
    printf '%b' "$ini" >> "$dir/glideovl.ini"
    echo "== $scenario"
    status=0
    (cd "$dir" && env "$@" timeout 120 wine fakegame.exe) || status=$?
    [ "$status" -eq 0 ] || fail "fakegame exit status $status"
    touch "$dir/glideovl.log" "$dir/fake3.txt"
    mv "$dir/fake3.txt" "$dir/fake.txt"
    [ ! -f "$dir/fake3.bmp" ] || mv "$dir/fake3.bmp" "$dir/fake.bmp"
}

# family3 <scenario> <fake build> <version minor> <card line> <export list> [VAR=value ...]
family3() {
    name=$1
    fake=$2
    version=$3
    card=$4
    list=$5
    shift 5
    # shellcheck disable=SC2086
    run_game3 "$name" "$fixed" $timing "$@"
    log_has "api: glide3x"
    log_has "overlay: real Glide version 3.$version.0.1"
    log_has "overlay: card $card"
    log_has "exports forwarded: $(grep -c . "$list")"
    log_has "exports missing: $(($(grep -c . src/exports3.lst) - $(grep -c . "$list")))"
    drawn_with glide
}
family3 g3-v1 g3-cvg 3 "VOODOO 4MB SLI OFF" exports/cvg.glide3x.lst FAKEGLIDE_FAMILY=1
family3 g3-v2 g3-cvg 3 "VOODOO2 12MB SLI OFF" exports/cvg.glide3x.lst
family3 g3-v2-sli g3-cvg 3 "2X VOODOO2 12MB SLI" exports/cvg.glide3x.lst FAKEGLIDE_SLI=1
family3 g3-v2-second-board g3-cvg 3 "VOODOO2 12MB SLI OFF BOARD 2/2" exports/cvg.glide3x.lst \
    FAKEGLIDE_BOARDS=2 SELFTEST_BOARD=1
family3 g3-banshee g3-banshee 10 "BANSHEE 16MB UMA" exports/h3-banshee.glide3x.lst FAKEGLIDE_FAMILY=3
family3 g3-voodoo3 g3-voodoo3 10 "VOODOO3 16MB UMA" exports/h3-voodoo3.glide3x.lst FAKEGLIDE_FAMILY=4
family3 g3-vsa1 g3-h5 10 "VOODOO4/5 1 CHIP 32MB UMA" exports/h5.glide3x.lst FAKEGLIDE_FAMILY=5
family3 g3-vsa2 g3-h5 10 "VOODOO4/5 2 CHIPS 32MB/CHIP UMA" exports/h5.glide3x.lst \
    FAKEGLIDE_FAMILY=5 FAKEGLIDE_CHIPS=2
family3 g3-vsa4 g3-h5 10 "VOODOO4/5 4 CHIPS 32MB/CHIP UMA" exports/h5.glide3x.lst \
    FAKEGLIDE_FAMILY=5 FAKEGLIDE_CHIPS=4

# Glide 3 draws the very same picture as Glide 2, with both renderers and origins
fake=g3-union
for renderer in glide lfb; do
    for origin in 0 1; do
        # shellcheck disable=SC2086
        run_game3 "g3-picture-$renderer-origin$origin" \
            "${plain}renderer=$renderer\r\ncorner=br\r\nsize=200\r\n" \
            $timing FAKEGLIDE_CORNER=3 "SELFTEST_ORIGIN=$origin"
        drawn_with "$renderer"
        same_image g3-br-200.bmp
    done
done

# shellcheck disable=SC2086
run_game3 g3-reopen "${plain}corner=br\r\n" \
    SELFTEST_FRAMES=200 FAKEGLIDE_SWAP_US=10000 SELFTEST_REOPEN=1 FAKEGLIDE_CORNER=3
stat_is winopen 2
stat_is bad_triangles 0
stat_is pixels_elsewhere 0
same_image g3-reopen-br-1024.bmp

# shellcheck disable=SC2086
run_game3 g3-shutdown-reinit "${plain}" \
    SELFTEST_FRAMES=200 FAKEGLIDE_SWAP_US=10000 SELFTEST_SHUTDOWN=1
stat_is init 2
stat_gt0 pixels_in_corner
stat_is bad_triangles 0

# 32 bpp (GR_PIXFMT_ARGB_8888 = 5) through grSstWinOpenExt on VSA-100
fake=g3-h5
# shellcheck disable=SC2086
run_game3 g3-32bpp "$fixed" $timing FAKEGLIDE_FAMILY=5 SELFTEST_PIXFMT=5
drawn_with glide
# shellcheck disable=SC2086
run_game3 g3-32bpp-lfb "${fixed}renderer=lfb\r\n" $timing FAKEGLIDE_FAMILY=5 SELFTEST_PIXFMT=5
log_has "the LFB renderer only writes plain RGB565"
stat_is lock 0
stat_is pixels_in_corner 0

# 32 bpp on Voodoo4/5, through a read lock
fake=g3-h5
pci 0009
run_game3 shot-32bpp "${fixed}[screenshot]\r\nformat=png\r\ngamma=1.0\r\n" \
    SELFTEST_FRAMES=200 FAKEGLIDE_SWAP_US=10000 SELFTEST_SHOT=100 FAKEGLIDE_FAMILY=5 SELFTEST_PIXFMT=5
picture "$dir/voodoo-osd/Screenshots" png pattern32 1.0
pci 0002
fake=union

# ---- both proxies at once: glide2x.dll is a wrapper over glide3x.dll ----
pci 0009
scenario=wrapper
dir=$tmp/$scenario
mkdir -p "$dir/real"
cp build/6r/glide2x.dll build/6r/glide3x.dll "$out/wrapper/fakegame.exe" "$dir/"
cp "$out/wrapper/fakeglide.dll" "$dir/real/glide2x.dll"
cp "$out/g3-h5/fakeglide.dll" "$dir/real/glide3x.dll"
printf '[general]\r\nlog=1\r\nreal_dll=%s\r\nreal_dll3=%s\r\n[overlay]\r\n%b' \
    "$(winepath -w "$dir/real/glide2x.dll")" "$(winepath -w "$dir/real/glide3x.dll")" \
    "$fixed" > "$dir/glideovl.ini"
echo "== $scenario"
status=0
# shellcheck disable=SC2086
(cd "$dir" && env $timing FAKEGLIDE_FAMILY=3 timeout 120 wine fakegame.exe) || status=$?
[ "$status" -eq 0 ] || fail "fakegame exit status $status"
touch "$dir/glideovl.log" "$dir/fake.txt" "$dir/fake3.txt"
log_has "api: glide2x"
log_has "api: glide3x"
v=$(grep -c "overlay: window open, width" "$dir/glideovl.log")
[ "$v" = 1 ] || fail "$v layers opened an overlay window, expected 1"
drawn_with glide
mv "$dir/fake3.txt" "$dir/fake.txt"
stat_is swap 80
stat_is winopen 1
stat_is triangles 0
stat_is getstate 0
pci 0002

# the game restarts Glide halfway: the overlay comes back, nothing is left behind
fake=cvg
run_game shutdown-reinit "${plain}corner=br\r\n" \
    SELFTEST_FRAMES=200 FAKEGLIDE_SWAP_US=10000 SELFTEST_SHUTDOWN=1 FAKEGLIDE_CORNER=3
stat_is init 2
stat_is winopen 2
stat_is bad_triangles 0
stat_gt0 pixels_in_corner
stat_is pixels_elsewhere 0
fake=union

if [ "$failed" -ne 0 ]; then
    for log in "$tmp"/*/glideovl.log; do
        echo "---- $log" >&2
        cat "$log" >&2
    done
    echo "selftest FAILED" >&2
    exit 1
fi
echo "selftest passed"
