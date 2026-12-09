/* Host-side test of the output folders and files, with a fake file system.
 * Build and run with:  make test */
#include <stdio.h>
#include <string.h>
#include <strings.h>
#include "vo_out.h"

static int failures;
#define CHECK(c) do { if (!(c)) { printf("FAIL line %d: %s\n", __LINE__, #c); failures++; } } while (0)

/* ---- fake file system (case-insensitive, like Windows) ---- */
static struct { char path[300]; int dir; } fs[1200];
static int nfs;
static char denied[300];            /* nothing can be created at or below this */
static DWORD last_error;
static UINT drive_type = DRIVE_FIXED;
static int have_ex = 1, ex_ok = 1;
static ULONGLONG free_bytes = 1ULL << 30;
static const char *ini_bench = "", *ini_shots = "";
static const char *exe_path = "C:\\GAMES\\Q\\GLQuake.exe";
static char logbuf[8192];

static int find(const char *p)
{ int i; for (i = 0; i < nfs; i++) if (!strcasecmp(fs[i].path, p)) return i; return -1; }
static void add(const char *p, int dir)
{ snprintf(fs[nfs].path, sizeof fs[nfs].path, "%s", p); fs[nfs].dir = dir; nfs++; }
static int is_denied(const char *p)
{ return denied[0] && !strncasecmp(p, denied, strlen(denied)); }

DWORD GetLastError(void) { return last_error; }
UINT SetErrorMode(UINT m) { (void)m; return 0; }
UINT GetDriveTypeA(const char *r) { (void)r; return drive_type; }
UINT GetWindowsDirectoryA(char *o, UINT n) { snprintf(o, n, "C:\\WINDOWS"); return 10; }
UINT GetSystemDirectoryA(char *o, UINT n) { snprintf(o, n, "C:\\WINDOWS\\SYSTEM"); return 17; }
DWORD GetShortPathNameA(const char *p, char *o, DWORD n)
{   /* the one alias the tests need */
    if (find(p) < 0 && strcasecmp(p, "C:\\WINDOW~1")) return 0;
    snprintf(o, n, "%s", strcasecmp(p, "C:\\WINDOW~1") ? p : "C:\\WINDOWS");
    return (DWORD)strlen(o);
}
DWORD GetFileAttributesA(const char *p)
{
    int i;
    if (!strcasecmp(p, "C:\\WINDOW~1")) return FILE_ATTRIBUTE_DIRECTORY;
    i = find(p);
    if (i < 0) return INVALID_FILE_ATTRIBUTES;
    return fs[i].dir ? FILE_ATTRIBUTE_DIRECTORY : FILE_ATTRIBUTE_NORMAL;
}
BOOL CreateDirectoryA(const char *p, void *s)
{
    (void)s;
    if (is_denied(p)) { last_error = ERROR_ACCESS_DENIED; return 0; }
    if (find(p) >= 0) { last_error = ERROR_ALREADY_EXISTS; return 0; }
    add(p, 1);
    return 1;
}
UINT GetTempFileNameA(const char *d, const char *pre, UINT u, char *o)
{
    (void)pre; (void)u;
    if (is_denied(d)) { last_error = ERROR_ACCESS_DENIED; return 0; }
    snprintf(o, MAX_PATH, "%s\\vo1.tmp", d); add(o, 0); return 1;
}
BOOL DeleteFileA(const char *p)
{ int i = find(p); if (i < 0) return 0; fs[i] = fs[--nfs]; return 1; }
HANDLE CreateFileA(const char *p, DWORD a, DWORD sh, void *se, DWORD disp, DWORD fl, HANDLE t)
{
    (void)a; (void)sh; (void)se; (void)fl; (void)t;
    CHECK(disp == CREATE_NEW);
    if (is_denied(p)) { last_error = ERROR_ACCESS_DENIED; return INVALID_HANDLE_VALUE; }
    if (find(p) >= 0) { last_error = ERROR_FILE_EXISTS; return INVALID_HANDLE_VALUE; }
    add(p, 0);
    return (HANDLE)1;
}
static BOOL fake_ex(const char *d, ULARGE_INTEGER *a, ULARGE_INTEGER *t, ULARGE_INTEGER *f)
{ (void)d; (void)f; a->QuadPart = free_bytes; t->QuadPart = free_bytes; return ex_ok; }
HMODULE GetModuleHandleA(const char *n) { (void)n; return (HMODULE)1; }
FARPROC GetProcAddress(HMODULE m, const char *n)
{ (void)m; (void)n; return have_ex ? (FARPROC)fake_ex : NULL; }
BOOL GetDiskFreeSpaceA(const char *r, DWORD *spc, DWORD *bps, DWORD *fc, DWORD *tc)
{
    CHECK(strlen(r) == 3);
    *spc = 8; *bps = 512; *fc = (DWORD)(free_bytes / 4096); *tc = *fc;
    return 1;
}
DWORD GetModuleFileNameA(HINSTANCE m, char *o, DWORD n)
{ (void)m; snprintf(o, n, "%s", exe_path); return (DWORD)strlen(o); }
DWORD GetPrivateProfileStringA(const char *s, const char *k, const char *d, char *o, DWORD n, const char *f)
{
    (void)f;
    CHECK(!strcmp(s, "output"));
    if (!strcmp(k, "benchmarks_dir")) d = ini_bench;
    if (!strcmp(k, "screenshots_dir")) d = ini_shots;
    snprintf(o, n, "%s", d);
    return (DWORD)strlen(o);
}
/* options.c is linked for the key names only; nothing here asks for a number */
UINT GetPrivateProfileIntA(const char *s, const char *k, int d, const char *f)
{ (void)s; (void)k; (void)f; return (UINT)d; }
void vo_log(const char *m) { strncat(logbuf, m, sizeof logbuf - strlen(logbuf) - 2); strcat(logbuf, "\n"); }
void vo_log_s(const char *m, const char *v)
{ char t[600]; snprintf(t, sizeof t, "%s%s", m, v); vo_log(t); }

