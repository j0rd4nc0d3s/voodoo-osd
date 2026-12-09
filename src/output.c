/* voodoo-osd - output folders and files. [output] in glideovl.ini may move the
 * benchmarks and screenshots out of the game folder, so every path is checked
 * here: a local drive, no tricks in the names, never inside the Windows or
 * system folders. File names are always made by the program and a file that
 * exists is never opened. */
#include "vo_out.h"
#include "vo_opts.h"

#define NAME_ROOM 80        /* "\" + exe + "_date_time" + tag + "_999" + ".ext" */
#define MAX_DIR (MAX_PATH - 1 - NAME_ROOM)
#define EXE_CHARS 32
#define LAST_SUFFIX 999
#define SPARE_BYTES (1UL << 20)     /* left free on the disk after a file */

typedef BOOL (WINAPI *fn_freeex)(const char *, ULARGE_INTEGER *, ULARGE_INTEGER *,
                                 ULARGE_INTEGER *);

static char g_dir[VO_OUT_KINDS][MAX_PATH];

static char upper(char c)
{
    return (c >= 'a' && c <= 'z') ? (char)(c - 'a' + 'A') : c;
}

/* 1 = 'path' is 'dir' or something inside it. */
static int inside(const char *path, const char *dir)
{
    unsigned i, n = vo_strlen(dir);

    while (n > 0 && dir[n - 1] == '\\')
        n--;
    for (i = 0; i < n; i++)
        if (upper(path[i]) != upper(dir[i]))
            return 0;
    return path[n] == '\0' || path[n] == '\\';
}

/* An existing folder in or equal to the Windows or system folder, whatever name
 * (long or short) it was given by. Unknown counts as yes. */
static int is_system(const char *path)
{
    char mine[MAX_PATH], theirs[MAX_PATH], full[MAX_PATH];
    DWORD n;
    int i;

    n = GetShortPathNameA(path, mine, sizeof mine);
    if (n == 0 || n >= sizeof mine)
        return 1;
    for (i = 0; i < 2; i++) {
        n = i == 0 ? GetWindowsDirectoryA(full, sizeof full)
                   : GetSystemDirectoryA(full, sizeof full);
        if (n == 0 || n >= sizeof full)
            return 1;
        n = GetShortPathNameA(full, theirs, sizeof theirs);
        if (n == 0 || n >= sizeof theirs || inside(mine, theirs))
            return 1;
    }
    return 0;
}

/* CON, NUL, COM1...: with or without extension they name a device, and some
 * paths made of them hang Windows 9x. */
static int is_device(const char *name, unsigned len)
{
    static const char *const names[] = { "CON", "PRN", "AUX", "NUL", "CLOCK$", "CONFIG$" };
    unsigned i, j, n = 0;

    while (n < len && name[n] != '.')
        n++;
    while (n > 0 && name[n - 1] == ' ')
        n--;
    for (i = 0; i < sizeof names / sizeof names[0]; i++) {
        for (j = 0; j < n && names[i][j] == upper(name[j]); j++)
            ;
        if (j == n && names[i][j] == '\0')
            return 1;
    }
    if (n != 4 || name[3] < '1' || name[3] > '9')
        return 0;
    return (upper(name[0]) == 'C' && upper(name[1]) == 'O' && upper(name[2]) == 'M') ||
           (upper(name[0]) == 'L' && upper(name[1]) == 'P' && upper(name[2]) == 'T');
}

/* Windows silently drops trailing dots and spaces, so a name that ends in one
 * is not the name it looks like. */
static int names_are_plain(const char *path)
{
    unsigned start = 3, i;

    for (i = 3;; i++) {
        if (path[i] == '\\' || path[i] == '\0') {
            if (i == start || path[i - 1] == '.' || path[i - 1] == ' ' ||
                is_device(path + start, i - start))
                return 0;
            if (path[i] == '\0')
                return 1;
            start = i + 1;
        }
    }
}

