/* Host-side test of the overlay logic (text, drawing, hooks) with fake Glide
 * functions. Build and run with:  make test   (needs a host C compiler) */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "vo.h"
#include "../src/overlay.c"

/* ---- fakes for the Win32 / proxy services ---- */
static DWORD fake_tick;
DWORD GetTickCount(void) { return fake_tick; }
UINT GetPrivateProfileIntA(const char *s, const char *k, int d, const char *f)
{ (void)s; (void)k; (void)f; return (UINT)d; }
DWORD GetFileVersionInfoSizeA(LPSTR p, DWORD *h) { (void)p; (void)h; return 100; }
BOOL GetFileVersionInfoA(LPSTR p, DWORD a, DWORD b, void *buf)
{
    static VS_FIXEDFILEINFO ff = { 0xFEEF04BDUL, 0, (2UL << 16) | 56, (0UL << 16) | 459 };
    (void)p; (void)a; (void)b; memcpy(buf, &ff, sizeof ff); return 1;
}
BOOL VerQueryValueA(void *buf, const char *q, void **out, UINT *len)
{ (void)q; *out = buf; *len = sizeof(VS_FIXEDFILEINFO); return 1; }
static char logbuf[4096];
static void logadd(const char *a, const char *b)
{ strncat(logbuf, a, sizeof logbuf - strlen(logbuf) - 1); strncat(logbuf, b, sizeof logbuf - strlen(logbuf) - 1); strncat(logbuf, "\n", sizeof logbuf - strlen(logbuf) - 1); }
void vo_log(const char *m) { logadd(m, ""); }
void vo_log_s(const char *m, const char *v) { logadd(m, v); }
void vo_log_n(const char *m, unsigned long v) { char n[16]; sprintf(n, "%lu", v); logadd(m, n); }

static char keys[256];
SHORT GetAsyncKeyState(int vk) { return keys[vk & 255] ? (SHORT)0x8000 : 0; }
BOOL QueryPerformanceFrequency(LARGE_INTEGER *f) { f->QuadPart = 1193182; return 1; }
BOOL QueryPerformanceCounter(LARGE_INTEGER *c) { c->QuadPart = (long long)fake_tick * 1193; return 1; }
void GlobalMemoryStatus(MEMORYSTATUS *m) { m->dwTotalPhys = 128u << 20; m->dwAvailPhys = 83u << 20; }
DWORD GetPrivateProfileStringA(const char *s, const char *k, const char *d, char *o, DWORD n, const char *f)
{ (void)s; (void)k; (void)f; strncpy(o, d, n - 1); o[n - 1] = 0; return (DWORD)strlen(o); }

/* ---- fake "real" Glide ---- */
#define W 320
#define H 200
static unsigned short fb[W * H];
static DWORD lock_cost_ms;
static int swap_interval = 0;
static int real_swaps, locks, unlocks, lock_ok = 1, origin = GR_ORIGIN_UPPER_LEFT;
static void FX_CALL f_swap(int i) { (void)i; real_swaps++; }
static FxBool FX_CALL f_query(GrHwConfiguration *h) { (void)h; return 1; }
static void FX_CALL f_select(int w) { (void)w; }
static FxBool FX_CALL f_winopen(FxU32 a, GrScreenResolution_t b, GrScreenRefresh_t c,
    GrColorFormat_t d, GrOriginLocation_t e, int f, int g2) { (void)a;(void)b;(void)c;(void)d;(void)e;(void)f;(void)g2; return 1; }
static void FX_CALL f_winclose(void) {}
static void FX_CALL f_dlmip(GrChipID_t t, FxU32 s, FxU32 e, GrTexInfo *i) { (void)t;(void)s;(void)e;(void)i; }
static void FX_CALL f_dllevel(GrChipID_t t, FxU32 s, GrLOD_t a, GrLOD_t b, GrAspectRatio_t c,
    GrTextureFormat_t d, FxU32 e, void *p) { (void)t;(void)s;(void)a;(void)b;(void)c;(void)d;(void)e;(void)p; }
static FxU32 FX_CALL f_memreq(FxU32 e, GrTexInfo *i) { (void)e; (void)i; return 1024UL * 1024UL; }
static FxU32 FX_CALL f_calc(GrLOD_t a, GrLOD_t b, GrAspectRatio_t c, GrTextureFormat_t d)
{ (void)a;(void)b;(void)c;(void)d; return 512UL * 1024UL; }
static FxBool FX_CALL f_lock(GrLock_t t, GrBuffer_t b, GrLfbWriteMode_t m, GrOriginLocation_t o,
    FxBool p, GrLfbInfo_t *info)
{
    (void)t;(void)b;(void)m;(void)o;(void)p;
    if (!lock_ok) return 0;
    locks++;
    fake_tick += lock_cost_ms;
    info->lfbPtr = fb; info->strideInBytes = W * 2;
    info->writeMode = GR_LFBWRITEMODE_565; info->origin = origin;
    return 1;
}
static FxBool FX_CALL f_unlock(GrLock_t t, GrBuffer_t b) { (void)t; (void)b; unlocks++; return 1; }
static FxU32 FX_CALL f_w(void) { return W; }
static FxU32 FX_CALL f_h(void) { return H; }

