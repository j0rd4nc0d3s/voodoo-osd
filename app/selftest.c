/* voodoo-osd.exe /selftest <folder> - runs without a window (CI runs it under Wine).
 * Works on files it creates in <folder>: loads a glideovl.ini, changes values,
 * saves and checks that the file still has its comments and unknown keys, that
 * only changed keys were written, and that the proxy's own reading code (the
 * option table) reads back exactly what was set. The result goes to
 * <folder>\selftest.txt; the exit code is the number of failures. */
#include "app.h"

static HANDLE g_log = INVALID_HANDLE_VALUE;
int st_fail;
char st_dir[MAX_PATH];

void st_say(const char *a, const char *b)
{
    DWORD done;
    char line[400];

    line[0] = '\0';
    vo_strlcpy(line, sizeof line - 2, a);
    vo_strlcat(line, sizeof line - 2, b);
    vo_strlcat(line, sizeof line, "\r\n");
    if (g_log != INVALID_HANDLE_VALUE)
        (void)WriteFile(g_log, line, vo_strlen(line), &done, NULL);
}

void st_check(int ok, const char *what)
{
    if (!ok) {
        st_fail++;
        st_say("FAIL: ", what);
    }
}

void st_path_of(char *out, unsigned size, const char *name)
{
    vo_strlcpy(out, size, st_dir);
    vo_strlcat(out, size, "\\");
    vo_strlcat(out, size, name);
}

