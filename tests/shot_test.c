/* Host-side test of src/shot.c: which gamma is applied, how the frame buffer is
 * read and the life of the writer thread, all faked. Run with: make test */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "vo_shot.h"
#include "vo_image.h"
#include "vo_out.h"

static int failures;
#define CHECK(c) do { if (!(c)) { printf("FAIL line %d: %s\n", __LINE__, #c); failures++; } } while (0)

static char logbuf[8192];
static void logline(const char *a, const char *b)
{ size_t n = strlen(logbuf); snprintf(logbuf + n, sizeof logbuf - n, "%s%s\n", a, b); }
void vo_log(const char *m) { logline(m, ""); }
void vo_log_s(const char *m, const char *v) { logline(m, v); }
void vo_log_n(const char *m, unsigned long v) { char t[24]; snprintf(t, sizeof t, "%lu", v); logline(m, t); }

static const char *ini_format = "bmp", *ini_gamma = "auto";
static int ini_overlay;
DWORD GetPrivateProfileStringA(const char *sec, const char *k, const char *d, char *o, DWORD n, const char *f)
{
    (void)f; (void)d;
    CHECK(!strcmp(sec, "screenshot"));
    snprintf(o, n, "%s", !strcmp(k, "format") ? ini_format : ini_gamma);
    return (DWORD)strlen(o);
}
UINT GetPrivateProfileIntA(const char *sec, const char *k, int d, const char *f)
{ (void)sec; (void)k; (void)d; (void)f; return (UINT)ini_overlay; }

/* environment and registry: one value each */
static const char *env_name = "", *env_value = "", *reg_path = "", *reg_name = "", *reg_value = "";
DWORD GetEnvironmentVariableA(const char *n, char *o, DWORD size)
{
    if (strcmp(n, env_name)) return 0;
    snprintf(o, size, "%s", env_value);
    return (DWORD)strlen(env_value);
}
static char open_path[128];
LONG RegOpenKeyExA(HKEY r, const char *p, DWORD o, DWORD a, HKEY *k)
{
    (void)r; (void)o; (void)a;
    if (strcmp(p, reg_path)) return 2;
    snprintf(open_path, sizeof open_path, "%s", p);
    *k = (HKEY)(size_t)1;
    return ERROR_SUCCESS;
}
LONG RegQueryValueExA(HKEY k, const char *n, DWORD *r, DWORD *type, LPBYTE d, DWORD *size)
{
    (void)k; (void)r;
    if (strcmp(n, reg_name)) return 2;
    *type = REG_SZ;
    *size = (DWORD)strlen(reg_value) + 1;
    memcpy(d, reg_value, *size);
    return ERROR_SUCCESS;
}
LONG RegCloseKey(HKEY k) { (void)k; return ERROR_SUCCESS; }

/* memory, files, threads */
static int allocs, no_memory;
void *VirtualAlloc(void *a, size_t n, DWORD t, DWORD p)
{ (void)a; (void)t; (void)p; allocs++; return no_memory ? NULL : calloc(1, n); }
BOOL VirtualFree(void *a, size_t n, DWORD t) { (void)n; (void)t; free(a); return 1; }
void GetLocalTime(SYSTEMTIME *t) { memset(t, 0, sizeof *t); }
DWORD GetTickCount(void) { return 100000; }
DWORD GetLastError(void) { return 8; }
static char file[100000];
static size_t file_len;
static int write_fails, deleted;
BOOL WriteFile(HANDLE h, const void *p, DWORD n, DWORD *done, void *o)
{
    (void)h; (void)o;
    if (write_fails || file_len + n > sizeof file) return 0;
    memcpy(file + file_len, p, n);
    file_len += n;
    *done = n;
    return 1;
}
BOOL CloseHandle(HANDLE h) { (void)h; return 1; }
BOOL DeleteFileA(const char *p) { (void)p; deleted++; return 1; }
static const char *out_dir = "C:\\S";
static char out_ext[8];
const char *vo_out_dir(int kind) { (void)kind; return out_dir; }
HANDLE vo_out_create(int kind, const SYSTEMTIME *w, const char *tag, const char *ext,
                     unsigned long need, char *path, unsigned size)
{
    (void)w; (void)tag;
    CHECK(kind == VO_OUT_SCREENSHOTS && need > 0);
    snprintf(out_ext, sizeof out_ext, "%s", ext);
    snprintf(path, size, "shot.%s", ext);
    file_len = 0;
    return (HANDLE)(size_t)2;
}
/* the thread runs when it is waited for, or when the test says */
static LPTHREAD_START_ROUTINE pending;
static int no_thread;
HANDLE CreateThread(void *a, size_t st, LPTHREAD_START_ROUTINE fn, LPVOID arg, DWORD f, DWORD *id)
{
    (void)a; (void)st; (void)arg; (void)f; (void)id;
    if (no_thread) return NULL;
    pending = fn;
    return (HANDLE)(size_t)3;
}
static void run_thread(void) { if (pending != NULL) { pending(NULL); pending = NULL; } }
DWORD WaitForSingleObject(HANDLE h, DWORD ms)
{
    (void)h;
    if (ms != 0) run_thread();
    return pending == NULL ? WAIT_OBJECT_0 : 0x102;
}