/* Makes every missing level of "X:\a\b". Each level is checked before anything
 * is made inside it. Returns NULL, or why the folder cannot be used. */
static const char *make_dir(const char *path)
{
    char part[MAX_PATH];
    unsigned i;

    if (vo_strlen(path) > MAX_DIR)
        return "too long";
    if (path[0] == '\0' || path[1] != ':' || path[2] != '\\')
        return "not on a drive letter";
    for (i = 3;; i++) {
        if (path[i] == '\\' || path[i] == '\0') {
            DWORD attr;

            vo_strlcpy(part, i + 1, path);
            attr = GetFileAttributesA(part);
            if (attr == INVALID_FILE_ATTRIBUTES) {
                if (!CreateDirectoryA(part, NULL) && GetLastError() != ERROR_ALREADY_EXISTS)
                    return "cannot be created";
            } else if (!(attr & FILE_ATTRIBUTE_DIRECTORY)) {
                return "a file is in the way";
            }
            if (is_system(part))
                return "inside the Windows or system folder";
            if (path[i] == '\0')
                return NULL;
        }
    }
}

/* make_dir plus a trial file: read-only media and missing permissions. */
static const char *prepare(const char *path)
{
    char probe[MAX_PATH];
    const char *why = make_dir(path);

    if (why != NULL)
        return why;
    if (GetTempFileNameA(path, "vo", 0, probe) == 0)
        return "not writable";
    if (!DeleteFileA(probe))
        vo_log_s("output: could not remove ", probe);
    return NULL;
}

/* The checks that only apply to a path somebody typed: its form, and a drive
 * that is not a local disk we can write to. */
static const char *check_typed(const char *path)
{
    char root[4];
    UINT type;

    if (!vo_path_is_safe_absolute(path) || !names_are_plain(path))
        return "not a plain X:\\folder path";
    vo_strlcpy(root, sizeof root, path);
    type = GetDriveTypeA(root);
    if (type == DRIVE_REMOTE)
        return "network drive";
    if (type == DRIVE_CDROM)
        return "CD-ROM drive";
    return NULL;
}

/* Existing levels of the path: each must be a folder, none inside the Windows or
 * system folders. The first level that does not exist ends the walk: what would
 * be made there cannot be inside a folder that is not one of those. */
static const char *check_levels(const char *path)
{
    char part[MAX_PATH];
    unsigned i;

    for (i = 3;; i++) {
        if (path[i] == '\\' || path[i] == '\0') {
            DWORD attr;

            vo_strlcpy(part, i + 1, path);
            attr = GetFileAttributesA(part);
            if (attr == INVALID_FILE_ATTRIBUTES)
                return NULL;
            if (!(attr & FILE_ATTRIBUTE_DIRECTORY))
                return "a file is in the way";
            if (is_system(part))
                return "inside the Windows or system folder";
            if (path[i] == '\0')
                return NULL;
        }
    }
}

const char *vo_out_check(const char *path)
{
    const char *why;
    UINT mode;

    if (path == NULL || vo_strlen(path) > MAX_DIR)
        return "too long";
    why = check_typed(path);
    if (why != NULL)
        return why;
    mode = SetErrorMode(SEM_FAILCRITICALERRORS);   /* no "insert a disk" boxes */
    why = check_levels(path);
    SetErrorMode(mode);
    return why;
}

