/* voodoo-osd - the table of glideovl.ini options and how they are read.
 * What a missing, empty, out of range or garbage value turns into is what
 * 0.3.0 did, option by option; tests/options_test.c checks it against a copy
 * of the old code. */
#include "vo_opts.h"
#include "vo_image.h"

static const char *const n_renderer[] = { "auto", "glide", "lfb" };
static const char *const n_corner[] = { "tl", "tr", "bl", "br" };
static const char *const n_color[] = { "white", "green", "yellow", "cyan", "orange", "magenta" };
/* "3dfx" is the orange of the logo; gamma brightens it on screen */
static const char *const n_label[] = {
    "3dfx", "white", "green", "yellow", "cyan", "orange", "magenta"
};
static const char *const n_format[] = { "bmp", "png" };

static const unsigned long rgb_color[] = {
    0xFFFFFFUL, 0x00FF00UL, 0xFFFF00UL, 0x00FFFFUL, 0xFF8000UL, 0xFF00FFUL
};
static const unsigned long rgb_label[] = {
    0xFF7800UL, 0xFFFFFFUL, 0x00FF00UL, 0xFFFF00UL, 0x00FFFFUL, 0xFF8000UL, 0xFF00FFUL
};

#define BOOL_(s, k, d) { s, k, VO_OT_BOOL, d, 0, 1, 0, 0, 0 }
#define INT_(s, k, d, lo, hi, q) { s, k, VO_OT_INT, d, lo, hi, 0, 0, q }
#define CHOICE_(s, k, n, c) { s, k, VO_OT_CHOICE, 0, 0, (c) - 1, n, 0, 0 }
#define KEY_(s, k, t) { s, k, VO_OT_KEY, 0, 0, 0, 0, t, 0 }
#define ALT_(s, k, d) { s, k, VO_OT_ALT, d, 0, 2, 0, 0, 0 }

/* The order of the VO_O_* values, which is the order of glideovl.ini. */
const vo_opt vo_opts[VO_O_COUNT] = {
    BOOL_("general", "log", 1),
    { "general", "real_dll", VO_OT_DLL, 0, 0, 0, 0, "", 0 },
    { "general", "real_dll3", VO_OT_DLL, 0, 0, 0, 0, "", 0 },
    { "output", "benchmarks_dir", VO_OT_DIR, 0, 0, 0, 0, "", 0 },
    { "output", "screenshots_dir", VO_OT_DIR, 0, 0, 0, 0, "", 0 },
    INT_("stats", "skip_seconds", 20, 0, 600, 0),
    BOOL_("stats", "show", 1),
    KEY_("benchmark", "key", "F11"),
    ALT_("benchmark", "alt", 1),
    INT_("benchmark", "max_frames", 100000, 1000, 500000, 0),
    INT_("benchmark", "max_files", 100, 1, 999, 0),
    KEY_("screenshot", "key", "F1"),
    ALT_("screenshot", "alt", 1),
    CHOICE_("screenshot", "format", n_format, 2),
    { "screenshot", "gamma", VO_OT_GAMMA, 0, 0, 0, 0, "auto", 0 },
    BOOL_("screenshot", "include_overlay", 0),
    BOOL_("overlay", "enabled", 1),
    CHOICE_("overlay", "renderer", n_renderer, 3),
    INT_("overlay", "size", 0, 100, 400, 1),    /* 0 = automatic; out of range is too */
    CHOICE_("overlay", "corner", n_corner, 4),
    INT_("overlay", "margin", 2, 0, 64, 0),
    CHOICE_("overlay", "color", n_color, 6),
    CHOICE_("overlay", "label_color", n_label, 7),
    BOOL_("overlay", "background", 1),
    BOOL_("overlay", "start_visible", 1),
    KEY_("overlay", "hotkey_key", "R"),
    ALT_("overlay", "hotkey_alt", 1),
    KEY_("overlay", "ab_key", "1"),
    BOOL_("overlay", "ab_shift", 1),
    ALT_("overlay", "ab_alt", 0),
    BOOL_("overlay", "fps", 1),
    BOOL_("overlay", "frametime", 0),
    BOOL_("overlay", "info", 1),
    BOOL_("overlay", "resolution", 0),
    BOOL_("overlay", "memory", 1),
    BOOL_("overlay", "ram", 0)
};