int st_write_file(const char *path, const char *text)
{
    DWORD done;
    HANDLE h = CreateFileA(path, GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
    int ok;

    if (h == INVALID_HANDLE_VALUE)
        return 0;
    ok = WriteFile(h, text, vo_strlen(text), &done, NULL) && done == vo_strlen(text);
    return CloseHandle(h) && ok;
}

unsigned st_read_file(const char *path, char *out, unsigned size)
{
    DWORD got = 0;
    HANDLE h = CreateFileA(path, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING,
                           FILE_ATTRIBUTE_NORMAL, NULL);

    out[0] = '\0';
    if (h == INVALID_HANDLE_VALUE)
        return 0;
    if (!ReadFile(h, out, size - 1, &got, NULL))
        got = 0;
    out[got] = '\0';
    (void)CloseHandle(h);
    return got;
}

int st_has(const char *text, const char *part)
{
    unsigned i, j;

    for (i = 0; text[i] != '\0'; i++) {
        for (j = 0; part[j] != '\0' && text[i + j] == part[j]; j++)
            ;
        if (part[j] == '\0')
            return 1;
    }
    return 0;
}

static const char sample[] =
    "; my comment at the top\r\n"
    "[general]\r\n"
    "log=1\r\n"
    "[overlay]\r\n"
    "; comment about the corner\r\n"
    "corner=tl\r\n"
    "color=white\r\n"
    "margin=2\r\n"
    "fps=1\r\n"
    "unknownkey=keepme\r\n"
    "[custom]\r\n"
    "foo=bar\r\n";

static void test_write(void)
{
    static cfg_t c, d;
    char ini[MAX_PATH], bak[MAX_PATH], shots[MAX_PATH], err[200], text[4096], before[4096];

    st_path_of(ini, sizeof ini, "glideovl.ini");
    st_path_of(bak, sizeof bak, "glideovl.ini.bak");
    st_path_of(shots, sizeof shots, "shots");
    (void)DeleteFileA(bak);
    st_check(st_write_file(ini, sample), "write the sample file");
    st_check(cfg_load(&c, ini), "load the sample file");
    st_check(!cfg_dirty(&c), "a loaded file is not dirty");

    /* nothing changed: nothing written, no backup */
    st_read_file(ini, before, sizeof before);
    st_check(cfg_save(&c, err, sizeof err), "save with no changes");
    st_read_file(ini, text, sizeof text);
    st_check(lstrcmpA(text, before) == 0, "no changes leave the file byte for byte as it was");
    st_check(GetFileAttributesA(bak) == INVALID_FILE_ATTRIBUTES, "no backup when nothing is written");

    st_check(cfg_set(&c, VO_O_CORNER, "br"), "set corner");
    st_check(cfg_set(&c, VO_O_MARGIN, "10"), "set margin");
    st_check(cfg_set(&c, VO_O_COLOR, "Yellow"), "set color (any case)");
    st_check(cfg_set(&c, VO_O_FPS, "0"), "set fps");
    st_check(cfg_set(&c, VO_O_HOTKEY_KEY, "f5"), "set the hotkey");
    st_check(cfg_set(&c, VO_O_HOTKEY_ALT, "2"), "set its alt");
    st_check(cfg_set(&c, VO_O_SHOT_GAMMA, "1.8"), "set gamma");
    st_check(cfg_set(&c, VO_O_SCREENSHOTS_DIR, shots), "set a screenshots folder");
    st_check(cfg_dirty(&c), "changed settings are dirty");
    st_check(cfg_save(&c, err, sizeof err), "save");
    if (err[0] != '\0')
        st_say("save said: ", err);
    st_check(!cfg_dirty(&c), "saved settings are not dirty");

    st_read_file(ini, text, sizeof text);
    st_check(st_has(text, "; my comment at the top"), "the first comment is kept");
    st_check(st_has(text, "; comment about the corner"), "the comment of a key is kept");
    st_check(st_has(text, "unknownkey=keepme"), "a key we do not know is kept");
    st_check(st_has(text, "[custom]") && st_has(text, "foo=bar"), "a section we do not know is kept");
    st_check(!st_has(text, "label_color") && !st_has(text, "renderer"), "keys that did not change are not added");
    st_check(!st_has(text, "log=0"), "other values are as they were");
    st_read_file(bak, before, sizeof before);
    st_check(lstrcmpA(before, sample) == 0, "the backup is the file as it was");

    st_check(cfg_load(&d, ini), "load it again");
    st_check(!lstrcmpA(d.cur[VO_O_CORNER], "br") && !lstrcmpA(d.cur[VO_O_MARGIN], "10") &&
          !lstrcmpA(d.cur[VO_O_COLOR], "yellow") && !lstrcmpA(d.cur[VO_O_FPS], "0") &&
          !lstrcmpA(d.cur[VO_O_HOTKEY_KEY], "F5") && !lstrcmpA(d.cur[VO_O_HOTKEY_ALT], "2") &&
          !lstrcmpA(d.cur[VO_O_SHOT_GAMMA], "1.8") && !lstrcmpA(d.cur[VO_O_SCREENSHOTS_DIR], shots),
          "the values read back");
    /* what the proxy reads is what was set */
    st_check(vo_opt_get(ini, VO_O_CORNER) == 3 && vo_opt_get(ini, VO_O_MARGIN) == 10 &&
          vo_opt_get(ini, VO_O_FPS) == 0 && vo_opt_gamma(ini) == 1800UL, "the proxy reads the same");
}

static void test_refusals(void)
{
    static cfg_t c;
    char ini[MAX_PATH], other[MAX_PATH], win[MAX_PATH], sys[MAX_PATH];
    const char *why;

    st_path_of(ini, sizeof ini, "glideovl.ini");
    st_check(cfg_load(&c, ini), "load for the refusals");
    st_check(!cfg_set(&c, VO_O_CORNER, "middle"), "refuse a corner that does not exist");
    st_check(!cfg_set(&c, VO_O_MARGIN, "65"), "refuse a margin out of range");
    st_check(!cfg_set(&c, VO_O_MARGIN, "-1"), "refuse a negative margin");
    st_check(!cfg_set(&c, VO_O_FPS, "yes"), "refuse yes for a switch");
    st_check(!cfg_set(&c, VO_O_BENCH_KEY, "F13"), "refuse F13");
    st_check(!cfg_set(&c, VO_O_SHOT_GAMMA, "4.0"), "refuse a gamma of 4");
    st_check(!cfg_set(&c, VO_O_BENCHMARKS_DIR, "\\\\server\\share\\x"), "refuse a network folder");
    st_check(!cfg_set(&c, VO_O_BENCHMARKS_DIR, "C:\\a\\..\\b"), "refuse ..");
    st_check(!cfg_set(&c, VO_O_BENCHMARKS_DIR, "relative"), "refuse a relative folder");
    st_check(!cfg_set(&c, VO_O_REAL_DLL, "C:\\x\\glide2x.exe"), "refuse a real_dll that is not a .dll");
    st_check(!cfg_dirty(&c), "refused values change nothing");

    st_path_of(other, sizeof other, "win.ini");
    st_check(!cfg_ini_ok(other, &why) && why != NULL, "refuse a file with another name");
    st_check(!cfg_ini_ok("glideovl.ini", &why), "refuse a relative path");
    st_check(!cfg_ini_ok("\\\\server\\share\\glideovl.ini", &why), "refuse a network path");
    st_check(GetWindowsDirectoryA(win, sizeof win) != 0, "windows folder");
    vo_strlcat(win, sizeof win, "\\glideovl.ini");
    st_check(!cfg_ini_ok(win, &why), "refuse a glideovl.ini in the Windows folder");
    st_check(GetSystemDirectoryA(sys, sizeof sys) != 0, "system folder");
    vo_strlcat(sys, sizeof sys, "\\glideovl.ini");
    st_check(!cfg_ini_ok(sys, &why), "refuse a glideovl.ini in the system folder");
}

/* Every value the window can write, written and read back by the proxy's code. */
static void test_every_option(void)
{
    static cfg_t c, d;
    static const char *const keys[] = { "none", "A", "z", "5", "F1", "f12" };
    static const char *const gammas[] = { "auto", "1.0", "1.3", "2.25", "3.0" };
    char ini[MAX_PATH], outdir[MAX_PATH], cand[8][CFG_TEXT], err[200];
    int id, k;

    st_path_of(ini, sizeof ini, "every");
    (void)CreateDirectoryA(ini, NULL);
    st_path_of(ini, sizeof ini, "every\\glideovl.ini");
    st_path_of(outdir, sizeof outdir, "out\\deep");
    for (id = 0; id < VO_O_COUNT; id++) {
        const vo_opt *o = &vo_opts[id];
        int n = 0;

        switch (o->type) {
        case VO_OT_BOOL:
        case VO_OT_ALT:
            for (k = 0; k <= (o->type == VO_OT_BOOL ? 1 : 2); k++) {
                cand[n][0] = '\0';
                vo_cat_dec(cand[n++], CFG_TEXT, (unsigned long)k, 0);
            }
            break;
        case VO_OT_INT:
            cand[n][0] = '\0';
            vo_cat_dec(cand[n++], CFG_TEXT, (unsigned long)o->min, 0);
            cand[n][0] = '\0';
            vo_cat_dec(cand[n++], CFG_TEXT, (unsigned long)o->max, 0);
            cand[n][0] = '\0';
            vo_cat_dec(cand[n++], CFG_TEXT, (unsigned long)o->def, 0);
            break;
        case VO_OT_CHOICE:
            for (k = 0; k <= (int)o->max; k++)
                vo_strlcpy(cand[n++], CFG_TEXT, o->names[k]);
            break;
        case VO_OT_KEY:
            for (k = 0; k < 6; k++)
                vo_strlcpy(cand[n++], CFG_TEXT, keys[k]);
            break;
        case VO_OT_GAMMA:
            for (k = 0; k < 5; k++)
                vo_strlcpy(cand[n++], CFG_TEXT, gammas[k]);
            break;
        case VO_OT_DIR:
            vo_strlcpy(cand[n++], CFG_TEXT, outdir);
            vo_strlcpy(cand[n++], CFG_TEXT, "");
            break;
        default:
            vo_strlcpy(cand[n++], CFG_TEXT, "C:\\games\\glide2x.dll");
            vo_strlcpy(cand[n++], CFG_TEXT, "");
            break;
        }
        for (k = 0; k < n; k++) {
            char what[96];

            what[0] = '\0';
            vo_strlcpy(what, sizeof what, o->key);
            vo_strlcat(what, sizeof what, " = ");
            vo_strlcat(what, sizeof what, cand[k]);
            st_check(st_write_file(ini, "[x]\r\ny=1\r\n"), "start a file");
            st_check(cfg_load(&c, ini), "load");
            st_check(cfg_set(&c, id, cand[k]), what);
            st_check(cfg_save(&c, err, sizeof err), what);
            st_check(cfg_load(&d, ini), "load again");
            st_check(!lstrcmpA(d.cur[id], c.cur[id]), what);
            if (o->type == VO_OT_BOOL || o->type == VO_OT_INT || o->type == VO_OT_ALT) {
                char num[16];

                num[0] = '\0';
                vo_cat_dec(num, sizeof num, (unsigned long)vo_opt_get(ini, id), 0);
                st_check(!lstrcmpA(num, cand[k]), what);
            }
            if (o->type == VO_OT_CHOICE)
                st_check(vo_opt_get(ini, id) == k, what);
        }
    }
}

/* The preview as a picture, to look at (and for tests/preview checks): 32 bit BMP, top down. */
static void write_panel(const char *name, const unsigned long *panel)
{
    unsigned char h[54];
    char path[MAX_PATH];
    DWORD done, size = PV_W * PV_H * 4UL;
    HANDLE f;
    unsigned i;

    for (i = 0; i < sizeof h; i++)
        h[i] = 0;
    h[0] = 'B';
    h[1] = 'M';
    *(DWORD *)(h + 2) = 54UL + size;
    *(DWORD *)(h + 10) = 54;
    *(DWORD *)(h + 14) = 40;
    *(long *)(h + 18) = PV_W;
    *(long *)(h + 22) = -PV_H;
    *(WORD *)(h + 26) = 1;
    *(WORD *)(h + 28) = 32;
    *(DWORD *)(h + 34) = size;
    st_path_of(path, sizeof path, name);
    f = CreateFileA(path, GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
    if (f == INVALID_HANDLE_VALUE) {
        st_check(0, "write a preview picture");
        return;
    }
    st_check(WriteFile(f, h, sizeof h, &done, NULL) && WriteFile(f, panel, size, &done, NULL),
          "write a preview picture");
    (void)CloseHandle(f);
}

/* A glideovl.ini made by the tool for tools/selftest.sh to run the fake game with:
 * the settings of the "bg-glide-br-yellow" scenario, which has its own reference
 * picture. Only what differs from the defaults is written. */
static void test_for_the_game(void)
{
    static cfg_t c;
    char dir[MAX_PATH], ini[MAX_PATH], err[200];

    st_path_of(dir, sizeof dir, "game");
    (void)CreateDirectoryA(dir, NULL);
    vo_strlcpy(ini, sizeof ini, dir);
    vo_strlcat(ini, sizeof ini, "\\glideovl.ini");
    st_check(st_write_file(ini, "[overlay]\r\n"), "start the file for the game");
    st_check(cfg_load(&c, ini), "load the file for the game");
    st_check(cfg_set(&c, VO_O_FPS, "0") && cfg_set(&c, VO_O_FRAMETIME, "0") &&
          cfg_set(&c, VO_O_RAM, "0") && cfg_set(&c, VO_O_INFO, "1") &&
          cfg_set(&c, VO_O_RESOLUTION, "1") && cfg_set(&c, VO_O_MEMORY, "1") &&
          cfg_set(&c, VO_O_RENDERER, "glide") && cfg_set(&c, VO_O_CORNER, "br") &&
          cfg_set(&c, VO_O_COLOR, "yellow") && cfg_set(&c, VO_O_MARGIN, "16"),
          "set the values for the game");
    st_check(cfg_save(&c, err, sizeof err), "save the file for the game");
}

static void test_preview(void)
{
    static cfg_t c;
    static unsigned long panel[PV_W * PV_H];
    char ini[MAX_PATH];

    st_path_of(ini, sizeof ini, "glideovl.ini");
    st_check(st_write_file(ini, "[overlay]\r\n"), "start a file for the preview");
    st_check(cfg_load(&c, ini), "load for the preview");
    pv_render(&c, 800, 600, 0, panel);
    write_panel("preview-default-fit.bmp", panel);
    pv_render(&c, 800, 600, 1, panel);
    write_panel("preview-default-1to1.bmp", panel);
    (void)cfg_set(&c, VO_O_CORNER, "br");
    (void)cfg_set(&c, VO_O_COLOR, "yellow");
    (void)cfg_set(&c, VO_O_LABEL_COLOR, "cyan");
    (void)cfg_set(&c, VO_O_FRAMETIME, "1");
    (void)cfg_set(&c, VO_O_RESOLUTION, "1");
    (void)cfg_set(&c, VO_O_RAM, "1");
    pv_render(&c, 1024, 768, 1, panel);
    write_panel("preview-br-yellow-1to1.bmp", panel);
    (void)cfg_set(&c, VO_O_BACKGROUND, "0");
    (void)cfg_set(&c, VO_O_CORNER, "tr");
    pv_render(&c, 1024, 768, 1, panel);
    write_panel("preview-tr-shadow-1to1.bmp", panel);
}

/* Opens <folder>\\selftest.txt for the self-tests (also used by the window test). */
int st_open(const char *folder)
{
    char logp[MAX_PATH];

    if (!vo_path_is_safe_absolute(folder) || vo_strlen(folder) > 150)
        return 0;
    vo_strlcpy(st_dir, sizeof st_dir, folder);
    (void)CreateDirectoryA(st_dir, NULL);
    st_path_of(logp, sizeof logp, "selftest.txt");
    g_log = CreateFileA(logp, GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
    return g_log != INVALID_HANDLE_VALUE;
}

void st_close(void)
{
    st_say(st_fail == 0 ? "all passed" : "FAILED", "");
    if (g_log != INVALID_HANDLE_VALUE)
        (void)CloseHandle(g_log);
    g_log = INVALID_HANDLE_VALUE;
}

int app_selftest(const char *folder)
{
    char logp[MAX_PATH], made[MAX_PATH];

    if (!vo_path_is_safe_absolute(folder) || vo_strlen(folder) > 150)
        return 100;
    vo_strlcpy(st_dir, sizeof st_dir, folder);
    (void)CreateDirectoryA(st_dir, NULL);
    st_path_of(logp, sizeof logp, "selftest.txt");
    g_log = CreateFileA(logp, GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
    if (g_log == INVALID_HANDLE_VALUE)
        return 101;
    st_path_of(made, sizeof made, "out");
    (void)CreateDirectoryA(made, NULL);
    st_say("voodoo-osd " VO_VERSION " self-test in ", st_dir);
    test_write();
    test_refusals();
    test_every_option();
    selftest_install();
    test_for_the_game();
    test_preview();
    st_say(st_fail == 0 ? "all passed" : "FAILED", "");
    (void)CloseHandle(g_log);
    return st_fail;
}