#define INI "C:\\GAMES\\Q\\glideovl.ini"
#define DEF_B "C:\\GAMES\\Q\\voodoo-osd\\Benchmarks"
#define DEF_S "C:\\GAMES\\Q\\voodoo-osd\\Screenshots"

static void reset(void)
{
    nfs = 0; denied[0] = '\0'; logbuf[0] = '\0'; drive_type = DRIVE_FIXED;
    have_ex = 1; ex_ok = 1; free_bytes = 1ULL << 30; ini_bench = ini_shots = "";
    exe_path = "C:\\GAMES\\Q\\GLQuake.exe";
    add("C:", 1); add("D:", 1); add("C:\\WINDOWS", 1); add("C:\\WINDOWS\\SYSTEM", 1);
    add("C:\\GAMES", 1); add("C:\\GAMES\\Q", 1);
}

/* The configured folder is refused: default used, logged, nothing created. */
static void rejected(const char *dir)
{
    int before;

    reset();
    before = nfs;
    ini_bench = dir;
    vo_out_init(INI);
    if (strcmp(vo_out_dir(VO_OUT_BENCHMARKS), DEF_B) != 0) {
        printf("FAIL: accepted '%s' -> '%s'\n", dir, vo_out_dir(VO_OUT_BENCHMARKS));
        failures++;
    }
    CHECK(strstr(logbuf, "benchmarks_dir") != NULL);
    CHECK(nfs == before + 3);   /* only voodoo-osd and its two folders */
}

static int finding;
HANDLE FindFirstFileA(const char *p, WIN32_FIND_DATAA *d)
{
    int i, n = 0;
    (void)d;
    for (i = 0; i < nfs; i++)
        n += !fs[i].dir && strstr(fs[i].path, "_frametimes") != NULL;
    CHECK(strstr(p, "Benchmarks\\*_frametimes*.csv") != NULL);
    finding = n - 1;
    return n ? (HANDLE)2 : INVALID_HANDLE_VALUE;
}
BOOL FindNextFileA(HANDLE h, WIN32_FIND_DATAA *d) { (void)h; (void)d; return finding-- > 0; }
BOOL FindClose(HANDLE h) { (void)h; return 1; }