static void choose(int kind, const char *ini, int opt, const char *dll_dir,
                   const char *leaf)
{
    char typed[MAX_PATH];
    const char *why = NULL;
    DWORD n;

    g_dir[kind][0] = '\0';
    n = vo_opt_text(ini, opt, typed, sizeof typed);
    if (n >= sizeof typed - 1) {
        why = "too long";
    } else if (n != 0) {
        if (typed[n - 1] == '\\' && n > 3)
            typed[n - 1] = '\0';
        why = vo_out_check(typed);
        if (why == NULL)
            why = prepare(typed);
        if (why == NULL)
            vo_strlcpy(g_dir[kind], sizeof g_dir[kind], typed);
    }
    if (why != NULL) {
        vo_log_s("output: invalid value, using the default for ", vo_opts[opt].key);
        vo_log_s("output: reason: ", why);
    }
    if (g_dir[kind][0] == '\0') {
        char def[MAX_PATH];

        vo_strlcpy(def, sizeof def, dll_dir);
        vo_strlcat(def, sizeof def, "voodoo-osd\\");
        vo_strlcat(def, sizeof def, leaf);
        why = vo_strlen(dll_dir) + vo_strlen(leaf) + 11 < sizeof def ? prepare(def) : "too long";
        if (why != NULL) {
            vo_log_s("output: no usable folder, nothing will be written for ", vo_opts[opt].key);
            vo_log_s("output: reason: ", why);
            return;
        }
        vo_strlcpy(g_dir[kind], sizeof g_dir[kind], def);
    }
    vo_log_s("output: folder ", g_dir[kind]);
}

void vo_out_init(const char *ini)
{
    char dll_dir[MAX_PATH];
    unsigned i;
    UINT mode;

    vo_strlcpy(dll_dir, sizeof dll_dir, ini);
    i = vo_strlen(dll_dir);
    while (i > 0 && dll_dir[i - 1] != '\\')
        i--;
    dll_dir[i] = '\0';

    mode = SetErrorMode(SEM_FAILCRITICALERRORS);   /* no "insert a disk" boxes */
    choose(VO_OUT_BENCHMARKS, ini, VO_O_BENCHMARKS_DIR, dll_dir, "Benchmarks");
    choose(VO_OUT_SCREENSHOTS, ini, VO_O_SCREENSHOTS_DIR, dll_dir, "Screenshots");
    SetErrorMode(mode);
}

const char *vo_out_dir(int kind)
{
    return kind >= 0 && kind < VO_OUT_KINDS ? g_dir[kind] : "";
}

/* GetDiskFreeSpaceExA is missing on the first Windows 95. */
static int has_room(const char *dir, unsigned long need)
{
    fn_freeex ex;
    DWORD per_cluster, per_sector, free_clusters, clusters, unit;
    char root[4];
    HMODULE k;

    need = need > 0xFFFFFFFFUL - SPARE_BYTES ? 0xFFFFFFFFUL : need + SPARE_BYTES;
    k = GetModuleHandleA("kernel32.dll");
    ex = k != NULL ? (fn_freeex)GetProcAddress(k, "GetDiskFreeSpaceExA") : NULL;
    if (ex != NULL) {
        ULARGE_INTEGER avail, total;

        return ex(dir, &avail, &total, NULL) && (avail.HighPart != 0 || avail.LowPart >= need);
    }
    vo_strlcpy(root, sizeof root, dir);
    if (!GetDiskFreeSpaceA(root, &per_cluster, &per_sector, &free_clusters, &clusters))
        return 0;
    unit = per_cluster * per_sector;
    return unit != 0 && free_clusters >= need / unit + (need % unit != 0);
}

/* Appends v with at least 'digits' digits. */
static void add_num(char *d, unsigned size, unsigned v, int digits)
{
    char num[12];
    unsigned i = sizeof num - 1;

    num[i] = '\0';
    do {
        num[--i] = (char)('0' + v % 10U);
        v /= 10U;
        digits--;
    } while ((v != 0 || digits > 0) && i > 0);
    vo_strlcat(d, size, num + i);
}

