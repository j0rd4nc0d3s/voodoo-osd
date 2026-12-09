/* Host-side test of the option table (src/options.c): for every option, what a
 * missing, valid, out of range, empty or garbage value turns into is what
 * 0.3.0 did. The "legacy" functions below are the reading code of 0.3.0
 * (src/overlay.c, bench.c, shot.c, proxy.c, output.c), kept as it was.
 * Build and run with:  make test */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include "vo_opts.h"

static int failures;
#define CHECK(c) do { if (!(c)) { printf("FAIL line %d: %s\n", __LINE__, #c); failures++; } } while (0)

/* ---- a fake INI with one key set, behaving like Windows ---- */
static const char *set_section = "", *set_key = "", *set_value;    /* set_value NULL = none */

static int is_set(const char *s, const char *k)
{
    return set_value != NULL && !strcasecmp(s, set_section) && !strcasecmp(k, set_key);
}

DWORD GetPrivateProfileStringA(const char *s, const char *k, const char *d, char *o, DWORD n, const char *f)
{
    const char *v = is_set(s, k) ? set_value : d;

    (void)f;
    snprintf(o, n, "%s", v);
    return (DWORD)strlen(o);
}

UINT GetPrivateProfileIntA(const char *s, const char *k, int d, const char *f)
{
    const char *v = set_value;
    unsigned long n = 0;
    int neg = 0, digits = 0;

    (void)f;
    if (!is_set(s, k))
        return (UINT)d;
    while (*v == ' ')
        v++;
    if (*v == '-') {
        neg = 1;
        v++;
    }
    for (; *v >= '0' && *v <= '9'; v++, digits++)
        n = n * 10UL + (unsigned long)(*v - '0');
    (void)digits;
    return (UINT)(neg ? (unsigned long)(-(long)n) : n);
}

static int logs;
void vo_log(const char *m) { (void)m; logs++; }
void vo_log_s(const char *m, const char *v) { (void)m; (void)v; logs++; }
void vo_log_n(const char *m, unsigned long v) { (void)m; (void)v; logs++; }

/* ---- 0.3.0 ---- */
typedef struct {
    int log, enabled, renderer, size, corner, margin;
    unsigned long rgb, key_rgb;
    int background, start_visible, fps, frame, info, res, mem, ram;
    int hot_vk, hot_alt, ab_vk, ab_alt, ab_shift, bench_vk, bench_alt, shot_vk, shot_alt;
    int show_stats;
    unsigned long skip_ms;
    unsigned max_files;
    unsigned long max_frames;
    int format;
    unsigned long forced;
    int with_overlay;
    char real_dll[260], real_dll3[260], bench_dir[260], shot_dir[260];
} config;

static int ends(const char *s, const char *x)
{
    size_t a = strlen(s), b = strlen(x);

    return b <= a && !strcasecmp(s + a - b, x);
}

