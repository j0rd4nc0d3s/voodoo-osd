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
mkdir -p "$out"
cflags="-zq -bt=nt -6r -ox -s -zl -wx -we -i=selftest -i=$out -i=third_party/glide2x/sst1 -i=$WATCOM/h -i=$WATCOM/h/nt"
awk -v mode=asm -f selftest/gen-fake.awk selftest/implemented.lst src/exports.lst > "$out/fake_stubs.asm"
awk -v mode=table -f selftest/gen-fake.awk selftest/implemented.lst src/exports.lst > "$out/fake_table.h"
wcc386 $cflags -fo="$out/fakeglide.obj" selftest/fakeglide.c
wasm -zq -fo="$out/fake_stubs.obj" "$out/fake_stubs.asm"
wrc -q -r -bt=nt -i="$WATCOM/h" -i="$WATCOM/h/nt" -fo="$out/fakeglide.res" selftest/fakeglide.rc
{
    echo "system nt_dll"
    echo "option quiet, nodefaultlibs, start='_DllEntry@12'"
    echo "option resource=$out/fakeglide.res"
    echo "libpath $WATCOM/lib386/nt"
    echo "libpath $WATCOM/lib386"
    echo "library kernel32"
    echo "file $out/fakeglide.obj"
    echo "file $out/fake_stubs.obj"
    awk -v mode=lnk -f tools/gen-exports.awk src/exports.lst
    echo "name $out/fakeglide.dll"
} > "$out/fakeglide.lnk"
wlink @"$out/fakeglide.lnk"
wcc386 $cflags -fo="$out/fakegame.obj" selftest/fakegame.c
wlink system nt option quiet, nodefaultlibs, start="'_start@0'" \
    libpath "$WATCOM/lib386/nt" libpath "$WATCOM/lib386" library kernel32, user32 \
    file "$out/fakegame.obj" name "$out/fakegame.exe"
tools/check-exports.sh "$out/fakeglide.dll" src/exports.lst

# The proxy must not use the FPU: it would be the game's (control word, stack).
tab=$(printf '\t')
for obj in build/6r/*.obj; do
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

failed=0
fail() { echo "FAIL [$scenario]: $*" >&2; failed=1; }

# run_game <scenario> <overlay INI lines> [VAR=value ...]
run_game() {
    scenario=$1
    ini=$2
    shift 2
    dir=$tmp/$scenario
    mkdir -p "$dir/real"
    cp "build/6r/glide2x.dll" "$out/fakegame.exe" "$dir/"
    cp "$out/fakeglide.dll" "$dir/real/glide2x.dll"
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
fixed='fps=0\r\nframetime=0\r\nram=0\r\n'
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
        [ "${v:-99999}" -le 4096 ] || fail "$v triangles in one frame, the limit is 4096"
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
run_game all-lines "" $timing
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

# without Shift+1 the log says nothing about A/B
# shellcheck disable=SC2086
run_game ab-unused "$fixed" $timing
if grep -q '^ab ' "$dir/glideovl.log"; then fail "A/B lines without pressing Shift+1"; fi

if [ "$failed" -ne 0 ]; then
    for log in "$tmp"/*/glideovl.log; do
        echo "---- $log" >&2
        cat "$log" >&2
    done
    echo "selftest FAILED" >&2
    exit 1
fi
echo "selftest passed"
