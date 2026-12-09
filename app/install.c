/* voodoo-osd.exe - installing the proxies in a game folder and taking them out.
 * What it may touch is a short, closed list (CLAUDE.md, "Security rules for the
 * configuration tool"): our two DLLs, glideovl.ini, glideovl.log. A DLL is "ours"
 * only if its version resource says so (verinfo.c); a file that is not ours is
 * never replaced or deleted, and if one is in the way nothing at all is done. */
#include "app.h"

#define SUFFIX ".vo-new"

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

static void join(char *out, unsigned size, const char *dir, const char *name)
{
    vo_strlcpy(out, size, dir);
    vo_strlcat(out, size, "\\");
    vo_strlcat(out, size, name);
}

static int is_file(const char *path)
{
    DWORD a = GetFileAttributesA(path);

    return a != INVALID_FILE_ATTRIBUTES && !(a & FILE_ATTRIBUTE_DIRECTORY);
}

int inst_folder_ok(const char *dir, const char **why)
{
    const char *w;

    w = dir == NULL ? "empty" : vo_out_check(dir);
    if (w == NULL) {
        DWORD a = GetFileAttributesA(dir);

        if (a == INVALID_FILE_ATTRIBUTES || !(a & FILE_ATTRIBUTE_DIRECTORY))
            w = "the folder does not exist";
    }
    if (why != NULL)
        *why = w;
    return w == NULL;
}

/* Folder names that say nothing about the game (Unreal Gold keeps its program in
 * "System"): the name of the game's folder above is used with them. */
static int generic_name(const char *s, unsigned len)
{
    static const char *const names[] = { "system", "bin", "binaries", "release", "game", "exe", "glide" };
    unsigned i, j;

    for (i = 0; i < sizeof names / sizeof names[0]; i++) {
        for (j = 0; j < len && names[i][j] != '\0' && lower(s[j]) == names[i][j]; j++)
            ;
        if (j == len && names[i][j] == '\0')
            return 1;
    }
    return 0;
}

