# Generates build files from src/exports.lst (one decorated stdcall name per line).
# Usage: awk -v mode=asm|names|lnk -f tools/gen-exports.awk src/exports.lst
#   asm   - Open Watcom assembler (wasm): forwarding table, jmp trampolines, safe fail stubs
#   names - C source with the export names array
#   lnk   - wlink "export" directives
function argbytes(name,    n) {
    n = 0
    if (match(name, /@[0-9]+$/)) n = substr(name, RSTART + 1) + 0
    return n
}
{
    sub(/\r$/, "")
    if ($0 == "") next
    if ($0 !~ /^[A-Za-z_][A-Za-z0-9_]*@[0-9]+$/) {
        print "gen-exports: bad export name: " $0 > "/dev/stderr"
        bad = 1
        exit 1
    }
    name[n++] = $0
}
END {
    if (bad) exit 1
    if (n == 0) { print "gen-exports: empty export list" > "/dev/stderr"; exit 1 }
    if (mode == "asm") {
        print ".386"
        print ".model flat"
        print ".data"
        print "public _vo_tbl"
        print "_vo_tbl label dword"
        for (i = 0; i < n; i++) printf "  dd offset fail_%d\n", i
        print ".code"
        for (i = 0; i < n; i++) {
            # Safe default: return 0 and clean the stack like the real stdcall function would.
            printf "fail_%d:\n  xor eax, eax\n", i
            b = argbytes(name[i])
            if (b > 0) printf "  ret %d\n", b; else print "  ret"
            printf "public %s\n%s:\n  jmp dword ptr [_vo_tbl+%d]\n", name[i], name[i], i * 4
        }
        print "end"
    } else if (mode == "names") {
        print "/* generated from src/exports.lst - do not edit */"
        print "#include \"vo.h\""
        print "const char * const vo_names[] = {"
        for (i = 0; i < n; i++) printf "    \"%s\",\n", name[i]
        print "    0"
        print "};"
        printf "const unsigned vo_count = %d;\n", n
    } else if (mode == "lnk") {
        for (i = 0; i < n; i++) printf "export '%s'\n", name[i]
    } else {
        print "gen-exports: mode must be asm, names or lnk" > "/dev/stderr"
        exit 1
    }
}