static int legacy_parse_key(const char *k)
{
    if (k[0] == '\0')
        return 0;
    if (k[1] == '\0') {
        char c = k[0];

        if (c >= 'a' && c <= 'z')
            c = (char)(c - 'a' + 'A');
        return ((c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9')) ? c : 0;
    }
    if ((k[0] == 'F' || k[0] == 'f') && k[1] >= '0' && k[1] <= '9') {
        unsigned long n = 0;
        int i;

        for (i = 1; k[i] >= '0' && k[i] <= '9' && i < 4; i++)
            n = n * 10UL + (unsigned long)(k[i] - '0');
        if (k[i] == '\0' && n >= 1 && n <= 12)
            return (int)(VK_F1 + n - 1);
    }
    return 0;
}

static void legacy_hotkey(const char *ini, const char *section, const char *key_name,
                          const char *alt_name, const char *def, int def_alt, int *vk, int *alt_vk)
{
    char key[16];
    DWORD n = GetPrivateProfileStringA(section, key_name, def, key, sizeof key, ini);

    *vk = n < sizeof key - 1 ? legacy_parse_key(key) : 0;
    *alt_vk = 0;
    if (*vk != 0) {
        UINT alt = GetPrivateProfileIntA(section, alt_name, def_alt, ini);

        *alt_vk = alt == 1 ? VK_MENU : (alt == 2 ? VK_LMENU : 0);
    }
}

static int legacy_choice(const char *ini, const char *key, const char *const *names, int count)
{
    char t[16];
    DWORD n = GetPrivateProfileStringA("overlay", key, names[0], t, sizeof t, ini);
    int i;

    for (i = 0; n < sizeof t - 1 && i < count; i++) {
        if (n == strlen(names[i]) && ends(t, names[i]))
            return i;
    }
    return 0;
}

static void legacy(const char *ini, config *c)
{
    static const char *const corners[] = { "tl", "tr", "bl", "br" };
    static const char *const colors[] = { "white", "green", "yellow", "cyan", "orange", "magenta" };
    static const unsigned long rgb[] = { 0xFFFFFFUL, 0x00FF00UL, 0xFFFF00UL, 0x00FFFFUL, 0xFF8000UL, 0xFF00FFUL };
    static const char *const key_colors[] = { "3dfx", "white", "green", "yellow", "cyan", "orange", "magenta" };
    static const unsigned long key_rgb[] = { 0xFF7800UL, 0xFFFFFFUL, 0x00FF00UL, 0xFFFF00UL, 0x00FFFFUL, 0xFF8000UL, 0xFF00FFUL };
    static const char *const renderers[] = { "auto", "glide", "lfb" };
    char t[16];
    UINT v;
    DWORD n;

    memset(c, 0, sizeof *c);
    c->log = GetPrivateProfileIntA("general", "log", 1, ini) != 0;
    c->enabled = GetPrivateProfileIntA("overlay", "enabled", 1, ini) != 0;
    v = GetPrivateProfileIntA("overlay", "size", 0, ini);
    c->size = (v >= 100 && v <= 400) ? (int)v : 0;
    c->corner = legacy_choice(ini, "corner", corners, 4);
    v = GetPrivateProfileIntA("overlay", "margin", 2, ini);
    c->margin = v <= 64 ? (int)v : 2;
    c->rgb = rgb[legacy_choice(ini, "color", colors, 6)];
    c->key_rgb = key_rgb[legacy_choice(ini, "label_color", key_colors, 7)];
    c->background = GetPrivateProfileIntA("overlay", "background", 1, ini) != 0;
    c->renderer = legacy_choice(ini, "renderer", renderers, 3);
    c->fps = GetPrivateProfileIntA("overlay", "fps", 1, ini) != 0;
    c->frame = GetPrivateProfileIntA("overlay", "frametime", 0, ini) != 0;
    c->info = GetPrivateProfileIntA("overlay", "info", 1, ini) != 0;
    c->res = GetPrivateProfileIntA("overlay", "resolution", 0, ini) != 0;
    c->mem = GetPrivateProfileIntA("overlay", "memory", 1, ini) != 0;
    c->ram = GetPrivateProfileIntA("overlay", "ram", 0, ini) != 0;
    c->start_visible = GetPrivateProfileIntA("overlay", "start_visible", 1, ini) != 0;
    legacy_hotkey(ini, "overlay", "hotkey_key", "hotkey_alt", "R", 1, &c->hot_vk, &c->hot_alt);
    legacy_hotkey(ini, "overlay", "ab_key", "ab_alt", "1", 0, &c->ab_vk, &c->ab_alt);
    c->ab_shift = GetPrivateProfileIntA("overlay", "ab_shift", 1, ini) != 0;
    legacy_hotkey(ini, "benchmark", "key", "alt", "F11", 1, &c->bench_vk, &c->bench_alt);
    legacy_hotkey(ini, "screenshot", "key", "alt", "F1", 1, &c->shot_vk, &c->shot_alt);
    c->show_stats = GetPrivateProfileIntA("stats", "show", 1, ini) != 0;
    v = GetPrivateProfileIntA("stats", "skip_seconds", 20, ini);
    c->skip_ms = (v > 600U ? 20U : v) * 1000UL;
    v = GetPrivateProfileIntA("benchmark", "max_files", 100, ini);
    c->max_files = (v < 1 || v > 999U) ? 100U : v;
    v = GetPrivateProfileIntA("benchmark", "max_frames", 100000, ini);
    c->max_frames = (v < 1000U || v > 500000U) ? 100000U : v;
    n = GetPrivateProfileStringA("screenshot", "format", "bmp", t, sizeof t, ini);
    c->format = (n == 3 && ends(t, "png")) ? 1 : 0;
    n = GetPrivateProfileStringA("screenshot", "gamma", "auto", t, sizeof t, ini);
    c->forced = 0;
    if (!(n == 4 && ends(t, "auto"))) {
        /* the parser is shared with the new code, tested in image_test.c */
        extern unsigned long vo_gamma_parse(const char *);
        unsigned long g = n < sizeof t - 1 ? vo_gamma_parse(t) : 0;

        if (g >= 1000UL && g <= 3000UL)
            c->forced = g;
    }
    c->with_overlay = GetPrivateProfileIntA("screenshot", "include_overlay", 0, ini) != 0;
    GetPrivateProfileStringA("general", "real_dll", "", c->real_dll, sizeof c->real_dll, ini);
    GetPrivateProfileStringA("general", "real_dll3", "", c->real_dll3, sizeof c->real_dll3, ini);
    GetPrivateProfileStringA("output", "benchmarks_dir", "", c->bench_dir, sizeof c->bench_dir, ini);
    GetPrivateProfileStringA("output", "screenshots_dir", "", c->shot_dir, sizeof c->shot_dir, ini);
}

/* ---- the table ---- */
static void current(const char *ini, config *c)
{
    memset(c, 0, sizeof *c);
    c->log = vo_opt_get(ini, VO_O_LOG) != 0;
    c->enabled = vo_opt_get(ini, VO_O_ENABLED) != 0;
    c->size = (int)vo_opt_get(ini, VO_O_SIZE);
    c->corner = (int)vo_opt_get(ini, VO_O_CORNER);
    c->margin = (int)vo_opt_get(ini, VO_O_MARGIN);
    c->rgb = vo_opt_color_rgb((int)vo_opt_get(ini, VO_O_COLOR));
    c->key_rgb = vo_opt_label_rgb((int)vo_opt_get(ini, VO_O_LABEL_COLOR));
    c->background = vo_opt_get(ini, VO_O_BACKGROUND) != 0;
    c->renderer = (int)vo_opt_get(ini, VO_O_RENDERER);
    c->fps = vo_opt_get(ini, VO_O_FPS) != 0;
    c->frame = vo_opt_get(ini, VO_O_FRAMETIME) != 0;
    c->info = vo_opt_get(ini, VO_O_INFO) != 0;
    c->res = vo_opt_get(ini, VO_O_RESOLUTION) != 0;
    c->mem = vo_opt_get(ini, VO_O_MEMORY) != 0;
    c->ram = vo_opt_get(ini, VO_O_RAM) != 0;
    c->start_visible = vo_opt_get(ini, VO_O_START_VISIBLE) != 0;
    vo_opt_hotkey(ini, VO_O_HOTKEY_KEY, VO_O_HOTKEY_ALT, &c->hot_vk, &c->hot_alt);
    vo_opt_hotkey(ini, VO_O_AB_KEY, VO_O_AB_ALT, &c->ab_vk, &c->ab_alt);
    c->ab_shift = vo_opt_get(ini, VO_O_AB_SHIFT) != 0;
    vo_opt_hotkey(ini, VO_O_BENCH_KEY, VO_O_BENCH_ALT, &c->bench_vk, &c->bench_alt);
    vo_opt_hotkey(ini, VO_O_SHOT_KEY, VO_O_SHOT_ALT, &c->shot_vk, &c->shot_alt);
    c->show_stats = vo_opt_get(ini, VO_O_STATS_SHOW) != 0;
    c->skip_ms = (unsigned long)vo_opt_get(ini, VO_O_SKIP_SECONDS) * 1000UL;
    c->max_files = (unsigned)vo_opt_get(ini, VO_O_BENCH_MAX_FILES);
    c->max_frames = (unsigned long)vo_opt_get(ini, VO_O_BENCH_MAX_FRAMES);
    c->format = vo_opt_get(ini, VO_O_SHOT_FORMAT) == 1;
    c->forced = vo_opt_gamma(ini);
    c->with_overlay = vo_opt_get(ini, VO_O_SHOT_OVERLAY) != 0;
    vo_opt_text(ini, VO_O_REAL_DLL, c->real_dll, sizeof c->real_dll);
    vo_opt_text(ini, VO_O_REAL_DLL3, c->real_dll3, sizeof c->real_dll3);
    vo_opt_text(ini, VO_O_BENCHMARKS_DIR, c->bench_dir, sizeof c->bench_dir);
    vo_opt_text(ini, VO_O_SCREENSHOTS_DIR, c->shot_dir, sizeof c->shot_dir);
}

/* Values every option is tried with, besides its own valid ones. */
static const char *const values[] = {
    "", " ", "0", "1", "2", "3", "7", "9", "10", "20", "63", "64", "65", "99", "100", "101", "150",
    "399", "400", "401", "600", "601", "999", "1000", "1001", "1000000", "100000", "500000",
    "500001", "4294967295", "4294967296", "99999999999999999999", "-1", "-0", "-100", "+1",
    " 1", "1 ", "1x", "x1", "0x10", "1.5", "yes", "no", "true", "on", "off", "none", "None",
    "NONE", "nonex", "auto", "AUTO", "Auto ", "glide", "GLIDE", "lfb", "Lfb", "tl", "TR", "bl",
    "BR", "tr ", "xtl", "tlx", "t", "br\r", "white", "Green", "yellow", "cyan", "orange",
    "magenta", "3dfx", "3DFX", "pink", "bmp", "BMP", "png", "PNG", "jpg", "pngx", "xpng",
    "a", "A", "z", "Z", "r", "R", "F1", "f1", "F11", "F12", "F13", "F0", "F", "F01", "F001",
    "F0001", "F1x", "f 1", "[", "~", "\\", "1.0", "1.3", "1.30", "3.0", "3.1", "0.99", "2.999",
    "0.1", "10", "10.0", "1,5", "1.", ".5", "1.3f", "1.3 ", " 1.3", "4.0", "C:\\3dfx",
    "C:\\3dfx\\Shots\\", "C:\\a b\\c", "\\\\srv\\share", "x:\\..\\y", "C:\\WINDOWS\\SYSTEM\\glide2x.dll",
    "glide2x.dll", "abcdefghijklmnopqrstuvwxyz", "0123456789012345", "012345678901234",
    "01234567890123", "tl0123456789012", "tl01234567890123", "\t1", "1\t"
};

static void same(const char *section, const char *key, const char *value)
{
    config a, b;

    set_section = section;
    set_key = key;
    set_value = value;
    legacy("x.ini", &a);
    current("x.ini", &b);
    if (memcmp(&a, &b, sizeof a) != 0) {
        printf("FAIL [%s] %s = \"%s\"\n", section, key, value != NULL ? value : "(missing)");
        failures++;
    }
}

static void test_same_as_0_3_0(void)
{
    unsigned i, v;

    same("", "", NULL);
    for (i = 0; i < VO_O_COUNT; i++) {
        same(vo_opts[i].section, vo_opts[i].key, NULL);
        for (v = 0; v < sizeof values / sizeof values[0]; v++)
            same(vo_opts[i].section, vo_opts[i].key, values[v]);
    }
    /* keys of one section found in another do nothing */
    same("overlay", "key", "F5");
    same("benchmark", "hotkey_key", "F5");
    same("Overlay", "Corner", "BR");              /* names are not case sensitive */
}

/* ---- the table itself ---- */
static void test_table(void)
{
    int i, j, n;

    for (i = 0; i < VO_O_COUNT; i++) {
        const vo_opt *o = &vo_opts[i];

        CHECK(vo_opt_find(o->section, o->key) == i);
        if (o->type == VO_OT_CHOICE) {
            CHECK(o->def == 0 && o->max >= 1 && o->names != NULL);
            for (j = 0; j <= o->max; j++)
                CHECK(o->names[j] != NULL && o->names[j][0] != '\0');
        }
        if (o->type == VO_OT_INT)
            CHECK(o->min <= o->max && (o->quiet || (o->def >= o->min && o->def <= o->max)));
        if (o->type == VO_OT_KEY || o->type == VO_OT_GAMMA)
            CHECK(o->text != NULL && vo_opt_valid(i, o->text));
        for (j = i + 1; j < VO_O_COUNT; j++)
            CHECK(strcasecmp(o->section, vo_opts[j].section) != 0 ||
                  strcasecmp(o->key, vo_opts[j].key) != 0);
    }
    n = 0;
    for (i = 0; i < VO_O_COUNT; i++)
        n++;
    CHECK(n == 36);
    CHECK(vo_opt_find("overlay", "nothing") == -1 && vo_opt_find("", "") == -1);
    CHECK(vo_opts[VO_O_RAM].section[0] == 'o' && !strcmp(vo_opts[VO_O_RAM].key, "ram"));
    CHECK(!strcmp(vo_opts[VO_O_LOG].key, "log") && !strcmp(vo_opts[VO_O_REAL_DLL3].key, "real_dll3"));
}

/* Writing a value the tool accepts must give exactly that value back. */
static void accepted(int id, const char *text, long want)
{
    CHECK(vo_opt_valid(id, text));
    set_section = vo_opts[id].section;
    set_key = vo_opts[id].key;
    set_value = text;
    logs = 0;
    CHECK(vo_opt_get("x.ini", id) == want);
    CHECK(logs == 0);
}

static void refused(int id, const char *text)
{
    CHECK(!vo_opt_valid(id, text));
}

static void test_valid(void)
{
    int i, vk, alt;
    static const char *const keys[] = { "a", "Z", "0", "9", "F1", "f12", "F11", "none", "None" };
    static const char *const bad_keys[] = { "", "F0", "F13", "ab", "[", "F1x", " a", "a ", "Fx" };
    static const char *const gammas[] = { "auto", "AUTO", "1.0", "1", "1.3", "2", "3.0", "3" };
    static const char *const bad_gammas[] = { "", "0.9", "3.1", "4", "x", "1.3x", "-1", "1,3" };
    const vo_opt *o;
    char t[32];

    for (i = 0; i < VO_O_COUNT; i++) {
        long v;

        o = &vo_opts[i];
        switch (o->type) {
        case VO_OT_BOOL:
            accepted(i, "0", 0);
            accepted(i, "1", 1);
            refused(i, "2"); refused(i, ""); refused(i, "yes"); refused(i, "-1"); refused(i, "01");
            break;
        case VO_OT_ALT:
            accepted(i, "0", 0);
            accepted(i, "1", 1);
            accepted(i, "2", 2);
            refused(i, "3"); refused(i, ""); refused(i, "-1"); refused(i, "10");
            break;
        case VO_OT_INT:
            snprintf(t, sizeof t, "%ld", o->min);
            accepted(i, t, o->min);
            snprintf(t, sizeof t, "%ld", o->max);
            accepted(i, t, o->max);
            snprintf(t, sizeof t, "%ld", (o->min + o->max) / 2);
            accepted(i, t, (o->min + o->max) / 2);
            snprintf(t, sizeof t, "%ld", o->def);
            accepted(i, t, o->def);
            snprintf(t, sizeof t, "%ld", o->max + 1);
            refused(i, t);
            if (o->min > 0 && !(o->quiet && o->min - 1 == o->def)) {
                snprintf(t, sizeof t, "%ld", o->min - 1);
                refused(i, t);
            }
            refused(i, ""); refused(i, "-1"); refused(i, "x"); refused(i, "1x");
            refused(i, "99999999999");
            break;
        case VO_OT_CHOICE:
            for (v = 0; v <= o->max; v++) {
                accepted(i, o->names[v], v);
                snprintf(t, sizeof t, "%s", o->names[v]);
                t[0] = (char)(t[0] >= 'a' && t[0] <= 'z' ? t[0] - 32 : t[0]);
                CHECK(vo_opt_valid(i, t));
            }
            refused(i, ""); refused(i, "x"); refused(i, "none");
            snprintf(t, sizeof t, "%sx", o->names[0]);
            refused(i, t);
            break;
        case VO_OT_KEY:
            for (v = 0; v < (long)(sizeof keys / sizeof keys[0]); v++) {
                set_section = o->section;
                set_key = o->key;
                set_value = keys[v];
                CHECK(vo_opt_valid(i, keys[v]));
                vo_opt_hotkey("x.ini", i, i == VO_O_HOTKEY_KEY ? VO_O_HOTKEY_ALT :
                              i == VO_O_AB_KEY ? VO_O_AB_ALT : i == VO_O_BENCH_KEY ?
                              VO_O_BENCH_ALT : VO_O_SHOT_ALT, &vk, &alt);
                CHECK((vk == 0) == (strcasecmp(keys[v], "none") == 0));
            }
            for (v = 0; v < (long)(sizeof bad_keys / sizeof bad_keys[0]); v++)
                refused(i, bad_keys[v]);
            break;
        case VO_OT_GAMMA:
            for (v = 0; v < (long)(sizeof gammas / sizeof gammas[0]); v++)
                CHECK(vo_opt_valid(i, gammas[v]));
            for (v = 0; v < (long)(sizeof bad_gammas / sizeof bad_gammas[0]); v++)
                refused(i, bad_gammas[v]);
            set_section = "screenshot"; set_key = "gamma";
            set_value = "1.3"; CHECK(vo_opt_gamma("x.ini") == 1300UL);
            set_value = "3.0"; CHECK(vo_opt_gamma("x.ini") == 3000UL);
            set_value = "auto"; logs = 0; CHECK(vo_opt_gamma("x.ini") == 0 && logs == 0);
            break;
        case VO_OT_DIR:
            CHECK(vo_opt_valid(i, "") && vo_opt_valid(i, "C:\\3dfx\\Shots"));
            refused(i, "\\\\srv\\share"); refused(i, "C:\\a\\..\\b"); refused(i, "shots");
            refused(i, "C:\\a|b"); refused(i, "C:\\a?");
            break;
        case VO_OT_DLL:
            CHECK(vo_opt_valid(i, "") && vo_opt_valid(i, "C:\\3dfx\\glide2x.dll"));
            refused(i, "C:\\3dfx\\glide2x.exe"); refused(i, "glide2x.dll");
            refused(i, "\\\\srv\\share\\glide2x.dll"); refused(i, "C:\\..\\glide2x.dll");
            break;
        }
    }
    CHECK(!vo_opt_valid(-1, "1") && !vo_opt_valid(VO_O_COUNT, "1") && !vo_opt_valid(0, NULL));
}

/* What an out of range value logs (the tests of overlay and benchmark look for these). */
static void test_logs(void)
{
    set_section = "overlay"; set_key = "margin"; set_value = "65";
    logs = 0;
    CHECK(vo_opt_get("x.ini", VO_O_MARGIN) == 2 && logs == 1);
    set_key = "size"; set_value = "50";
    logs = 0;
    CHECK(vo_opt_get("x.ini", VO_O_SIZE) == 0 && logs == 0);    /* silently automatic */
    set_key = "corner"; set_value = "middle";
    logs = 0;
    CHECK(vo_opt_get("x.ini", VO_O_CORNER) == 0 && logs == 1);
    set_value = NULL;
    logs = 0;
    CHECK(vo_opt_get("x.ini", VO_O_CORNER) == 0 && logs == 0);
}

/* The 0.3.0 chain of tests in vo_core_config, with the keys as numbers. */
static unsigned legacy_conflicts(const vo_keys *k)
{
    unsigned bits = 0;
    int ab = k->ab_vk, bench = k->bench_vk, shot = k->shot_vk;

    if (ab != 0 && ab == k->hot_vk && k->ab_alt == k->hot_alt && !k->ab_shift) {
        bits |= 1;
        ab = 0;
    }
    if (bench != 0 && bench == k->hot_vk && k->bench_alt == k->hot_alt) {
        bits |= 2;
        bench = 0;
    }
    if (shot != 0 && ((shot == k->hot_vk && k->shot_alt == k->hot_alt) ||
                      (shot == bench && k->shot_alt == k->bench_alt)))
        bits |= 4;
    (void)ab;
    return bits;
}

static void test_conflicts(void)
{
    static const int vks[] = { 0, 82, 112, 122 };
    static const int alts[] = { 0, 18, 164 };
    unsigned long n;
    vo_keys k;

    for (n = 0; n < 4UL * 3 * 4 * 3 * 2 * 4 * 3 * 4 * 3; n++) {
        unsigned long m = n;

        k.hot_vk = vks[m % 4]; m /= 4;
        k.hot_alt = alts[m % 3]; m /= 3;
        k.ab_vk = vks[m % 4]; m /= 4;
        k.ab_alt = alts[m % 3]; m /= 3;
        k.ab_shift = (int)(m % 2); m /= 2;
        k.bench_vk = vks[m % 4]; m /= 4;
        k.bench_alt = alts[m % 3]; m /= 3;
        k.shot_vk = vks[m % 4]; m /= 4;
        k.shot_alt = alts[m % 3];
        if (vo_opt_conflicts(&k) != legacy_conflicts(&k)) {
            printf("FAIL: conflicts differ for case %lu\n", n);
            failures++;
            return;
        }
    }
}

int main(void)
{
    test_table();
    test_same_as_0_3_0();
    test_valid();
    test_logs();
    test_conflicts();
    if (failures) {
        printf("%d options test(s) failed\n", failures);
        return 1;
    }
    printf("all options tests passed\n");
    return 0;
}