/* Copies the safe characters of s[from..to) to out[o..], at most 'room' of them. */
static unsigned safe_copy(const char *s, unsigned from, unsigned to, char *out, unsigned o, unsigned room)
{
    unsigned i;

    for (i = from; i < to && room > 0; i++, room--) {
        char c = s[i];

        if (!((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') ||
              c == '-' || c == '_' || c == '.'))
            c = '_';
        out[o++] = c;
    }
    return o;
}

/* The game's folder name, made safe to be a folder name of ours: letters, digits,
 * '.', '-' and '_' only, no leading or trailing dot, at most 32 characters. A
 * name like "System" is preceded by the folder above it. */
void inst_game_name(const char *game_dir, char *out, unsigned size)
{
    unsigned n = vo_strlen(game_dir), start, o = 0, i;

    while (n > 3 && game_dir[n - 1] == '\\')
        n--;
    for (start = n; start > 0 && game_dir[start - 1] != '\\'; start--)
        ;
    if (size < 34) {
        out[0] = '\0';
        return;
    }
    if (generic_name(game_dir + start, n - start) && start > 3) {
        unsigned pstart;

        for (pstart = start - 1; pstart > 0 && game_dir[pstart - 1] != '\\'; pstart--)
            ;
        o = safe_copy(game_dir, pstart, start - 1, out, 0, 20);
        out[o++] = '_';
    }
    o = safe_copy(game_dir, start, n, out, o, 32 - o);
    out[o] = '\0';
    while (o > 0 && out[o - 1] == '.')
        out[--o] = '\0';
    for (i = 0; out[i] == '.'; i++)
        out[i] = '_';
    if (o == 0)
        vo_strlcpy(out, size, "game");
}

static void note(inst_plan *p, const char *text)
{
    if (p->why[0] == '\0')
        vo_strlcpy(p->why, sizeof p->why, text);
}

static void plan_dll(inst_plan *p, inst_item *it, const char *name)
{
    char sv[24], dv[24];
    int sk, dk;

    vo_strlcpy(it->name, sizeof it->name, name);
    join(it->src, sizeof it->src, p->tool_dir, name);
    join(it->dst, sizeof it->dst, p->game_dir, name);
    sk = app_dll_kind(it->src, sv, sizeof sv);
    dk = app_dll_kind(it->dst, dv, sizeof dv);
    vo_strlcpy(it->src_version, sizeof it->src_version, sv);
    vo_strlcpy(it->dst_version, sizeof it->dst_version, dv);
    if (sk != DLL_OURS) {
        it->action = ACT_NO_SOURCE;
        note(p, "The DLL next to this program is missing or is not a voodoo-osd DLL.");
    } else if (dk == DLL_NONE) {
        it->action = ACT_COPY;
    } else if (dk == DLL_OTHER) {
        it->action = ACT_BLOCKED;
        note(p, "A DLL that is not voodoo-osd is already in the game folder. "
                "Move it away by hand first; nothing was changed.");
    } else if (lstrcmpA(sv, dv) == 0) {
        it->action = ACT_KEEP;
    } else {
        it->action = ACT_UPDATE;
    }
}

int inst_plan_make(inst_plan *p, const char *tool_dir, const char *game_dir, int want2, int want3)
{
    const char *why = NULL;
    unsigned i;
    char *z = (char *)p;

    for (i = 0; i < sizeof *p; i++)
        z[i] = 0;
    if (!inst_folder_ok(game_dir, &why)) {
        vo_strlcpy(p->why, sizeof p->why, why != NULL ? why : "?");
        p->blocked = 1;
        return 0;
    }
    vo_strlcpy(p->tool_dir, sizeof p->tool_dir, tool_dir);
    vo_strlcpy(p->game_dir, sizeof p->game_dir, game_dir);
    inst_game_name(game_dir, p->game, sizeof p->game);
    if (same_nocase(tool_dir, game_dir)) {
        vo_strlcpy(p->why, sizeof p->why, "This is the folder of the tool, not a game folder.");
        p->blocked = 1;
        return 0;
    }
    if (!want2 && !want3) {
        vo_strlcpy(p->why, sizeof p->why, "Choose glide2x, glide3x or both.");
        p->blocked = 1;
        return 0;
    }
    if (want2)
        plan_dll(p, &p->item[p->n++], "glide2x.dll");
    if (want3)
        plan_dll(p, &p->item[p->n++], "glide3x.dll");
    {
        inst_item *it = &p->item[p->n++];

        vo_strlcpy(it->name, sizeof it->name, "glideovl.ini");
        join(it->src, sizeof it->src, p->tool_dir, it->name);
        join(it->dst, sizeof it->dst, p->game_dir, it->name);
        if (is_file(it->dst)) {
            it->action = ACT_KEEP;      /* never overwritten */
        } else if (is_file(it->src)) {
            it->action = ACT_COPY;
        } else {
            it->action = ACT_NO_SOURCE;
            note(p, "The glideovl.ini next to this program is missing.");
        }
    }
    for (i = 0; i < (unsigned)p->n; i++) {
        if (p->item[i].action == ACT_BLOCKED || p->item[i].action == ACT_NO_SOURCE)
            p->blocked = 1;
        if (p->item[i].action == ACT_COPY || p->item[i].action == ACT_UPDATE)
            p->will_change = 1;
    }
    return !p->blocked;
}

static void fail(char *err, unsigned size, const char *what, const char *name)
{
    vo_strlcpy(err, size, what);
    vo_strlcat(err, size, " ");
    vo_strlcat(err, size, name);
}

/* Puts a copy of our DLL at dst: through a temporary name, checked, then moved;
 * an existing file at dst is replaced only if it is ours. */
static int put_dll(const inst_item *it, char *err, unsigned size)
{
    char tmp[MAX_PATH], v[24], api[8];
    int kind;

    vo_strlcpy(tmp, sizeof tmp, it->dst);
    vo_strlcat(tmp, sizeof tmp, SUFFIX);
    vo_strlcpy(api, sizeof api, it->name);          /* "glide2x" */
    kind = app_dll_kind_named(tmp, api, v, sizeof v);
    if (kind == DLL_OTHER || (kind == DLL_OURS && !DeleteFileA(tmp))) {
        fail(err, size, "A file is in the way:", tmp);
        return 0;
    }
    if (!CopyFileA(it->src, tmp, TRUE)) {
        fail(err, size, "Cannot copy", it->name);
        return 0;
    }
    if (app_dll_kind_named(tmp, api, v, sizeof v) != DLL_OURS || lstrcmpA(v, it->src_version) != 0) {
        (void)DeleteFileA(tmp);
        fail(err, size, "The copy is not what was meant:", it->name);
        return 0;
    }
    kind = app_dll_kind(it->dst, v, sizeof v);          /* now, not when the plan was made */
    if (kind == DLL_OTHER || (it->action == ACT_COPY && kind != DLL_NONE)) {
        (void)DeleteFileA(tmp);
        fail(err, size, "The game folder changed meanwhile:", it->name);
        return 0;
    }
    if (kind == DLL_OURS) {
        (void)SetFileAttributesA(it->dst, FILE_ATTRIBUTE_NORMAL);
        if (!DeleteFileA(it->dst)) {
            (void)DeleteFileA(tmp);
            fail(err, size, "Cannot replace (is the game running?)", it->name);
            return 0;
        }
    }
    if (!MoveFileA(tmp, it->dst)) {
        (void)DeleteFileA(tmp);
        fail(err, size, "Cannot put in place", it->name);
        return 0;
    }
    return 1;
}

/* The new game's glideovl.ini: the template, with the two output folders of the
 * game under the tool's own folder (Benchmarks\<game>, Screenshots\<game>). */
static int put_ini(const inst_plan *p, const inst_item *it, char *err, unsigned size)
{
    static cfg_t c;
    char dir[MAX_PATH], name[40];

    if (!CopyFileA(it->src, it->dst, TRUE)) {           /* TRUE: never over an existing file */
        fail(err, size, "Cannot copy", it->name);
        return 0;
    }
    if (!cfg_load(&c, it->dst))
        return 1;                                       /* the copy is there; the folders stay default */
    c.backed_up = 1;                                    /* it is new: nothing to keep */
    vo_strlcpy(name, sizeof name, p->game);
    join(dir, sizeof dir, p->tool_dir, "Benchmarks");
    vo_strlcat(dir, sizeof dir, "\\");
    vo_strlcat(dir, sizeof dir, name);
    if (!cfg_set(&c, VO_O_BENCHMARKS_DIR, dir))
        return 1;
    join(dir, sizeof dir, p->tool_dir, "Screenshots");
    vo_strlcat(dir, sizeof dir, "\\");
    vo_strlcat(dir, sizeof dir, name);
    if (!cfg_set(&c, VO_O_SCREENSHOTS_DIR, dir)) {
        (void)cfg_set(&c, VO_O_BENCHMARKS_DIR, "");
        return 1;
    }
    (void)cfg_save(&c, err, size);                      /* a failure leaves the plain copy */
    err[0] = '\0';
    return 1;
}

int inst_apply(const inst_plan *p, char *err, unsigned size)
{
    int i;

    err[0] = '\0';
    if (p->blocked) {
        vo_strlcpy(err, size, p->why[0] != '\0' ? p->why : "Nothing was changed.");
        return 0;
    }
    if (!inst_folder_ok(p->game_dir, NULL)) {
        vo_strlcpy(err, size, "The game folder cannot be used.");
        return 0;
    }
    for (i = 0; i < p->n; i++) {
        const inst_item *it = &p->item[i];

        if (it->action != ACT_COPY && it->action != ACT_UPDATE)
            continue;
        if (!same_nocase(it->name, "glideovl.ini")) {
            if (!put_dll(it, err, size))
                return 0;
        } else if (!put_ini(p, it, err, size)) {
            return 0;
        }
    }
    return 1;
}

/* ---- which Glide does a game .exe use ---- */

typedef struct {
    HANDLE h;
} file_t;

static int file_read(void *ctx, unsigned long off, void *buf, unsigned n)
{
    file_t *f = (file_t *)ctx;
    DWORD got = 0;

    if (SetFilePointer(f->h, (LONG)off, NULL, FILE_BEGIN) == 0xFFFFFFFFUL)
        return 0;
    return ReadFile(f->h, buf, n, &got, NULL) && got == n;
}

int inst_scan_exe(const char *exe, pe_glide *g)
{
    file_t f;
    DWORD size;
    int r;

    f.h = CreateFileA(exe, GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE, NULL, OPEN_EXISTING,
                      FILE_ATTRIBUTE_NORMAL, NULL);
    if (f.h == INVALID_HANDLE_VALUE)
        return PE_READ;
    size = GetFileSize(f.h, NULL);
    if (size == 0xFFFFFFFFUL || size > 0x7FFFFFFFUL) {
        (void)CloseHandle(f.h);
        return PE_READ;
    }
    r = pe_glide_scan(file_read, &f, size, g);
    (void)CloseHandle(f.h);
    return r;
}

static int remove_file(const char *path)
{
    (void)SetFileAttributesA(path, FILE_ATTRIBUTE_NORMAL);
    return DeleteFileA(path);
}

int inst_uninstall(const char *game_dir, const uninst_opts *o, uninst_result *r, char *err,
                   unsigned size)
{
    static const char *const dlls[] = { "glide2x.dll", "glide3x.dll" };
    const char *why = NULL;
    char path[MAX_PATH], v[24];
    unsigned i;
    char *z = (char *)r;

    for (i = 0; i < sizeof *r; i++)
        z[i] = 0;
    err[0] = '\0';
    if (!inst_folder_ok(game_dir, &why)) {
        vo_strlcpy(err, size, why != NULL ? why : "?");
        return 0;
    }
    for (i = 0; i < 2; i++) {
        int kind;

        join(path, sizeof path, game_dir, dlls[i]);
        kind = app_dll_kind(path, v, sizeof v);
        if (kind == DLL_OTHER) {
            r->kept_foreign++;
        } else if (kind == DLL_OURS) {
            if (remove_file(path))
                r->removed_dlls++;
            else
                fail(err, size, "Cannot delete (is the game running?)", dlls[i]);
        }
    }
    if (o->del_ini) {
        join(path, sizeof path, game_dir, "glideovl.ini");
        if (is_file(path) && remove_file(path))
            r->removed_ini = 1;
    }
    if (o->del_log) {
        join(path, sizeof path, game_dir, "glideovl.log");
        if (is_file(path) && remove_file(path))
            r->removed_log = 1;
    }
    return err[0] == '\0';
}