static char lower(char c)
{
    return (c >= 'A' && c <= 'Z') ? (char)(c + ('a' - 'A')) : c;
}

static int same_nocase(const char *a, const char *b)
{
    unsigned i;

    for (i = 0; a[i] != '\0' && lower(a[i]) == lower(b[i]); i++)
        ;
    return a[i] == '\0' && b[i] == '\0';
}

int vo_opt_find(const char *section, const char *key)
{
    int i;

    for (i = 0; i < VO_O_COUNT; i++)
        if (same_nocase(vo_opts[i].section, section) && same_nocase(vo_opts[i].key, key))
            return i;
    return -1;
}

static void log_range(const vo_opt *o)
{
    char m[96];

    vo_strlcpy(m, sizeof m, o->section);
    vo_strlcat(m, sizeof m, ": ");
    vo_strlcat(m, sizeof m, o->key);
    vo_strlcat(m, sizeof m, " out of range (");
    vo_cat_dec(m, sizeof m, (unsigned long)o->min, 0);
    vo_strlcat(m, sizeof m, "..");
    vo_cat_dec(m, sizeof m, (unsigned long)o->max, 0);
    vo_strlcat(m, sizeof m, "), using ");
    vo_cat_dec(m, sizeof m, (unsigned long)o->def, 0);
    vo_log(m);
}

/* The index of the name in 'o' that 'text' (n characters long) is, or -1. */
static int choice_index(const vo_opt *o, const char *text, DWORD n, unsigned size)
{
    int i;

    for (i = 0; n < size - 1 && i <= (int)o->max; i++) {
        /* same length and the end matches: equal */
        if (n == vo_strlen(o->names[i]) && vo_ends_with_nocase(text, o->names[i]))
            return i;
    }
    return -1;
}

long vo_opt_get(const char *ini, int id)
{
    const vo_opt *o = &vo_opts[id];
    char t[16];
    UINT v;
    DWORD n;
    int i;

    switch (o->type) {
    case VO_OT_BOOL:
        return GetPrivateProfileIntA(o->section, o->key, (int)o->def, ini) != 0;
    case VO_OT_INT:
        v = GetPrivateProfileIntA(o->section, o->key, (int)o->def, ini);
        if (v >= (UINT)o->min && v <= (UINT)o->max)
            return (long)v;
        if (!o->quiet)
            log_range(o);
        return o->def;
    case VO_OT_ALT:
        v = GetPrivateProfileIntA(o->section, o->key, (int)o->def, ini);
        return v == 1 ? 1 : (v == 2 ? 2 : 0);
    case VO_OT_CHOICE:
        n = GetPrivateProfileStringA(o->section, o->key, o->names[0], t, sizeof t, ini);
        i = choice_index(o, t, n, sizeof t);
        if (i >= 0)
            return i;
        {
            char m[64];

            vo_strlcpy(m, sizeof m, o->section);
            vo_strlcat(m, sizeof m, ": invalid value, using the default for ");
            vo_log_s(m, o->key);
        }
        return 0;
    default:
        return 0;
    }
}

unsigned vo_opt_text(const char *ini, int id, char *out, unsigned size)
{
    const vo_opt *o = &vo_opts[id];

    return (unsigned)GetPrivateProfileStringA(o->section, o->key, o->text != 0 ? o->text : "",
                                              out, size, ini);
}

int vo_opt_key_parse(const char *k)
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

