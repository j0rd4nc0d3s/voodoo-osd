/* voodoo-osd.exe - the settings of one glideovl.ini. Values are kept as the text
 * that goes in the file; what is "current" is what the proxy would read, because
 * it is read through the same table (src/options.c). Only keys that changed are
 * written, with WritePrivateProfileStringA: the Windows engine that reads the
 * file also keeps its comments and the keys it does not know. */
#include "app.h"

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

int cfg_ini_ok(const char *path, const char **why)
{
    char dir[MAX_PATH];
    const char *w = NULL;

    if (path == NULL || !vo_path_is_safe_absolute(path)) {
        w = "not a plain X:\\folder\\glideovl.ini path";
    } else {
        unsigned i;

        for (i = vo_strlen(path); i > 0 && path[i - 1] != '\\'; i--)
            ;
        if (!same_nocase(path + i, "glideovl.ini")) {
            w = "the file must be named glideovl.ini";
        } else {
            vo_strlcpy(dir, i > 3 ? i : i + 1, path);   /* the folder, "C:\" keeps its slash */
            w = vo_out_check(dir);
        }
    }
    if (why != NULL)
        *why = w;
    return w == NULL;
}

static void key_text(int vk, char *out, unsigned size)
{
    out[0] = '\0';
    if (vk == 0) {
        vo_strlcpy(out, size, "none");
    } else if (vk >= VK_F1 && vk < VK_F1 + 12) {
        vo_strlcpy(out, size, "F");
        vo_cat_dec(out, size, (unsigned long)(vk - VK_F1 + 1), 0);
    } else if (size > 1) {
        out[0] = (char)vk;
        out[1] = '\0';
    }
}

/* 1300 -> "1.3", 1000 -> "1.0", 2250 -> "2.25" */
static void gamma_text(unsigned long milli, char *out, unsigned size)
{
    unsigned n;

    out[0] = '\0';
    vo_cat_dec(out, size, milli, 3);
    for (n = vo_strlen(out); n > 0 && out[n - 1] == '0' && out[n - 2] != '.'; n--)
        out[n - 1] = '\0';
}

/* The value the proxy reads for one option, written the way the tool writes it. */
static void effective(const char *ini, int id, char *out, unsigned size)
{
    const vo_opt *o = &vo_opts[id];
    char raw[CFG_TEXT];
    long v;

    out[0] = '\0';
    switch (o->type) {
    case VO_OT_BOOL:
    case VO_OT_INT:
    case VO_OT_ALT:
        vo_cat_dec(out, size, (unsigned long)vo_opt_get(ini, id), 0);
        break;
    case VO_OT_CHOICE:
        v = vo_opt_get(ini, id);
        vo_strlcpy(out, size, o->names[v]);
        break;
    case VO_OT_KEY:
        vo_opt_text(ini, id, raw, sizeof raw);
        key_text(raw[0] != '\0' && vo_strlen(raw) < 15 ? vo_opt_key_parse(raw) : 0, out, size);
        break;
    case VO_OT_GAMMA:
        v = (long)vo_opt_gamma(ini);
        if (v == 0)
            vo_strlcpy(out, size, "auto");
        else
            gamma_text((unsigned long)v, out, size);
        break;
    default:
        vo_opt_text(ini, id, out, size);
        break;
    }
}

void cfg_default_text(int id, char *out, unsigned size)
{
    const vo_opt *o = &vo_opts[id];

    out[0] = '\0';
    switch (o->type) {
    case VO_OT_CHOICE:
        vo_strlcpy(out, size, o->names[0]);
        break;
    case VO_OT_KEY:
    case VO_OT_GAMMA:
        vo_strlcpy(out, size, o->text);
        break;
    case VO_OT_DIR:
    case VO_OT_DLL:
        break;
    default:
        vo_cat_dec(out, size, (unsigned long)o->def, 0);
        break;
    }
}

int cfg_load(cfg_t *c, const char *ini)
{
    int i;
    const char *why;

    if (!cfg_ini_ok(ini, &why))
        return 0;
    vo_strlcpy(c->ini, sizeof c->ini, ini);
    for (i = 0; i < VO_O_COUNT; i++) {
        effective(ini, i, c->orig[i], sizeof c->orig[i]);
        vo_strlcpy(c->cur[i], sizeof c->cur[i], c->orig[i]);
    }
    c->backed_up = 0;
    return 1;
}

void cfg_defaults(cfg_t *c)
{
    int i;

    for (i = 0; i < VO_O_COUNT; i++)
        cfg_default_text(i, c->cur[i], sizeof c->cur[i]);
}

int cfg_dirty(const cfg_t *c)
{
    int i;

    for (i = 0; i < VO_O_COUNT; i++)
        if (lstrcmpA(c->cur[i], c->orig[i]) != 0)
            return 1;
    return 0;
}