/* the frame buffer: 4 x 2 */
static unsigned short fb16[8];
static unsigned int fb32[2][6];     /* stride wider than the row */
static int regions, locks, unlocks, read_fails;
static FxBool FX_CALL f_region(FxU32 buf, FxU32 x, FxU32 y, FxU32 w, FxU32 h, FxU32 stride, void *to)
{
    FxU32 i;
    regions++;
    CHECK(buf == GR_BUFFER_BACKBUFFER && x == 0 && y == 0 && w == 4 && h == 2 && stride == 8);
    if (read_fails) return 0;
    for (i = 0; i < 8; i++) ((unsigned short *)to)[i] = fb16[i];
    return 1;
}
static FxBool FX_CALL f_lock(GrLock_t t, GrBuffer_t b, GrLfbWriteMode_t m, GrOriginLocation_t o,
                             FxBool p, GrLfbInfo_t *info)
{
    (void)m; (void)p;
    CHECK(t == GR_LFB_READ_ONLY && b == GR_BUFFER_BACKBUFFER && o == GR_ORIGIN_UPPER_LEFT);
    locks++;
    info->lfbPtr = fb32;
    info->strideInBytes = sizeof fb32[0];
    return 1;
}
static FxBool FX_CALL f_unlock(GrLock_t t, GrBuffer_t b) { (void)t; (void)b; unlocks++; return 1; }
static int no_region;
void *vo_real_proc(const char *n)
{
    if (!strcmp(n, "_grLfbReadRegion@28")) return no_region ? NULL : (void *)f_region;
    if (!strcmp(n, "_grLfbLock@24")) return (void *)f_lock;
    if (!strcmp(n, "_grLfbUnlock@8")) return (void *)f_unlock;
    return NULL;
}

static vo_card card;

/* Takes one picture of a mid gray screen and returns the red, green, blue of
 * its first pixel (BMP: 54 byte header, blue first). */
static void shoot(int kind, int *rgb)
{
    int i;

    for (i = 0; i < 8; i++)
        fb16[i] = 0x8410;               /* 132, 130, 132 */
    card.kind = kind;
    logbuf[0] = '\0';
    CHECK(vo_shot_request());
    vo_shot_take(1000, &card);
    run_thread();
    vo_shot_poll(1000);
    rgb[0] = (unsigned char)file[56];
    rgb[1] = (unsigned char)file[55];
    rgb[2] = (unsigned char)file[54];
}

static int gamma_of(int v, unsigned long milli)
{
    unsigned char t[256];

    vo_gamma_table(t, milli);
    return t[v];
}

#define IS(r, g, b) (rgb[0] == gamma_of(132, r) && rgb[1] == gamma_of(130, g) && rgb[2] == gamma_of(132, b))