void vo_opt_hotkey(const char *ini, int key_id, int alt_id, int *vk, int *alt_vk)
{
    char key[16];
    DWORD n = vo_opt_text(ini, key_id, key, sizeof key);

    *vk = n < sizeof key - 1 ? vo_opt_key_parse(key) : 0;
    *alt_vk = 0;
    if (*vk != 0) {
        long alt = vo_opt_get(ini, alt_id);

        /* 1 = either Alt key, 2 = left Alt only (Windows 9x may not tell them apart) */
        *alt_vk = alt == 1 ? VK_MENU : (alt == 2 ? VK_LMENU : 0);
    } else if (key[0] != '\0' && !(key[0] == 'N' || key[0] == 'n')) {
        vo_log_s("overlay: invalid key, hotkey disabled: ", vo_opts[key_id].key);
    }
}

unsigned long vo_opt_gamma(const char *ini)
{
    char t[16];
    unsigned n = vo_opt_text(ini, VO_O_SHOT_GAMMA, t, sizeof t);
    unsigned long v;

    if (n == 4 && vo_ends_with_nocase(t, "auto"))
        return 0;
    v = n < sizeof t - 1 ? vo_gamma_parse(t) : 0;
    if (v >= 1000UL && v <= 3000UL)
        return v;
    vo_log("screenshot: gamma must be auto or 1.0..3.0, using auto");
    return 0;
}

unsigned vo_opt_conflicts(const vo_keys *k)
{
    unsigned bits = 0;
    int bench_vk = k->bench_vk;

    if (k->ab_vk != 0 && k->ab_vk == k->hot_vk && k->ab_alt == k->hot_alt && !k->ab_shift)
        bits |= VO_CONFLICT_AB;
    if (bench_vk != 0 && bench_vk == k->hot_vk && k->bench_alt == k->hot_alt) {
        bits |= VO_CONFLICT_BENCH;
        bench_vk = 0;           /* a disabled key no longer blocks the next one */
    }
    if (k->shot_vk != 0 && ((k->shot_vk == k->hot_vk && k->shot_alt == k->hot_alt) ||
                            (k->shot_vk == bench_vk && k->shot_alt == k->bench_alt)))
        bits |= VO_CONFLICT_SHOT;
    return bits;
}

unsigned long vo_opt_color_rgb(int index)
{
    return index >= 0 && index < 6 ? rgb_color[index] : rgb_color[0];
}

unsigned long vo_opt_label_rgb(int index)
{
    return index >= 0 && index < 7 ? rgb_label[index] : rgb_label[0];
}

/* Only digits, at most 9 of them. */
static int whole_number(const char *t, unsigned long *v)
{
    unsigned i;

    *v = 0;
    for (i = 0; t[i] >= '0' && t[i] <= '9' && i < 9; i++)
        *v = *v * 10UL + (unsigned long)(t[i] - '0');
    return i != 0 && t[i] == '\0';
}

int vo_opt_valid(int id, const char *text)
{
    const vo_opt *o;
    unsigned long v;
    int i;

    if (id < 0 || id >= VO_O_COUNT || text == 0)
        return 0;
    o = &vo_opts[id];
    switch (o->type) {
    case VO_OT_BOOL:
        return (text[0] == '0' || text[0] == '1') && text[1] == '\0';
    case VO_OT_INT:
        return whole_number(text, &v) &&
               ((v >= (unsigned long)o->min && v <= (unsigned long)o->max) ||
                (v == (unsigned long)o->def && o->quiet));
    case VO_OT_ALT:
        return whole_number(text, &v) && v <= 2UL && text[1] == '\0';
    case VO_OT_CHOICE:
        for (i = 0; i <= (int)o->max; i++)
            if (same_nocase(o->names[i], text))
                return 1;
        return 0;
    case VO_OT_KEY:
        return same_nocase("none", text) || vo_opt_key_parse(text) != 0;
    case VO_OT_GAMMA:
        v = vo_gamma_parse(text);
        return same_nocase("auto", text) || (v >= 1000UL && v <= 3000UL);
    case VO_OT_DIR:
    case VO_OT_DLL:
        if (text[0] == '\0')
            return 1;
        return vo_path_is_safe_absolute(text) &&
               (o->type == VO_OT_DIR || vo_ends_with_nocase(text, ".dll"));
    default:
        return 0;
    }
}