/* The text in the form it is written: names in lower case, keys in upper case. */
static void canonical(int id, const char *text, char *out, unsigned size)
{
    const vo_opt *o = &vo_opts[id];

    vo_strlcpy(out, size, text);
    if (o->type == VO_OT_CHOICE) {
        int k;

        for (k = 0; k <= (int)o->max; k++)
            if (same_nocase(o->names[k], text))
                vo_strlcpy(out, size, o->names[k]);
    } else if (o->type == VO_OT_KEY) {
        unsigned i;

        if (same_nocase("none", text))
            vo_strlcpy(out, size, "none");
        else
            for (i = 0; out[i] != '\0'; i++)
                if (out[i] >= 'a' && out[i] <= 'z')
                    out[i] = (char)(out[i] - 'a' + 'A');
    } else if (o->type == VO_OT_GAMMA && same_nocase("auto", text)) {
        vo_strlcpy(out, size, "auto");
    } else if (o->type == VO_OT_INT || o->type == VO_OT_BOOL || o->type == VO_OT_ALT) {
        unsigned long v = 0;
        unsigned i;

        for (i = 0; text[i] >= '0' && text[i] <= '9' && i < 9; i++)
            v = v * 10UL + (unsigned long)(text[i] - '0');
        out[0] = '\0';
        vo_cat_dec(out, size, v, 0);
    }
}

int cfg_set(cfg_t *c, int id, const char *text)
{
    char t[CFG_TEXT];

    if (id < 0 || id >= VO_O_COUNT || text == NULL || vo_strlen(text) >= CFG_TEXT)
        return 0;
    if (!vo_opt_valid(id, text))
        return 0;
    if (vo_opts[id].type == VO_OT_DIR && text[0] != '\0' && vo_out_check(text) != NULL)
        return 0;
    canonical(id, text, t, sizeof t);
    vo_strlcpy(c->cur[id], sizeof c->cur[id], t);
    return 1;
}

long cfg_num(const cfg_t *c, int id)
{
    const vo_opt *o = &vo_opts[id];
    unsigned long v = 0;
    unsigned i;

    if (o->type == VO_OT_CHOICE) {
        int k;

        for (k = 0; k <= (int)o->max; k++)
            if (same_nocase(o->names[k], c->cur[id]))
                return k;
        return -1;
    }
    for (i = 0; c->cur[id][i] >= '0' && c->cur[id][i] <= '9' && i < 9; i++)
        v = v * 10UL + (unsigned long)(c->cur[id][i] - '0');
    return (long)v;
}

static void fail(char *err, unsigned size, const char *what, const char *key)
{
    vo_strlcpy(err, size, what);
    if (key != NULL) {
        vo_strlcat(err, size, " ");
        vo_strlcat(err, size, key);
    }
}

int cfg_save(cfg_t *c, char *err, unsigned size)
{
    char now[CFG_TEXT];
    int i;

    err[0] = '\0';
    for (i = 0; i < VO_O_COUNT; i++) {
        if (lstrcmpA(c->cur[i], c->orig[i]) != 0 && !cfg_set(c, i, c->cur[i])) {
            fail(err, size, "Not a valid value for", vo_opts[i].key);
            return 0;
        }
    }
    if (!cfg_dirty(c))
        return 1;
    if (!c->backed_up) {
        char bak[MAX_PATH];

        vo_strlcpy(bak, sizeof bak, c->ini);
        vo_strlcat(bak, sizeof bak, ".bak");
        if (!CopyFileA(c->ini, bak, FALSE)) {
            fail(err, size, "Cannot make the backup copy", "glideovl.ini.bak");
            return 0;
        }
        c->backed_up = 1;
    }
    for (i = 0; i < VO_O_COUNT; i++) {
        if (lstrcmpA(c->cur[i], c->orig[i]) == 0)
            continue;
        if (!WritePrivateProfileStringA(vo_opts[i].section, vo_opts[i].key, c->cur[i], c->ini)) {
            fail(err, size, "Cannot write", vo_opts[i].key);
            return 0;
        }
    }
    (void)WritePrivateProfileStringA(NULL, NULL, NULL, c->ini);    /* Windows 9x: flush its cache */
    /* what the proxy will read must be what was meant */
    for (i = 0; i < VO_O_COUNT; i++) {
        effective(c->ini, i, now, sizeof now);
        if (lstrcmpA(now, c->cur[i]) != 0) {
            fail(err, size, "The file does not read back as written:", vo_opts[i].key);
            return 0;
        }
        vo_strlcpy(c->orig[i], sizeof c->orig[i], now);
    }
    return 1;
}