void vo_out_exe(char *out, unsigned size)
{
    char full[MAX_PATH];
    unsigned i, start = 0, end, n = 0;
    DWORD len = GetModuleFileNameA(NULL, full, sizeof full);

    if (len == 0 || len >= sizeof full)
        len = 0;
    full[len] = '\0';
    for (i = 0; i < len; i++)
        if (full[i] == '\\')
            start = i + 1;
    end = len;
    for (i = start; i < len; i++)
        if (full[i] == '.')
            end = i;
    for (i = start; i < end && n + 1 < size; i++) {
        char c = full[i];

        if (!((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') ||
              (c >= '0' && c <= '9') || c == '-' || c == '.'))
            c = '_';
        out[n++] = c;
    }
    out[n] = '\0';
    if (n == 0)
        vo_strlcpy(out, size, "game");
}

unsigned vo_out_count(int kind, const char *pattern)
{
    char path[MAX_PATH];
    WIN32_FIND_DATAA found;
    const char *dir = vo_out_dir(kind);
    HANDLE h;
    unsigned n = 0;

    if (dir[0] == '\0')
        return 0;
    vo_strlcpy(path, sizeof path, dir);
    vo_strlcat(path, sizeof path, "\\");
    vo_strlcat(path, sizeof path, pattern);
    h = FindFirstFileA(path, &found);
    if (h == INVALID_HANDLE_VALUE)
        return 0;
    do {
        n++;
    } while (n < 10000U && FindNextFileA(h, &found));
    if (!FindClose(h))
        vo_log("output: FindClose failed");
    return n;
}

HANDLE vo_out_create(int kind, const SYSTEMTIME *when, const char *tag, const char *ext,
                     unsigned long need, char *path, unsigned size)
{
    char base[MAX_PATH];
    char exe[EXE_CHARS + 1];
    const char *dir = vo_out_dir(kind);
    const char *why;
    HANDLE h = INVALID_HANDLE_VALUE;
    unsigned n;
    UINT mode;

    if (dir[0] == '\0' || size < MAX_PATH)
        return INVALID_HANDLE_VALUE;
    vo_out_exe(exe, sizeof exe);
    vo_strlcpy(base, sizeof base, dir);
    vo_strlcat(base, sizeof base, "\\");
    vo_strlcat(base, sizeof base, exe);
    vo_strlcat(base, sizeof base, "_");
    add_num(base, sizeof base, when->wYear, 4);
    vo_strlcat(base, sizeof base, "-");
    add_num(base, sizeof base, when->wMonth, 2);
    vo_strlcat(base, sizeof base, "-");
    add_num(base, sizeof base, when->wDay, 2);
    vo_strlcat(base, sizeof base, "_");
    add_num(base, sizeof base, when->wHour, 2);
    vo_strlcat(base, sizeof base, "-");
    add_num(base, sizeof base, when->wMinute, 2);
    vo_strlcat(base, sizeof base, "-");
    add_num(base, sizeof base, when->wSecond, 2);
    vo_strlcat(base, sizeof base, tag);

    mode = SetErrorMode(SEM_FAILCRITICALERRORS);
    why = make_dir(dir);        /* it may have been removed or replaced */
    if (why == NULL && !has_room(dir, need))
        why = "not enough free space";
    for (n = 1; why == NULL && n <= LAST_SUFFIX; n++) {
        DWORD err;

        vo_strlcpy(path, size, base);
        if (n > 1) {
            vo_strlcat(path, size, "_");
            add_num(path, size, n, 1);
        }
        vo_strlcat(path, size, ".");
        vo_strlcat(path, size, ext);
        h = CreateFileA(path, GENERIC_WRITE, 0, NULL, CREATE_NEW, FILE_ATTRIBUTE_NORMAL, NULL);
        if (h != INVALID_HANDLE_VALUE)
            break;
        err = GetLastError();
        if (err != ERROR_FILE_EXISTS && err != ERROR_ALREADY_EXISTS)
            why = "the file cannot be created";
    }
    SetErrorMode(mode);
    if (h == INVALID_HANDLE_VALUE) {
        vo_log_s("output: nothing written: ", why != NULL ? why : "too many files");
        vo_log_s("output: folder ", dir);
    }
    return h;
}
