/* voodoo-osd.exe /selftest - installing, uninstalling, the list of installed
 * folders and the reading of a game's imports, on folders made for the test.
 * tools/selftest.sh prepares <folder>\pkg (our DLLs and glideovl.ini, as in the
 * release zip), <folder>\foreign\glide2x.dll (a DLL that is not ours) and
 * <folder>\exes (fake games that load Glide by name). */
#include "app.h"

static void mkdirs(const char *path)
{
    char part[MAX_PATH];
    unsigned i;

    for (i = 3; ; i++) {
        if (path[i] == '\\' || path[i] == '\0') {
            vo_strlcpy(part, sizeof part < i + 1 ? sizeof part : i + 1, path);
            (void)CreateDirectoryA(part, NULL);
            if (path[i] == '\0')
                return;
        }
    }
}

static int exists(const char *path)
{
    return GetFileAttributesA(path) != INVALID_FILE_ATTRIBUTES;
}

static void in(char *out, unsigned size, const char *dir, const char *name)
{
    vo_strlcpy(out, size, dir);
    vo_strlcat(out, size, "\\");
    vo_strlcat(out, size, name);
}

/* The whole file, as bytes (the DLLs are not text). */
static DWORD slurp(const char *path, unsigned char *buf, DWORD size)
{
    DWORD got = 0;
    HANDLE h = CreateFileA(path, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING,
                           FILE_ATTRIBUTE_NORMAL, NULL);

    if (h == INVALID_HANDLE_VALUE)
        return 0;
    if (!ReadFile(h, buf, size, &got, NULL))
        got = 0;
    (void)CloseHandle(h);
    return got;
}