static struct { const char *name; void *fn; } reals[] = {
    {"_grBufferSwap@4", f_swap}, {"_grSstQueryHardware@4", f_query}, {"_grSstSelect@4", f_select},
    {"_grSstWinOpen@28", f_winopen}, {"_grSstWinClose@0", f_winclose},
    {"_grTexDownloadMipMap@16", f_dlmip}, {"_grTexDownloadMipMapLevel@32", f_dllevel},
    {"_grTexTextureMemRequired@8", f_memreq}, {"_grTexCalcMemRequired@16", f_calc},
    {"_grLfbLock@24", f_lock}, {"_grLfbUnlock@8", f_unlock},
    {"_grSstScreenWidth@0", f_w}, {"_grSstScreenHeight@0", f_h}, {0, 0}
};
static struct { const char *name; void *fn; } hooks[16];
static int nhooks;
void *vo_real_proc(const char *n)
{ int i; for (i = 0; reals[i].name; i++) if (!strcmp(reals[i].name, n)) return reals[i].fn; return NULL; }
int vo_install(const char *n, void *h) { hooks[nhooks].name = n; hooks[nhooks++].fn = h; return 1; }
static void *hook(const char *n)
{ int i; for (i = 0; i < nhooks; i++) if (!strcmp(hooks[i].name, n)) return hooks[i].fn; return NULL; }

/* ---- tiny test framework ---- */
static int failed;
#define CHECK(c) do { if (!(c)) { printf("FAIL line %d: %s\n", __LINE__, #c); failed++; } } while (0)

static int lit(int x0, int y0, int w, int h)  /* white pixels in a rectangle of the top-down view */
{
    int x, y, n = 0;
    for (y = y0; y < y0 + h; y++)
        for (x = x0; x < x0 + w; x++) {
            int row = origin == GR_ORIGIN_LOWER_LEFT ? H - 1 - y : y;
            if (fb[row * W + x] == 0xFFFF) n++;
        }
    return n;
}

static void run_frames(int n, DWORD step)
{
    int i;
    for (i = 0; i < n; i++) {
        fake_tick += step;
        ((fn_swap)hook("_grBufferSwap@4"))(swap_interval);
    }
}

static void press_ab(void)       /* Shift+1 pressed and released, 2 frames of 40 ms */
{
    keys['1'] = 1; keys[VK_SHIFT] = 1;
    run_frames(1, 40);
    keys['1'] = 0; keys[VK_SHIFT] = 0;
    run_frames(1, 40);
}

static int count(const char *needle)
{
    const char *p = logbuf;
    int n = 0;
    while ((p = strstr(p, needle)) != NULL) { n++; p++; }
    return n;
}

/* A/B mode: 8 ms game frames, the overlay adds 2 ms when it draws. */
static void test_ab(void)
{
    int l, s;

    logbuf[0] = '\0';
    lock_cost_ms = 2;
    g.lock_failures = 0;
    CHECK(((fn_winopen)hook("_grSstWinOpen@28"))(0, 0, 0, 0, 0, 2, 1) == 1);
    run_frames(200, 8);                     /* overlay drawn (after the first 500 ms) */
    CHECK(count("ab ") == 0);               /* nothing is logged until Shift+1 is used */

    keys['1'] = 1;                          /* the digit alone selects a weapon, no toggle */
    run_frames(1, 40);
    keys['1'] = 0;
    run_frames(1, 40);
    CHECK(g.measure_only == 0 && count("ab ") == 0);

    memset(fb, 0, sizeof fb);
    press_ab();                             /* -> measure only */
    CHECK(g.measure_only == 1);
    CHECK(count("ab segment 1 (overlay): ") == 1);
    l = locks;
    s = real_swaps;
    run_frames(200, 8);
    CHECK(locks == l && real_swaps == s + 200);
    CHECK(lit(0, 0, W, H) == 0);            /* nothing on screen while measuring */

    press_ab();                             /* -> drawn again */
    CHECK(g.measure_only == 0);
    CHECK(count("ab segment 2 (measure only): ") == 1);
    run_frames(100, 8);
    CHECK(lit(0, 0, 200, 70) > 100);

    run_frames(1, 5000);                    /* a level load is not a frame time */
    run_frames(10, 8);

    ((fn_winclose)hook("_grSstWinClose@0"))();
    CHECK(count("ab segment 3 (overlay): ") == 1);
    /* 200 frames of 8 ms plus the 40 ms one in which Shift+1 was pressed */
    CHECK(strstr(logbuf, "201 frames, fps 122.5, frame ms avg 8.16 worst 40.0") != NULL);
    CHECK(count("ab total (measure only): ") == 1);
    CHECK(count("ab total (overlay): ") == 1);
    CHECK(count("ab overlay cost: +1.") + count("ab overlay cost: +2.") == 1);
    CHECK(strstr(logbuf, "vsync") == NULL);
    CHECK(strstr(logbuf, "worst 5") == NULL);
    vo_overlay_shutdown();                  /* the comparison is not written twice */
    CHECK(count("ab overlay cost: ") == 1);

    /* only one mode measured: say so instead of inventing a cost; vsync is flagged */
    logbuf[0] = '\0';
    swap_interval = 1;
    CHECK(((fn_winopen)hook("_grSstWinOpen@28"))(0, 0, 0, 0, 0, 2, 1) == 1);
    run_frames(100, 8);
    ((fn_winclose)hook("_grSstWinClose@0"))();
    CHECK(count("ab: no comparison, both modes are needed") == 1);
    CHECK(count("ab overlay cost: ") == 0);
    swap_interval = 0;
    lock_cost_ms = 0;
}