int main(void)
{
    static const SYSTEMTIME when = { 2026, 3, 0, 7, 9, 5, 2, 0 };
    char path[MAX_PATH], big[400];
    int i;

    reset();
    vo_out_init(INI);
    CHECK(!strcmp(vo_out_dir(VO_OUT_BENCHMARKS), DEF_B));
    CHECK(!strcmp(vo_out_dir(VO_OUT_SCREENSHOTS), DEF_S));
    CHECK(find(DEF_B) >= 0 && find(DEF_S) >= 0);
    CHECK(find(DEF_B "\\vo1.tmp") < 0);                 /* the probe is removed */
    CHECK(strstr(logbuf, "invalid") == NULL);

    /* another drive, trailing backslash, missing levels created */
    reset();
    ini_bench = "D:\\bench\\3dfx\\";
    ini_shots = "D:\\My Shots";
    vo_out_init(INI);
    CHECK(!strcmp(vo_out_dir(VO_OUT_BENCHMARKS), "D:\\bench\\3dfx"));
    CHECK(!strcmp(vo_out_dir(VO_OUT_SCREENSHOTS), "D:\\My Shots"));
    CHECK(find("D:\\bench\\3dfx") >= 0 && find("D:\\My Shots") >= 0);

    /* vo_out_check: the same verdicts, and nothing is created */
    {
        int before;
        static const char *const bad[] = {
            "shots", "D:", "D:\\", "\\\\server\\share\\x", "D:\\a\\..\\b", "D:\\a\\CON",
            "D:\\a\\nul.txt", "D:\\a.", "D:\\a \\b", "D:\\a\\b|c", "C:\\WINDOWS\\x",
            "c:\\windows", "C:\\WINDOWS\\SYSTEM\\y", "C:\\WINDOW~1\\z", "C:\\GAMES\\Q\\file.txt\\x", ""
        };

        reset();
        add("C:\\GAMES\\Q\\file.txt", 0);
        before = nfs;
        for (i = 0; i < (int)(sizeof bad / sizeof bad[0]); i++)
            if (vo_out_check(bad[i]) == NULL) {
                printf("FAIL: vo_out_check accepted '%s'\n", bad[i]);
                failures++;
            }
        CHECK(vo_out_check("D:\\bench\\3dfx") == NULL);       /* missing levels are fine */
        CHECK(vo_out_check("C:\\GAMES\\Q\\voodoo-osd") == NULL);
        CHECK(vo_out_check("D:\\My Shots") == NULL);
        CHECK(nfs == before);
        drive_type = DRIVE_REMOTE;
        CHECK(vo_out_check("D:\\bench") != NULL);
        drive_type = DRIVE_CDROM;
        CHECK(vo_out_check("D:\\bench") != NULL);
        drive_type = DRIVE_FIXED;
        memset(big, 'a', sizeof big - 1);
        big[sizeof big - 1] = '\0';
        memcpy(big, "D:\\", 3);
        CHECK(vo_out_check(big) != NULL);
        big[179] = '\0';
        CHECK(vo_out_check(big) == NULL);
        big[180] = '\0';
        big[179] = 'a';
        CHECK(vo_out_check(big) != NULL);
        CHECK(vo_out_check(NULL) != NULL);
    }
    rejected("shots");
    rejected("\\shots");
    rejected("D:shots");
    rejected("D:\\");
    rejected("\\\\server\\share\\x");
    rejected("D:\\a\\..\\b");
    rejected("D:\\a\\.\\b");
    rejected("D:\\a\\\\b");
    rejected("D:\\a.\\b");
    rejected("D:\\a \\b");
    rejected("D:/a/b");
    rejected("D:\\con\\con");               /* device names hang Windows 9x */
    rejected("D:\\x\\NUL.txt");
    rejected("D:\\x\\com1");
    rejected("D:\\x\\Lpt9 .log");
    rejected("C:\\WINDOWS");
    rejected("c:\\windows\\shots");
    rejected("C:\\Windows\\System\\x");
    rejected("C:\\WINDOW~1\\shots");        /* the short name of the same folder */

    memset(big, 'a', sizeof big);
    memcpy(big, "D:\\", 3);
    big[180] = '\0';                        /* 180 characters: no room for a name */
    rejected(big);
    big[300] = 'a'; big[180] = 'a'; big[300] = '\0';
    rejected(big);                          /* longer than the read buffer */

    reset();
    drive_type = DRIVE_REMOTE;              /* a mapped network drive */
    ini_bench = "D:\\net";
    vo_out_init(INI);
    CHECK(!strcmp(vo_out_dir(VO_OUT_BENCHMARKS), DEF_B) && find("D:\\net") < 0);

    reset();
    strcpy(denied, "D:\\locked");           /* cannot be created */
    ini_bench = "D:\\locked\\b";
    vo_out_init(INI);
    CHECK(!strcmp(vo_out_dir(VO_OUT_BENCHMARKS), DEF_B));

    reset();
    add("D:\\ro", 1);
    strcpy(denied, "D:\\ro");               /* exists, but not writable */
    ini_bench = "D:\\ro";
    vo_out_init(INI);
    CHECK(!strcmp(vo_out_dir(VO_OUT_BENCHMARKS), DEF_B));

    reset();
    add("D:\\file", 0);                     /* a file, not a folder */
    ini_bench = "D:\\file";
    vo_out_init(INI);
    CHECK(!strcmp(vo_out_dir(VO_OUT_BENCHMARKS), DEF_B));

    reset();                                /* not even the default works */
    strcpy(denied, "C:\\GAMES\\Q\\voodoo-osd");
    vo_out_init(INI);
    CHECK(!strcmp(vo_out_dir(VO_OUT_BENCHMARKS), ""));
    CHECK(vo_out_create(VO_OUT_BENCHMARKS, &when, "", "txt", 1, path, sizeof path)
          == INVALID_HANDLE_VALUE);

    reset();                                /* DLL inside the Windows folder */
    vo_out_init("C:\\WINDOWS\\SYSTEM\\glideovl.ini");
    CHECK(!strcmp(vo_out_dir(VO_OUT_BENCHMARKS), ""));
    CHECK(find("C:\\WINDOWS\\SYSTEM\\voodoo-osd") < 0);

    /* names: exe, date, time; never an existing file */
    reset();
    vo_out_init(INI);
    CHECK(vo_out_create(VO_OUT_BENCHMARKS, &when, "_frametimes", "csv", 100, path,
                        sizeof path) != INVALID_HANDLE_VALUE);
    CHECK(!strcmp(path, DEF_B "\\GLQuake_2026-03-07_09-05-02_frametimes.csv"));
    CHECK(vo_out_create(VO_OUT_BENCHMARKS, &when, "_frametimes", "csv", 100, path,
                        sizeof path) != INVALID_HANDLE_VALUE);
    CHECK(!strcmp(path, DEF_B "\\GLQuake_2026-03-07_09-05-02_frametimes_2.csv"));
    for (i = 3; i <= 999; i++)
        CHECK(vo_out_create(VO_OUT_BENCHMARKS, &when, "_frametimes", "csv", 100, path,
                            sizeof path) != INVALID_HANDLE_VALUE);
    CHECK(vo_out_create(VO_OUT_BENCHMARKS, &when, "_frametimes", "csv", 100, path,
                        sizeof path) == INVALID_HANDLE_VALUE);

    CHECK(vo_out_count(VO_OUT_BENCHMARKS, "*_frametimes*.csv") == 999);
    reset();
    vo_out_init(INI);
    CHECK(vo_out_count(VO_OUT_BENCHMARKS, "*_frametimes*.csv") == 0);

    /* odd executable names are made safe and cut */
    reset();
    exe_path = "C:\\x\\Mi Juego (\xf1) de nombre largu\xedsimo de verdad.v1.exe";
    vo_out_init(INI);
    vo_out_create(VO_OUT_SCREENSHOTS, &when, "", "png", 1, path, sizeof path);
    CHECK(!strcmp(path, DEF_S "\\Mi_Juego_____de_nombre_largu_sim_2026-03-07_09-05-02.png"));

    /* the folder was removed while the game ran: made again */
    reset();
    vo_out_init(INI);
    CHECK(DeleteFileA(DEF_S));
    CHECK(vo_out_create(VO_OUT_SCREENSHOTS, &when, "", "bmp", 1, path, sizeof path)
          != INVALID_HANDLE_VALUE);
    CHECK(find(DEF_S) >= 0);

    /* free space, with GetDiskFreeSpaceExA and with the Windows 95 fallback */
    for (i = 0; i < 2; i++) {
        reset();
        have_ex = i;
        vo_out_init(INI);
        free_bytes = 2UL << 20;
        CHECK(vo_out_create(VO_OUT_SCREENSHOTS, &when, "", "bmp", 4UL << 20, path,
                            sizeof path) == INVALID_HANDLE_VALUE);
        CHECK(strstr(logbuf, "space") != NULL);
        CHECK(vo_out_create(VO_OUT_SCREENSHOTS, &when, "", "bmp", 4096, path,
                            sizeof path) != INVALID_HANDLE_VALUE);
        free_bytes = 5ULL << 30;            /* more than 32 bits */
        have_ex = 1;
        if (i)
            CHECK(vo_out_create(VO_OUT_SCREENSHOTS, &when, "", "bmp", 4UL << 20, path,
                                sizeof path) != INVALID_HANDLE_VALUE);
    }

    if (failures != 0) {
        printf("%d output test(s) failed\n", failures);
        return 1;
    }
    puts("all output tests passed");
    return 0;
}