int main(void)
{
    static const FxU32 ramp[2] = { 0, 255 }, inverse[2] = { 255, 0 };
    char t[24];
    int rgb[3];

    CHECK(vo_shot_init("x.ini") && !vo_shot_with_overlay());
    vo_shot_window(4, 2, 2);
    CHECK(allocs == 1 && !vo_shot_status(1000, t, sizeof t));

    shoot(VO_CARD_VOODOO2, rgb);                    /* nothing set: 1.3 */
    CHECK(IS(1300, 1300, 1300) && !strcmp(out_ext, "bmp"));
    CHECK(vo_shot_status(1000, t, sizeof t) && !strcmp(t, "SHOT SAVED"));
    CHECK(!vo_shot_status(3000, t, sizeof t));
    CHECK(strstr(logbuf, "screenshot: saved shot.bmp") && strstr(logbuf, "the driver's, gamma 1.300"));

    vo_shot_game_gamma(1700, 1700, 1700);           /* what the game set */
    shoot(VO_CARD_VOODOO2, rgb);
    CHECK(IS(1700, 1700, 1700) && strstr(logbuf, "set by the game"));

    env_name = "SSTV2_GAMMA"; env_value = "2.6";    /* Voodoo2: scales the game's */
    shoot(VO_CARD_VOODOO2, rgb);
    CHECK(IS(3400, 3400, 3400));
    env_name = "SSTV2_GGAMMA";                      /* one channel */
    shoot(VO_CARD_VOODOO2, rgb);
    CHECK(IS(1700, 3400, 1700));
    env_name = "SST_GAMMA"; env_value = "1.9";      /* Voodoo: replaces the game's */
    shoot(VO_CARD_VOODOO, rgb);
    CHECK(IS(1900, 1900, 1900));
    env_name = "SSTH3_GAMMA";                       /* not a name Glide reads */
    shoot(VO_CARD_VOODOO3, rgb);
    CHECK(IS(1700, 1700, 1700));
    env_name = "";

    vo_shot_window(4, 2, 2);                        /* a new window forgets it */
    CHECK(allocs == 1);
    reg_path = "Software\\3Dfx Interactive\\Voodoo2\\Glide";
    reg_name = "SSTV2_GAMMA"; reg_value = "1.7";    /* the control panel */
    shoot(VO_CARD_VOODOO2, rgb);
    CHECK(IS(1700, 1700, 1700));
    reg_path = "System\\CurrentControlSet\\Services\\Class\\Display\\0002\\glide";
    reg_name = "SSTH3_RGAMMA"; reg_value = "2.0";
    shoot(VO_CARD_VOODOO3, rgb);
    CHECK(IS(2000, 1300, 1300) && !strcmp(open_path, reg_path));
    reg_path = "";

    vo_shot_game_table(2, inverse, ramp, ramp);     /* a loaded ramp, stretched */
    shoot(VO_CARD_VOODOO3, rgb);
    CHECK(rgb[0] == 255 - 132 && rgb[1] == 130 && rgb[2] == 132);
    vo_shot_game_gamma(0, 1, 1);                    /* nonsense is ignored */
    vo_shot_game_table(300, ramp, ramp, ramp);
    shoot(VO_CARD_VOODOO3, rgb);
    CHECK(rgb[0] == 255 - 132);

    ini_gamma = "1.0";                              /* forced: the raw buffer */
    CHECK(vo_shot_init("x.ini"));
    shoot(VO_CARD_VOODOO2, rgb);
    CHECK(rgb[0] == 132 && rgb[1] == 130 && strstr(logbuf, "set in the INI"));
    ini_gamma = "3.5";                              /* out of range: auto */
    logbuf[0] = '\0';
    CHECK(vo_shot_init("x.ini") && strstr(logbuf, "gamma must be"));
    ini_gamma = "auto";

    ini_format = "PNG";
    ini_overlay = 1;
    CHECK(vo_shot_init("x.ini") && vo_shot_with_overlay());
    shoot(VO_CARD_VOODOO2, rgb);
    CHECK(!strcmp(out_ext, "png") && !memcmp(file + 1, "PNG", 3));
    ini_format = "jpg";
    logbuf[0] = '\0';
    CHECK(vo_shot_init("x.ini") && strstr(logbuf, "screenshot: invalid value, using the default for format"));
    ini_format = "bmp";
    CHECK(vo_shot_init("x.ini"));

    /* 32 bpp goes through a read lock */
    vo_shot_window(4, 2, 4);
    CHECK(allocs == 2);
    fb32[1][0] = 0x00102030;                        /* bottom row, left */
    CHECK(vo_shot_request());
    regions = 0;
    ini_gamma = "1.0";
    CHECK(vo_shot_init("x.ini"));
    vo_shot_take(1000, &card);
    run_thread();
    CHECK(regions == 0 && locks == 1 && unlocks == 1);
    CHECK((unsigned char)file[54] == 0x30 && (unsigned char)file[55] == 0x20 &&
          (unsigned char)file[56] == 0x10);
    vo_shot_poll(1000);

    /* one at a time; closing waits for the writer */
    CHECK(vo_shot_request());
    vo_shot_take(1000, &card);
    logbuf[0] = '\0';
    vo_shot_poll(1000);
    CHECK(!vo_shot_request() && strstr(logbuf, "still being written"));
    vo_shot_finish();
    CHECK(strstr(logbuf, "saved") && vo_shot_request());

    write_fails = 1;                                /* no half written files */
    vo_shot_take(1000, &card);
    vo_shot_finish();
    CHECK(deleted == 1 && vo_shot_status(100000, t, sizeof t) && !strcmp(t, "SHOT NOT SAVED"));
    write_fails = 0;

    vo_shot_window(4, 2, 2);
    read_fails = 1;
    vo_shot_take(1000, &card);
    CHECK(pending == NULL && vo_shot_status(1000, t, sizeof t) && !strcmp(t, "SHOT NOT SAVED"));
    read_fails = 0;
    no_thread = 1;
    vo_shot_take(1000, &card);
    CHECK(vo_shot_request());
    no_thread = 0;
    out_dir = "";                                   /* no usable folder */
    regions = 0;
    vo_shot_take(1000, &card);
    CHECK(regions == 0 && pending == NULL);
    out_dir = "C:\\S";

    vo_shot_window(4096, 2, 2);                     /* absurd: no picture */
    regions = 0;
    vo_shot_take(1000, &card);
    CHECK(regions == 0);
    no_memory = 1;
    vo_shot_window(640, 480, 4);
    vo_shot_take(1000, &card);
    CHECK(pending == NULL);
    no_region = 1;
    CHECK(!vo_shot_init("x.ini"));

    if (failures != 0) {
        printf("%d shot test(s) failed\n", failures);
        return 1;
    }
    puts("all shot tests passed");
    return 0;
}