static void test_ab_text(void)          /* exact numbers, independent of the hooks */
{
    logbuf[0] = '\0';
    memset(g.ab_tot, 0, sizeof g.ab_tot);
    g.ab_used = 1;
    g.ab_vsync = 1;
    g.ab_tot[1].frames = 1000; g.ab_tot[1].ms = 10000; g.ab_tot[1].worst10 = 334;
    g.ab_tot[0].frames = 1000; g.ab_tot[0].ms = 8000;  g.ab_tot[0].worst10 = 167;
    ab_compare();
    CHECK(strstr(logbuf, "ab total (overlay): 10.0 s, 1000 frames, fps 100.0, frame ms avg 10.00 worst 33.4") != NULL);
    CHECK(strstr(logbuf, "ab total (measure only): 8.0 s, 1000 frames, fps 125.0, frame ms avg 8.00 worst 16.7") != NULL);
    CHECK(strstr(logbuf, "ab overlay cost: +2.00 ms/frame (+25.0% frame time)") != NULL);
    CHECK(strstr(logbuf, "vsync") != NULL);

    logbuf[0] = '\0';                    /* noise can make the cost negative */
    g.ab_tot[1].frames = 1000; g.ab_tot[1].ms = 7990;
    g.ab_tot[0].frames = 1000; g.ab_tot[0].ms = 8000;
    ab_compare();
    CHECK(strstr(logbuf, "ab overlay cost: -0.01 ms/frame (-0.1% frame time)") != NULL);
}

