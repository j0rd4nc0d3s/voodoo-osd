# Generates the build files of the fake Glide from selftest/implemented.lst and
# src/exports.lst (in that order).
# Usage: awk -v mode=asm|table -f selftest/gen-fake.awk selftest/implemented.lst src/exports.lst
#   asm   - wasm source: exports listed in implemented.lst jump to the C function fk_<name>;
#           every other export counts the call and returns a value that identifies it
#   table - C header with the stubbed exports, shared by the fake DLL and the test game
function argbytes(name) {
    return match(name, /@[0-9]+$/) ? substr(name, RSTART + 1) + 0 : 0
}
{ sub(/\r$/, "") }
$0 == "" { next }
NR == FNR { impl[$0] = 1; next }
{
    if ($0 in impl) { done[$0] = 1; real[nr++] = $0 } else stub[ns++] = $0
}
END {
    # a family's list may lack some of what the fake implements (-v partial=1)
    for (i in impl) if (!(i in done) && !partial) {
        print "gen-fake: not in exports.lst: " i > "/dev/stderr"
        exit 1
    }
    if (mode == "asm") {
        print ".386"
        print ".model flat"
        for (i = 0; i < nr; i++) printf "extrn _fk%s:near\n", real[i]
        print ".data"
        print "public _fk_stub_calls"
        printf "_fk_stub_calls dd %d dup(0)\n", ns
        print ".code"
        for (i = 0; i < nr; i++) printf "public %s\n%s:\n  jmp _fk%s\n", real[i], real[i], real[i]
        for (i = 0; i < ns; i++) {
            printf "public %s\n%s:\n", stub[i], stub[i]
            printf "  inc dword ptr [_fk_stub_calls+%d]\n", i * 4
            printf "  mov eax, %d\n", 1442840576 + i   # 0x56000000 + i
            b = argbytes(stub[i])
            if (b > 0) printf "  ret %d\n", b; else print "  ret"
        }
        print "end"
    } else if (mode == "table") {
        print "/* generated - do not edit */"
        printf "#define FK_STUBS %d\n", ns
        print "#define FK_MARK 0x56000000UL"
        print "#ifdef FK_WANT_NAMES"
        print "static const struct { const char *name; unsigned argbytes; } fk_stubs[FK_STUBS] = {"
        for (i = 0; i < ns; i++) printf "    { \"%s\", %d },\n", stub[i], argbytes(stub[i])
        print "};"
        print "#endif"
    } else {
        print "gen-fake: mode must be asm or table" > "/dev/stderr"
        exit 1
    }
}