static int spit(const char *path, const unsigned char *buf, DWORD size)
{
    DWORD done;
    HANDLE h = CreateFileA(path, GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
    int ok;

    if (h == INVALID_HANDLE_VALUE)
        return 0;
    ok = WriteFile(h, buf, size, &done, NULL) && done == size;
    return CloseHandle(h) && ok;
}

static int same_file(const char *a, const char *b)
{
    static unsigned char x[400000], y[400000];
    DWORD nx = slurp(a, x, sizeof x), ny = slurp(b, y, sizeof y);
    DWORD i;

    if (nx == 0 || nx != ny)
        return 0;
    for (i = 0; i < nx; i++)
        if (x[i] != y[i])
            return 0;
    return 1;
}

/* Our DLL with its FileVersion changed: what an older release looks like. */
static int make_older(const char *src, const char *dst)
{
    static unsigned char b[400000];
    DWORD n = slurp(src, b, sizeof b), i, j;
    static const char key[] = "FileVersion";

    for (i = 0; i + 2 * sizeof key + 8 < n; i++) {
        for (j = 0; j < sizeof key - 1 && b[i + 2 * j] == (unsigned char)key[j] && b[i + 2 * j + 1] == 0; j++)
            ;
        if (j == sizeof key - 1) {
            DWORD v = i + 2 * (DWORD)(sizeof key - 1);

            while (v < n && b[v] == 0)
                v++;                    /* the end of the key and the padding */
            b[v] = b[v] == 'X' ? 'Y' : 'X';
            return spit(dst, b, n);
        }
    }
    return 0;
}

/* A little 32-bit executable that imports glide2x.dll. */
static void put16(unsigned char *p, unsigned v) { p[0] = (unsigned char)v; p[1] = (unsigned char)(v >> 8); }
static void put32(unsigned char *p, unsigned long v)
{ p[0] = (unsigned char)v; p[1] = (unsigned char)(v >> 8); p[2] = (unsigned char)(v >> 16); p[3] = (unsigned char)(v >> 24); }

static int make_importer(const char *path, const char *dll)
{
    static unsigned char img[0x1000];
    unsigned char *nt = img + 0x80, *sec;
    unsigned i;

    for (i = 0; i < sizeof img; i++)
        img[i] = 0;
    img[0] = 'M';
    img[1] = 'Z';
    put32(img + 0x3C, 0x80);
    nt[0] = 'P';
    nt[1] = 'E';
    put16(nt + 4, 0x14C);
    put16(nt + 6, 1);
    put16(nt + 20, 224);
    put16(nt + 24, 0x10B);
    put32(nt + 24 + 92, 16);
    put32(nt + 24 + 96 + 8, 0x1000);            /* import directory */
    put32(nt + 24 + 96 + 12, 40);
    sec = nt + 24 + 224;
    put32(sec + 8, 0x400);
    put32(sec + 12, 0x1000);
    put32(sec + 16, 0x400);
    put32(sec + 20, 0x400);
    put32(img + 0x400 + 12, 0x1000 + 0x100);    /* the first descriptor: name */
    put32(img + 0x400 + 16, 0x1000 + 0x200);
    vo_strlcpy((char *)img + 0x400 + 0x100, 32, dll);
    return spit(path, img, 0x800);
}

/* inst_apply, saying what it complained about when it fails. */
static int apply(const inst_plan *p, const char *what)
{
    char err[200];
    int ok = inst_apply(p, err, sizeof err);

    if (!ok)
        st_say(what, err);
    return ok;
}

static void test_plans(const char *pkg, const char *games)
{
    static inst_plan p;
    static cfg_t c;
    char g1[MAX_PATH], g2[MAX_PATH], g3[MAX_PATH], f[MAX_PATH], f2[MAX_PATH], text[2048], want[MAX_PATH];
    char err[200], before[2048], v[24];
    const char *why;

    in(g1, sizeof g1, games, "Unreal Gold");
    in(g2, sizeof g2, games, "Both");
    in(g3, sizeof g3, games, "Mine");
    mkdirs(g1);
    mkdirs(g2);
    mkdirs(g3);

    /* fresh folder, Glide 2 only: the DLL and a glideovl.ini with the game's folders */
    st_check(inst_plan_make(&p, pkg, g1, 1, 0), "plan a fresh install");
    st_check(p.n == 2 && p.item[0].action == ACT_COPY && p.item[1].action == ACT_COPY &&
             p.will_change && !p.blocked, "a fresh install copies the DLL and the INI");
    st_check(!lstrcmpA(p.game, "Unreal_Gold"), "the game name is the folder name, made safe");
    st_check(apply(&p, "apply: "), "apply");
    in(f, sizeof f, g1, "glide2x.dll");
    st_check(app_dll_kind(f, v, sizeof v) == DLL_OURS, "the DLL is there and is ours");
    in(f, sizeof f, g1, "glide3x.dll");
    st_check(!exists(f), "glide3x.dll was not asked for");
    in(f, sizeof f, g1, "glide2x.dll" ".vo-new");
    st_check(!exists(f), "no temporary file is left");
    in(f, sizeof f, g1, "glideovl.ini");
    st_check(exists(f), "glideovl.ini is there");
    st_check(cfg_load(&c, f), "the new glideovl.ini loads");
    in(want, sizeof want, pkg, "Benchmarks\\Unreal_Gold");
    st_check(!lstrcmpA(c.cur[VO_O_BENCHMARKS_DIR], want) && vo_out_check(want) == NULL,
             "its benchmarks folder is the tool's, one per game");
    in(want, sizeof want, pkg, "Screenshots\\Unreal_Gold");
    st_check(!lstrcmpA(c.cur[VO_O_SCREENSHOTS_DIR], want), "and its screenshots folder");

    /* the same again: nothing to do, nothing changed */
    st_check(inst_plan_make(&p, pkg, g1, 1, 0) && !p.will_change && p.item[0].action == ACT_KEEP &&
             p.item[1].action == ACT_KEEP, "a second install keeps everything");
    in(f2, sizeof f2, g1, "before.ini");
    st_check(CopyFileA(f, f2, FALSE), "copy for comparing");
    st_check(inst_apply(&p, err, sizeof err) && same_file(f, f2), "nothing is changed the second time");

    /* both DLLs */
    st_check(inst_plan_make(&p, pkg, g2, 1, 1) && p.n == 3 && p.item[0].action == ACT_COPY &&
             p.item[1].action == ACT_COPY && p.item[2].action == ACT_COPY, "plan both");
    st_check(apply(&p, "apply both: "), "apply both");
    in(f, sizeof f, g2, "glide3x.dll");
    st_check(app_dll_kind(f, v, sizeof v) == DLL_OURS, "glide3x.dll is there and is ours");

    /* a glideovl.ini that is there is never overwritten */
    in(f, sizeof f, g3, "glideovl.ini");
    st_check(st_write_file(f, "[overlay]\r\ncorner=br\r\n"), "write the person's INI");
    st_read_file(f, before, sizeof before);
    st_check(inst_plan_make(&p, pkg, g3, 1, 0) && p.item[1].action == ACT_KEEP, "plan keeps the INI");
    st_check(inst_apply(&p, err, sizeof err), "apply with an INI there");
    st_read_file(f, text, sizeof text);
    st_check(!lstrcmpA(text, before), "the person's INI is exactly as it was");
    in(f, sizeof f, g3, "glide2x.dll");
    st_check(exists(f), "and the DLL was copied");

    /* an older copy of ours is replaced */
    in(f, sizeof f, pkg, "glide2x.dll");
    in(f2, sizeof f2, g3, "glide2x.dll");
    st_check(make_older(f, f2), "make an older DLL");
    st_check(app_dll_kind(f2, v, sizeof v) == DLL_OURS, "an older DLL of ours is still ours");
    st_check(inst_plan_make(&p, pkg, g3, 1, 0) && p.item[0].action == ACT_UPDATE, "plan an update");
    st_check(inst_apply(&p, err, sizeof err) && same_file(f, f2), "the update puts the new DLL");

    /* a DLL that is not ours stops everything, and nothing is touched */
    {
        static unsigned char fake[400000];
        char g4[MAX_PATH], other[MAX_PATH];
        DWORD n;

        in(g4, sizeof g4, games, "Foreign");
        mkdirs(g4);
        in(other, sizeof other, st_dir, "foreign\\glide2x.dll");
        n = slurp(other, fake, sizeof fake);
        st_check(n > 0, "the foreign DLL is there");
        in(f, sizeof f, g4, "glide2x.dll");
        st_check(spit(f, fake, n), "put a foreign DLL in a game folder");
        st_check(!inst_plan_make(&p, pkg, g4, 1, 1) && p.blocked && p.item[0].action == ACT_BLOCKED,
                 "a foreign DLL blocks the plan");
        st_check(p.why[0] != '\0', "and says why");
        st_check(!inst_apply(&p, err, sizeof err) && err[0] != '\0', "apply refuses");
        st_check(same_file(f, other), "the foreign DLL is exactly as it was");
        in(f, sizeof f, g4, "glide3x.dll");
        st_check(!exists(f), "glide3x.dll was not put next to it");
        in(f, sizeof f, g4, "glideovl.ini");
        st_check(!exists(f), "no glideovl.ini either: nothing at all was done");
        /* a file that is not even a DLL */
        in(f, sizeof f, g4, "glide2x.dll");
        st_check(st_write_file(f, "not a dll"), "replace it by a text file");
        st_check(!inst_plan_make(&p, pkg, g4, 1, 0) && p.item[0].action == ACT_BLOCKED, "a text file blocks too");
        /* our glide3x.dll under the name glide2x.dll is not ours either */
        in(other, sizeof other, pkg, "glide3x.dll");
        st_check(CopyFileA(other, f, FALSE), "put our glide3x.dll named glide2x.dll");
        st_check(!inst_plan_make(&p, pkg, g4, 1, 0) && p.item[0].action == ACT_BLOCKED, "a renamed DLL blocks");
    }

    /* folders that are never touched */
    {
        char win[MAX_PATH], sys[MAX_PATH], sub[MAX_PATH], gone[MAX_PATH];
        const char *bad[8];
        int k;

        st_check(GetWindowsDirectoryA(win, sizeof win) != 0 && GetSystemDirectoryA(sys, sizeof sys) != 0,
                 "the Windows folders");
        in(sub, sizeof sub, sys, "voodoo-osd-test");
        in(gone, sizeof gone, games, "Nothing here");
        bad[0] = win;
        bad[1] = sys;
        bad[2] = sub;
        bad[3] = gone;
        bad[4] = "games";
        bad[5] = "\\\\server\\share\\game";
        bad[6] = pkg;
        bad[7] = "";
        for (k = 0; k < 8; k++) {
            if (inst_plan_make(&p, pkg, bad[k], 1, 1)) {
                st_say("FAIL: planned an install in ", bad[k]);
                st_fail++;
            }
            if (inst_apply(&p, err, sizeof err))
                st_check(0, "apply must refuse a blocked plan");
        }
        in(sub, sizeof sub, win, "glide2x.dll");
        st_check(!exists(sub), "nothing was put in the Windows folder");
        in(sub, sizeof sub, sys, "glide2x.dll");
        st_check(!exists(sub), "nothing was put in the system folder");
    }
    st_check(inst_folder_ok(games, &why) && why == NULL, "the games folder is fine");
}

static void test_uninstall(const char *games)
{
    static uninst_result r;
    uninst_opts o;
    char g2[MAX_PATH], g4[MAX_PATH], f[MAX_PATH], shots[MAX_PATH], err[200];

    in(g2, sizeof g2, games, "Both");
    in(g4, sizeof g4, games, "Foreign");
    in(shots, sizeof shots, g2, "voodoo-osd\\Benchmarks");
    mkdirs(shots);
    in(f, sizeof f, shots, "run_frametimes.csv");
    st_check(st_write_file(f, "0.0\r\n"), "a benchmark result in the game folder");
    in(f, sizeof f, g2, "glideovl.log");
    st_check(st_write_file(f, "log"), "a log");

    o.del_ini = 0;
    o.del_log = 0;
    st_check(inst_uninstall(g2, &o, &r, err, sizeof err) && r.removed_dlls == 2, "uninstall removes both DLLs");
    in(f, sizeof f, g2, "glide2x.dll");
    st_check(!exists(f), "glide2x.dll is gone");
    in(f, sizeof f, g2, "glideovl.ini");
    st_check(exists(f), "the INI stays unless asked");
    in(f, sizeof f, g2, "glideovl.log");
    st_check(exists(f), "the log stays unless asked");
    o.del_ini = 1;
    o.del_log = 1;
    st_check(inst_uninstall(g2, &o, &r, err, sizeof err) && r.removed_ini && r.removed_log, "then the INI and the log");
    in(f, sizeof f, g2, "voodoo-osd\\Benchmarks\\run_frametimes.csv");
    st_check(exists(f), "benchmarks and screenshots are never deleted");

    /* a foreign DLL is left alone */
    in(f, sizeof f, g4, "glide2x.dll");
    st_check(inst_uninstall(g4, &o, &r, err, sizeof err) && r.kept_foreign == 1 && r.removed_dlls == 0,
             "uninstall leaves a foreign DLL");
    st_check(exists(f), "the foreign file is still there");
    st_check(!inst_uninstall("C:\\nowhere", &o, &r, err, sizeof err), "uninstall refuses a bad folder");
}

static void test_names(void)
{
    char n[40];

    inst_game_name("C:\\Games\\Unreal Gold", n, sizeof n);
    st_check(!lstrcmpA(n, "Unreal_Gold"), "a game's folder name, made safe");
    inst_game_name("C:\\Games\\Unreal Gold\\System", n, sizeof n);
    st_check(!lstrcmpA(n, "Unreal_Gold_System"), "System is preceded by the game's folder");
    inst_game_name("C:\\Games\\Unreal Tournament\\System\\", n, sizeof n);
    st_check(!lstrcmpA(n, "Unreal_Tournament_System"), "a trailing backslash is ignored");
    inst_game_name("C:\\Quake2\\BIN", n, sizeof n);
    st_check(!lstrcmpA(n, "Quake2_BIN"), "BIN too, in any case");
    inst_game_name("C:\\System", n, sizeof n);
    st_check(!lstrcmpA(n, "System"), "System at the top of a drive has no folder above it");
    inst_game_name("C:\\Games\\a...", n, sizeof n);
    st_check(!lstrcmpA(n, "a"), "dots at the end go");
    inst_game_name("C:\\Games\\CON", n, sizeof n);
    st_check(n[0] != '\0', "a name is always made");
    inst_game_name("C:\\Games\\Un\xE9 \xFF%", n, sizeof n);
    st_check(!lstrcmpA(n, "Un____"), "characters that are not plain ASCII become _");
}

static void test_known(const char *pkg, const char *games)
{
    static known_t k, k2;
    char a[MAX_PATH], b[MAX_PATH], upper[MAX_PATH], ini[MAX_PATH], gone[MAX_PATH];
    unsigned i;

    in(a, sizeof a, games, "Unreal Gold");
    in(b, sizeof b, games, "Mine");
    in(gone, sizeof gone, games, "Temp game");
    mkdirs(gone);
    in(ini, sizeof ini, pkg, "voodoo-osd.ini");
    (void)DeleteFileA(ini);
    known_load(&k, pkg);
    st_check(k.n == 0 && k.dropped == 0, "an empty list to begin with");
    st_check(known_add(&k, a) && known_add(&k, b) && known_add(&k, gone) && k.n == 3, "add three folders");
    vo_strlcpy(upper, sizeof upper, a);
    for (i = 0; upper[i] != '\0'; i++)
        if (upper[i] >= 'a' && upper[i] <= 'z')
            upper[i] = (char)(upper[i] - 32);
    st_check(known_add(&k, upper) && k.n == 3, "the same folder in capitals is not added twice");
    st_check(!known_add(&k, "relative") && !known_add(&k, "\\\\server\\share\\x") && k.n == 3,
             "bad paths are not added");
    known_set_last(&k, b);
    st_check(known_save(&k), "save the list");
    known_load(&k2, pkg);
    st_check(k2.n == 3 && k2.dropped == 0 && !lstrcmpA(k2.e[1].path, b), "the list loads again");
    st_check(!lstrcmpA(k2.last, b), "and the game edited last");
    known_set_last(&k, "relative");
    st_check(k.last[0] == '\0', "a last game that is not a plain path is forgotten");
    (void)RemoveDirectoryA(gone);
    known_load(&k2, pkg);
    st_check(k2.n == 3 && k2.e[2].missing && !k2.e[0].missing, "a folder that is gone is marked");
    known_remove(&k2, 2);
    st_check(k2.n == 2 && known_save(&k2), "and can be removed");

    /* a hand-made file: nothing in it is trusted */
    st_check(st_write_file(ini, "[installed]\r\ncount=9\r\ndir1=relative\r\ndir2=\\\\srv\\x\r\n"
                                "dir3=C:\\WINDOWS\\x\r\ndir4=C:\\a\\..\\b\r\ndir5=\r\n"), "write a hostile list");
    known_load(&k2, pkg);
    st_check(k2.n == 0 && k2.dropped >= 5, "none of it is accepted");
    st_check(st_write_file(ini, "[tool]\r\nlast=C:\\WINDOWS\\x\r\n[installed]\r\ncount=1000000\r\n"), "an absurd count");
    known_load(&k2, pkg);
    st_check(k2.n == 0 && k2.last[0] == '\0', "the count is bounded and a hostile last game is not kept");
}

static void test_scan(void)
{
    static pe_glide g;
    char exe[MAX_PATH], dll[MAX_PATH];

    in(exe, sizeof exe, st_dir, "exes\\fakegame2.exe");
    if (exists(exe)) {
        st_check(inst_scan_exe(exe, &g) == PE_OK && !g.imports2 && !g.imports3 && g.text2 && !g.text3,
                 "a game that loads glide2x by name is recognised as that");
    }
    in(exe, sizeof exe, st_dir, "exes\\fakegame3.exe");
    if (exists(exe))
        st_check(inst_scan_exe(exe, &g) == PE_OK && g.text3 && !g.text2, "and one that loads glide3x");
    in(exe, sizeof exe, st_dir, "exes\\importer.exe");
    st_check(make_importer(exe, "GLIDE2X.DLL"), "write an executable that imports glide2x");
    st_check(inst_scan_exe(exe, &g) == PE_OK && g.imports2 && !g.imports3, "an import is found");
    in(dll, sizeof dll, st_dir, "exes\\notpe.exe");
    st_check(st_write_file(dll, "this is not an executable"), "write a text file");
    st_check(inst_scan_exe(dll, &g) == PE_NOT_PE, "a text file is not an executable");
    in(dll, sizeof dll, st_dir, "exes\\missing.exe");
    st_check(inst_scan_exe(dll, &g) == PE_READ, "a missing file cannot be read");
}

void selftest_install(void)
{
    char pkg[MAX_PATH], games[MAX_PATH], f[MAX_PATH];

    in(pkg, sizeof pkg, st_dir, "pkg");
    in(f, sizeof f, pkg, "glide2x.dll");
    if (!exists(f)) {
        st_check(0, "tools/selftest.sh did not prepare <folder>\\pkg");
        return;
    }
    in(games, sizeof games, st_dir, "games");
    mkdirs(games);
    test_names();
    test_plans(pkg, games);
    test_uninstall(games);
    test_known(pkg, games);
    test_scan();
}