int main(void)
{
    GrHwConfiguration hw;
    GrTexInfo ti;

    vo_overlay_init("x.ini", "x.dll");
    CHECK(nhooks == 7);
    CHECK(strcmp(g.version, "2.56.0.459") == 0);

    /* before window open nothing is drawn but the real swap is still called */
    run_frames(3, 10);
    CHECK(real_swaps == 3 && locks == 0);

    /* hardware as reported to the game: Voodoo2, 4 MB FB, 2 TMUs x 4 MB, SLI */
    memset(&hw, 0, sizeof hw);
    hw.num_sst = 1; hw.SSTs[0].type = GR_SSTTYPE_Voodoo2;
    hw.SSTs[0].sstBoard.VoodooConfig.fbRam = 4;
    hw.SSTs[0].sstBoard.VoodooConfig.nTexelfx = 2;
    hw.SSTs[0].sstBoard.VoodooConfig.sliDetect = 1;
    hw.SSTs[0].sstBoard.VoodooConfig.tmuConfig[0].tmuRam = 4;
    hw.SSTs[0].sstBoard.VoodooConfig.tmuConfig[1].tmuRam = 4;
    CHECK(((fn_query)hook("_grSstQueryHardware@4"))(&hw) == 1);
    ((fn_select)hook("_grSstSelect@4"))(0);
    CHECK(((fn_winopen)hook("_grSstWinOpen@28"))(0, 0, 0, 0, 0, 2, 1) == 1);
    CHECK(g.w == W && g.h == H);

    memset(&ti, 0, sizeof ti);
    ((fn_dlmip)hook("_grTexDownloadMipMap@16"))(0, 0x100000, 0, &ti);          /* top = 2 MB */
    ((fn_dllevel)hook("_grTexDownloadMipMapLevel@32"))(1, 0x80000, 0, 0, 0, 0, 0, NULL); /* 1 MB */
    CHECK(g.tex_top[0] == 0x200000UL && g.tex_top[1] == 0x100000UL);

    memset(fb, 0, sizeof fb);
    run_frames(60, 10);   /* 600 ms at 10 ms/frame = 100 FPS */
    CHECK(g.nlines == 7);
    CHECK(strcmp(g.line[0], "FPS 100.0") == 0);
    CHECK(strcmp(g.line[1], "FRAME 10.0 MAX 10.0 MS") == 0);
    CHECK(strcmp(g.line[2], "GLIDE 2.56.0.459") == 0);
    CHECK(strcmp(g.line[3], "2X VOODOO2 12MB SLI") == 0);
    CHECK(strcmp(g.line[4], "320X200 60HZ") == 0);
    CHECK(strcmp(g.line[5], "TEX 3.0/8MB FB 0.2/4MB") == 0);
    CHECK(strcmp(g.line[6], "RAM 45/128MB") == 0);
    CHECK(locks == unlocks && locks == 11);   /* text appears after the first 500 ms */
    CHECK(real_swaps == 63);
    CHECK(lit(0, 0, 200, 70) > 100);          /* text is in the top-left corner */
    CHECK(lit(0, 100, W, H - 100) == 0);      /* and nowhere else */
    CHECK(lit(250, 0, 70, 70) == 0);

    /* bigger text (150%) is taller and still confined to the top-left */
    g.size = 150;
    memset(fb, 0, sizeof fb);
    run_frames(1, 10);
    CHECK(lit(0, 0, 200, 100) > 100);
    CHECK(lit(0, 100, W, H - 100) == 0);
    if (getenv("VO_TEST_DUMP")) {   /* ASCII view of the top-left corner */
        int x, y;
        for (y = 0; y < 44; y++) {
            for (x = 0; x < 150; x++) putchar(fb[y * W + x] == 0xFFFF ? '#' : fb[y * W + x] ? '.' : ' ');
            putchar('\n');
        }
    }
    g.size = 0;

    /* without SLI the single board holds all the buffers */
    g.hw.SSTs[0].sstBoard.VoodooConfig.sliDetect = 0;
    build_lines();
    CHECK(strcmp(g.line[3], "VOODOO2 12MB SLI OFF") == 0);
    CHECK(strcmp(g.line[5], "TEX 3.0/8MB FB 0.4/4MB") == 0);
    g.hw.SSTs[0].sstBoard.VoodooConfig.sliDetect = 1;
    build_lines();

    /* lower-left origin must still draw in the visual top-left */
    origin = GR_ORIGIN_LOWER_LEFT;
    memset(fb, 0, sizeof fb);
    run_frames(1, 10);
    CHECK(lit(0, 0, 200, 70) > 100);
    CHECK(lit(0, 100, W, H - 100) == 0);
    origin = GR_ORIGIN_UPPER_LEFT;

    /* lock failure: never crashes, gives up after 3 tries, real swap still called */
    lock_ok = 0;
    {
        int before = real_swaps;
        run_frames(10, 10);
        CHECK(real_swaps == before + 10);
        CHECK(g.lock_failures == MAX_LOCK_FAILURES);
    }
    lock_ok = 1;

    /* hotkey Alt+R toggles on the press edge only, and a hidden overlay never locks */
    {
        int l = locks;
        g.lock_failures = 0;
        keys['R'] = 1; keys[VK_MENU] = 1;
        run_frames(1, 40);                       /* press: hide */
        CHECK(g.visible == 0);
        run_frames(3, 40);                       /* held: no re-toggle */
        CHECK(g.visible == 0 && locks == l);
        keys['R'] = 0; keys[VK_MENU] = 0;
        run_frames(1, 40);                       /* released */
        keys['R'] = 1;
        run_frames(1, 40);                       /* R alone (no Alt): nothing */
        CHECK(g.visible == 0);
        keys[VK_MENU] = 1;
        keys['R'] = 0;
        run_frames(1, 40);
        keys['R'] = 1;
        run_frames(1, 40);                       /* press again: show */
        CHECK(g.visible == 1);
        keys['R'] = 0; keys[VK_MENU] = 0;
        run_frames(1, 40);
    }

    /* window closed: no drawing, session summary logged */
    ((fn_winclose)hook("_grSstWinClose@0"))();
    {
        int l = locks;
        run_frames(5, 10);
        CHECK(locks == l);
    }

    CHECK(strstr(logbuf, "session fps average: ") != NULL);
    CHECK(strstr(logbuf, "session worst frame ms: ") != NULL);
    CHECK(strstr(logbuf, "invalid") == NULL);
    CHECK(count("ab ") == 0);
    test_ab();
    test_ab_text();
    printf(failed ? "%d FAILED\n" : "all overlay tests passed\n", failed);
    return failed != 0;
}
