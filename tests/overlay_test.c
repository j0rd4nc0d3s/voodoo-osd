/* Host-side test of the overlay logic (text, drawing, hooks) with fake Glide
 * functions. Build and run with:  make test   (needs a host C compiler) */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "vo.h"
#include "../src/overlay.c"
#include "../src/api2.c"

static unsigned fake_pci;
unsigned vo_pci_scan(void) { return fake_pci; }
void vo_out_init(const char *ini) { (void)ini; }
/* screenshots: only when and how often the overlay asks for them */
static int shot_overlay, shot_takes, shot_busy, shot_windows, shot_finishes;
static int shot_saw_triangles = -1;
static const char *shot_notice;
static unsigned long shot_gamma[3];
int vo_shot_init(const char *ini) { (void)ini; return 1; }
int vo_shot_with_overlay(void) { return shot_overlay; }
void vo_shot_window(unsigned int w, unsigned int h, int b) { (void)w; (void)h; (void)b; shot_windows++; }
void vo_shot_game_gamma(unsigned long r, unsigned long g_, unsigned long b)
{ shot_gamma[0] = r; shot_gamma[1] = g_; shot_gamma[2] = b; }
int vo_shot_request(void) { if (shot_busy) return 0; shot_notice = NULL; return 1; }
void vo_shot_poll(DWORD now) { (void)now; }
void vo_shot_finish(void) { shot_finishes++; }
int vo_shot_status(DWORD now, char *o, unsigned n)
{ (void)now; if (shot_notice == NULL) return 0; snprintf(o, n, "%s", shot_notice); return 1; }
void vo_cpu_init(void) {}
void vo_cpu_sample(void) {}
const char *vo_cpu_model(void) { return "Intel(R) Pentium(R) 4 CPU 3.00GHz"; }
unsigned long vo_cpu_mhz(void) { return 3007; }
static int out_files;               /* benchmark files created */
const char *vo_out_dir(int kind) { (void)kind; return "C:\\B"; }
void vo_out_exe(char *o, unsigned n) { snprintf(o, n, "test"); }
unsigned vo_out_count(int kind, const char *p) { (void)kind; (void)p; return 0; }
HANDLE vo_out_create(int kind, const SYSTEMTIME *w, const char *tag, const char *ext,
                     unsigned long need, char *path, unsigned size)
{ (void)kind; (void)w; (void)need; snprintf(path, size, "%s.%s", tag, ext); out_files++; return (HANDLE)1; }
BOOL WriteFile(HANDLE h, const void *p, DWORD n, DWORD *done, void *o)
{ (void)h; (void)p; (void)o; *done = n; return 1; }
BOOL CloseHandle(HANDLE h) { (void)h; return 1; }
BOOL DeleteFileA(const char *p) { (void)p; return 1; }
void *VirtualAlloc(void *a, size_t n, DWORD t, DWORD p)
{ static char room[800000]; (void)a; (void)t; (void)p; return n <= sizeof room ? room : NULL; }
void GetLocalTime(SYSTEMTIME *t) { memset(t, 0, sizeof *t); }
BOOL GetVersionExA(OSVERSIONINFOA *v) { (void)v; return 0; }
void vo_layer_enter(void) {}
void vo_layer_leave(void) {}
int vo_layer_inner(void) { return 0; }
DWORD GetEnvironmentVariableA(const char *n, char *o, DWORD s) { (void)n; (void)o; (void)s; return 0; }

/* ---- fakes for the Win32 / proxy services ---- */
static DWORD fake_tick;
DWORD GetTickCount(void) { return fake_tick; }
static int ini_margin = -1000;      /* -1000 = not in the INI */
static int ini_skip = 0, ini_show_stats = 0;
static int ini_all_lines = 1;       /* 0 = leave the line keys at their defaults */
UINT GetPrivateProfileIntA(const char *s, const char *k, int d, const char *f)
{ (void)f;
  if (!strcmp(s, "stats") && !strcmp(k, "skip_seconds")) return (UINT)ini_skip;
  if (!strcmp(s, "stats") && !strcmp(k, "show")) return (UINT)(ini_show_stats < 0 ? d : ini_show_stats);
  if (ini_all_lines && (!strcmp(k, "info") || !strcmp(k, "resolution") ||
                        !strcmp(k, "memory") || !strcmp(k, "ram") ||
                        !strcmp(k, "frametime"))) return 1;
  return (UINT)(!strcmp(k, "margin") && ini_margin != -1000 ? ini_margin : d); }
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
static long long qpc_freq = 1000000;     /* 0 = no high-resolution counter */
BOOL QueryPerformanceFrequency(LARGE_INTEGER *f) { f->QuadPart = qpc_freq; return qpc_freq != 0; }
BOOL QueryPerformanceCounter(LARGE_INTEGER *c)
{ c->QuadPart = (long long)fake_tick * (qpc_freq / 1000); return 1; }
void GlobalMemoryStatus(MEMORYSTATUS *m) { m->dwTotalPhys = 128u << 20; m->dwAvailPhys = 83u << 20; }
static const char *ini_renderer = "lfb", *ini_corner = "tl", *ini_color = "white";
DWORD GetPrivateProfileStringA(const char *s, const char *k, const char *d, char *o, DWORD n, const char *f)
{ (void)s; (void)f; if (!strcmp(k, "renderer")) d = ini_renderer;
  if (!strcmp(k, "corner")) d = ini_corner;
  if (!strcmp(k, "color")) d = ini_color;
  strncpy(o, d, n - 1); o[n - 1] = 0; return (DWORD)strlen(o); }

/* ---- fake "real" Glide ---- */
#define W 320
#define H 200
static unsigned short fb[W * H];
static DWORD lock_cost_ms;
static int swap_interval = 0;
static int real_swaps, locks, unlocks, lock_ok = 1, origin = GR_ORIGIN_UPPER_LEFT;
static DWORD swap_cost_ms;          /* time spent waiting inside the real swap */
static void FX_CALL f_swap(int i) { (void)i; real_swaps++; fake_tick += swap_cost_ms; }
static FxBool FX_CALL f_query(GrHwConfiguration *h) { (void)h; return 1; }
static void FX_CALL f_select(int w) { (void)w; }
static FxBool FX_CALL f_winopen(FxU32 a, GrScreenResolution_t b, GrScreenRefresh_t c,
    GrColorFormat_t d, GrOriginLocation_t e, int f, int g2) { (void)a;(void)b;(void)c;(void)d;(void)e;(void)f;(void)g2; return 1; }
static void FX_CALL f_winclose(void) {}
static void FX_CALL f_shutdown(void) {}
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

/* Glide renderer: only count what it does; the pixels are checked by the self-test. */
static int state_gets, state_sets, tris, tris_outside_state;
static void FX_CALL f_getstate(GrState *s) { (void)s; state_gets++; }
static void FX_CALL f_setstate(const GrState *s) { (void)s; state_sets++; }
static void FX_CALL f_tri(const void *a, const void *b, const void *c)
{ (void)a; (void)b; (void)c; tris++; if (state_gets != state_sets + 1) tris_outside_state++; }
static void FX_CALL f_any1(FxI32 a) { (void)a; }
static void FX_CALL f_any2(FxI32 a, FxI32 b) { (void)a; (void)b; }
static void FX_CALL f_any4(FxU32 a, FxU32 b, FxU32 c, FxU32 d) { (void)a; (void)b; (void)c; (void)d; }
static void FX_CALL f_any5(GrCombineFunction_t a, GrCombineFactor_t b, GrCombineLocal_t c,
    GrCombineOther_t d, FxBool e) { (void)a; (void)b; (void)c; (void)d; (void)e; }
static const char *missing1, *missing2;

static struct { const char *name; void *fn; } reals[] = {
    {"_grGlideGetState@4", f_getstate}, {"_grGlideSetState@4", f_setstate},
    {"_grDrawTriangle@12", f_tri}, {"_grColorCombine@20", f_any5}, {"_grAlphaCombine@20", f_any5},
    {"_grAlphaBlendFunction@16", f_any4}, {"_grColorMask@8", f_any2},
    {"_grDepthBufferMode@4", f_any1}, {"_grDepthMask@4", f_any1}, {"_grAlphaTestFunction@4", f_any1},
    {"_grFogMode@4", f_any1}, {"_grChromakeyMode@4", f_any1}, {"_grRenderBuffer@4", f_any1},
    {"_grCullMode@4", f_any1}, {"_grAlphaControlsITRGBLighting@4", f_any1},
    {"_grSstOrigin@4", f_any1}, {"_grClipWindow@16", f_any4},
    {"_grGammaCorrectionValue@4", f_any1}, {"_grBufferSwap@4", f_swap}, {"_grSstQueryHardware@4", f_query}, {"_grSstSelect@4", f_select},
    {"_grSstWinOpen@28", f_winopen}, {"_grSstWinClose@0", f_winclose},
    {"_grGlideShutdown@0", f_shutdown},
    {"_grTexDownloadMipMap@16", f_dlmip}, {"_grTexDownloadMipMapLevel@32", f_dllevel},
    {"_grTexTextureMemRequired@8", f_memreq}, {"_grTexCalcMemRequired@16", f_calc},
    {"_grLfbLock@24", f_lock}, {"_grLfbUnlock@8", f_unlock},
    {"_grSstScreenWidth@0", f_w}, {"_grSstScreenHeight@0", f_h}, {0, 0}
};
static struct { const char *name; void *fn; } hooks[24];
static int nhooks;
void *vo_real_proc(const char *n)
{
    int i;
    if ((missing1 && !strcmp(missing1, n)) || (missing2 && !strcmp(missing2, n))) return NULL;
    for (i = 0; reals[i].name; i++) if (!strcmp(reals[i].name, n)) return reals[i].fn;
    return NULL;
}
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
    g.win[0].lock_failures = 0;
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

    ((fn_void)hook("_grSstWinClose@0"))();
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
    ((fn_void)hook("_grSstWinClose@0"))();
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

/* Restarts the overlay with another renderer setting / real DLL. */
static void restart(const char *renderer, const char *miss1, const char *miss2)
{
    ini_renderer = renderer;
    missing1 = miss1;
    missing2 = miss2;
    nhooks = 0;
    logbuf[0] = '\0';
    memset(&g, 0, sizeof g);
    memset(&a, 0, sizeof a);
    vo_overlay_init("x.ini", "x.dll");
}

static void test_f32(void)
{
    FxU32 v, bad = 0;

    for (v = 0; v < 0x1000000UL; v += v < 70000 ? 1 : 997) {
        float f = (float)v;
        FxU32 bits;

        memcpy(&bits, &f, sizeof bits);
        if (vo_f32(v) != bits)
            bad++;
    }
    CHECK(bad == 0);
    CHECK(vo_f32(0xFFFFFF) == 0x4B7FFFFF && vo_f32(0x1000000UL) == 0);
}

static void test_style(void)
{
    char one[1][LINE_CHARS] = { "I" };
    static vo_scene sc;
    vo_style st = { 0, VO_TOP_LEFT, 2, 1, 0x00FF00, 0xFF7800 };
    static const struct { int h, pct; } sizes[] = {
        { 200, 100 }, { 480, 100 }, { 600, 100 }, { 768, 200 }, { 1024, 200 },
        { 1200, 300 }, { 4000, 400 } };
    int i, c;

    for (i = 0; i < (int)(sizeof sizes / sizeof sizes[0]); i++)
        CHECK(vo_auto_size(sizes[i].h) == sizes[i].pct);

    /* every corner keeps the margin to its two edges; one 'I' is a 5x7 cell + padding */
    for (c = 0; c < 4; c++) {
        st.corner = c;
        vo_scene_build(&sc, one, NULL, 1, &st, 640, 480);
        CHECK(sc.background && sc.rgb == 0x00FF00 && sc.n > 0);
        CHECK(sc.box.x1 - sc.box.x0 == 9 && sc.box.y1 - sc.box.y0 == 11);
        CHECK((c & 1) ? sc.box.x1 == 638 : sc.box.x0 == 2);
        CHECK((c & 2) ? sc.box.y1 == 478 : sc.box.y0 == 2);
        for (i = 0; i < sc.n; i++)
            CHECK(sc.r[i].x0 >= sc.box.x0 && sc.r[i].x1 <= sc.box.x1 &&
                  sc.r[i].y0 >= sc.box.y0 && sc.r[i].y1 <= sc.box.y1);
    }
    /* automatic size follows the resolution (corner is still bottom right) */
    vo_scene_build(&sc, one, NULL, 1, &st, 1024, 768);
    CHECK(sc.box.x1 - sc.box.x0 == 18 && sc.box.x1 == 1022 && sc.box.y1 == 766);
    /* a screen smaller than the text: clipped, never outside */
    vo_scene_build(&sc, one, NULL, 1, &st, 6, 6);
    CHECK(sc.box.x0 == 0 && sc.box.y0 == 0 && sc.box.x1 <= 6 && sc.box.y1 <= 6);
    for (i = 0; i < sc.n; i++)
        CHECK(sc.r[i].x1 <= 6 && sc.r[i].y1 <= 6);

    ini_corner = "BR";
    ini_color = "orange";
    ini_margin = 10;
    restart("auto", NULL, NULL);
    CHECK(g.style.corner == VO_BOTTOM_RIGHT && g.style.rgb == 0xFF8000 && g.style.margin == 10);
    CHECK(g.style.background == 1 && count("invalid") == 0);
    ini_corner = "middle";
    ini_color = "#123456";
    ini_margin = -1;
    restart("auto", NULL, NULL);
    CHECK(g.style.corner == VO_TOP_LEFT && g.style.rgb == 0xFFFFFF && g.style.margin == 2);
    CHECK(count("using the default for ") == 2 && count("margin out of range") == 1);
    ini_corner = "tl";
    ini_color = "white";
    ini_margin = -1000;
}

static void test_renderers(void)
{
    static const char *const bad[] = { "", "gl", "xlfb", "glide-and-more" };
    char full[MAX_LINES][LINE_CHARS];
    static vo_scene sc;
    static const vo_style plain = { 100, VO_TOP_LEFT, 2, 0, 0xFFFFFF, 0xFF7800 };
    int i, l;
    /* the longest lines the overlay can really build */
    static const char *const worst[] = {
        "FPS    99999.9", "FRAME  99999.99 MS", "1% LOW 99999.9",
        "GLIDE 8888.8888.8888.888",
        "2X VOODOO RUSH 88MB SLI OFF", "1600X1200 120HZ", "MEM 88.8/88 88.8/88MB FB 88.8/88MB",
        "RAM 8888/8888MB" };

    for (i = 0; i < (int)(sizeof bad / sizeof bad[0]); i++) {
        restart(bad[i], NULL, NULL);
        CHECK(g.renderer == R_GLIDE && count("using the default for renderer") == 1);
    }
    restart("GLIDE", NULL, NULL);
    CHECK(g.renderer == R_GLIDE && count("invalid") == 0);

    restart("auto", NULL, NULL);
    CHECK(g.renderer == R_GLIDE && nhooks == 9);
    CHECK(((fn_winopen)hook("_grSstWinOpen@28"))(0, 0, 0, 0, 0, 2, 1) == 1);
    l = locks;
    run_frames(60, 10);
    CHECK(tris > 0 && tris % 2 == 0 && locks == l);
    CHECK(state_gets > 0 && state_gets == state_sets && tris_outside_state == 0);

    restart("glide", "_grDrawTriangle@12", NULL);
    CHECK(g.renderer == R_LFB && nhooks == 9);
    CHECK(count("the Glide renderer cannot start") == 1 && count("overlay: renderer lfb") == 1);

    restart("auto", "_grDrawTriangle@12", "_grLfbLock@24");
    CHECK(nhooks == 0 && count("no usable renderer") == 1);
    restart("lfb", "_grLfbUnlock@8", NULL);
    CHECK(nhooks == 0);

    memset(full, 0, sizeof full);
    for (i = 0; i < (int)(sizeof worst / sizeof worst[0]); i++)
        strncpy(full[i], worst[i], LINE_CHARS - 1);
    vo_scene_build(&sc, full, NULL, 8, &plain, 640, 480);
    CHECK(sc.n > 100 && sc.n < VO_MAX_RECTS);
    for (i = 0; i < MAX_LINES; i++)         /* an impossible screen full of '#' */
        memset(full[i], '#', LINE_CHARS - 1);
    vo_scene_build(&sc, full, NULL, MAX_LINES, &plain, 640, 480);
    CHECK(sc.n == VO_MAX_RECTS);
    restart("lfb", NULL, NULL);
}

/* Two boards without SLI: each has its own window and text; shutdown forgets all. */
static void test_boards(void)
{
    GrHwConfiguration hw;
    GrTexInfo ti;
    int i;

    restart("lfb", NULL, NULL);
    memset(&hw, 0, sizeof hw);
    memset(&ti, 0, sizeof ti);
    hw.num_sst = 2;
    for (i = 0; i < 2; i++) {
        hw.SSTs[i].type = GR_SSTTYPE_Voodoo2;
        hw.SSTs[i].sstBoard.VoodooConfig.fbRam = i == 0 ? 4 : 2;
    }
    CHECK(((fn_query)hook("_grSstQueryHardware@4"))(&hw) == 1);
    for (i = 0; i < 2; i++) {
        ((fn_select)hook("_grSstSelect@4"))(i);
        CHECK(((fn_winopen)hook("_grSstWinOpen@28"))(0, 0, 0, 0, 0, 2, 1) == 1);
    }
    ((fn_dlmip)hook("_grTexDownloadMipMap@16"))(0, 0, 0, &ti);
    CHECK(vo_tex_used(&g.win[1].tex[0]) == 0x100000UL && vo_tex_used(&g.win[0].tex[0]) == 0);
    run_frames(60, 10);
    CHECK(strcmp(g.win[1].line[6], "VOODOO2 2MB SLI OFF BOARD 2/2") == 0);
    CHECK(g.win[0].nlines == 0);
    ((fn_select)hook("_grSstSelect@4"))(0);
    run_frames(60, 10);
    CHECK(strcmp(g.win[0].line[6], "VOODOO2 4MB SLI OFF BOARD 1/2") == 0);
    ((fn_select)hook("_grSstSelect@4"))(99);        /* out of range: board 0 */
    CHECK(g.slot == 0);

    g.win[0].lock_failures = MAX_LOCK_FAILURES;     /* a reopen starts clean */
    CHECK(((fn_winopen)hook("_grSstWinOpen@28"))(0, 0, 0, 0, 0, 2, 1) == 1);
    CHECK(g.win[0].lock_failures == 0 && g.win[0].nlines == 0);

    ((fn_void)hook("_grGlideShutdown@0"))();
    CHECK(!g.win[0].open && !g.win[1].open && g.slot == 0);
}

static void test_clock(void)
{
    CHECK(vo_muldiv(1193182, 1000000, 1193182) == 1000000);
    CHECK(vo_muldiv(0xFFFFFFFFUL, 1000, 1000) == 0xFFFFFFFFUL);
    CHECK(vo_muldiv(0xFFFFFFFFUL, 1000000, 999999) == 0xFFFFFFFFUL);   /* saturates */
    CHECK(vo_muldiv(5, 5, 0) == 0xFFFFFFFFUL);
    qpc_freq = 1193182;                       /* the PC timer of Windows 9x */
    CHECK(vo_clock_init() && vo_clock_us(1193182) == 1000000 && vo_clock_us(11932) == 10000);
    qpc_freq = 0;                             /* none: milliseconds */
    fake_tick = 1234;
    CHECK(!vo_clock_init() && vo_clock_now() == 1234 && vo_clock_us(16) == 16000);
    CHECK(vo_clock_us(0xFFFFFFFFUL) == 0xFFFFFFFFUL);
    qpc_freq = 1000000;
    CHECK(vo_clock_init());
}

/* A slow swap is part of the frame; without the counter, milliseconds. */
static void test_timing(void)
{
    restart("lfb", NULL, NULL);
    swap_cost_ms = 4;
    CHECK(((fn_winopen)hook("_grSstWinOpen@28"))(0, 0, 0, 0, 0, 2, 1) == 1);
    run_frames(200, 6);
    CHECK(strcmp(g.win[0].line[0], "FPS     100.0") == 0);
    CHECK(strcmp(g.win[0].line[1], "FRAME   10.00 MS") == 0);
    run_frames(1, 5000);                      /* a level load is left out of the session */
    ((fn_void)hook("_grSstWinClose@0"))();

    qpc_freq = 0;                             /* without the counter: no worst frame */
    restart("lfb", NULL, NULL);
    CHECK(((fn_winopen)hook("_grSstWinOpen@28"))(0, 0, 0, 0, 0, 2, 1) == 1);
    run_frames(200, 6);
    CHECK(strcmp(g.win[0].line[0], "FPS     100.0") == 0);
    CHECK(strcmp(g.win[0].line[1], "FRAME   10.00 MS") == 0);
    CHECK(strncmp(g.win[0].line[2], "320X200", 7) == 0);
    ((fn_void)hook("_grSstWinClose@0"))();
    qpc_freq = 1000000;
    swap_cost_ms = 0;
}

/* The first 2 s (logos) are not measured; the line is optional. */
static void test_session(void)
{
    ini_skip = 2;
    ini_show_stats = 1;
    restart("lfb", NULL, NULL);
    CHECK(((fn_winopen)hook("_grSstWinOpen@28"))(0, 0, 0, 0, 0, 2, 1) == 1);
    run_frames(20, 100);                      /* 2 s of intro at 10 FPS */
    CHECK(g.session.frames == 0);
    CHECK(strcmp(g.win[0].line[2], "1% LOW     --") == 0);   /* no figure yet */
    run_frames(300, 10);                      /* 3 s at 100 FPS */
    run_frames(4, 50);
    run_frames(60, 10);
    build_lines(&g.win[0]);
    CHECK(strcmp(g.win[0].line[2], "1% LOW   19.9") == 0);
    CHECK(strcmp(g.win[0].line[3], "0.1%     19.9") == 0);
    CHECK(strncmp(g.win[0].line[4], "320X200", 7) == 0);
    ((fn_void)hook("_grSstWinClose@0"))();
    CHECK(count("session skipped seconds: 2") == 1);
    CHECK(count("session frames: 354") == 1);
    CHECK(count("session AVG FPS: 95.6") == 1);
    CHECK(count("session FRAME ms average: 10.45") == 1);
    CHECK(count("session 1% LOW FPS: 19.9") == 1);
    CHECK(count("session worst frame ms: 50.0") == 1);
    CHECK(count("session MAX FPS (best second): 100.0") == 1);
    vo_overlay_shutdown();                    /* nothing new: not written twice */
    CHECK(count("session frames: ") == 1);

    ini_skip = 100000;                        /* out of range */
    ini_show_stats = 0;
    restart("lfb", NULL, NULL);
    CHECK(g.skip_ms == 20000 && count("skip_seconds out of range") == 1);
    ini_skip = 0;
}

/* The Voodoo2 driver reports GR_SSTTYPE_VOODOO: the PCI bus tells them apart. */
static void test_voodoo2_name(void)
{
    GrHwConfiguration hw;

    memset(&hw, 0, sizeof hw);
    hw.num_sst = 1;
    hw.SSTs[0].type = GR_SSTTYPE_VOODOO;
    hw.SSTs[0].sstBoard.VoodooConfig.fbRam = 4;
    for (fake_pci = 0; fake_pci <= VO_PCI_VOODOO2; fake_pci += VO_PCI_VOODOO2) {
        restart("lfb", NULL, NULL);
        CHECK(((fn_query)hook("_grSstQueryHardware@4"))(&hw) == 1);
        CHECK(((fn_winopen)hook("_grSstWinOpen@28"))(0, 0, 0, 0, 0, 2, 1) == 1);
        CHECK(g.win[0].card.kind == (fake_pci ? VO_CARD_VOODOO2 : VO_CARD_VOODOO));
    }
    fake_pci = 0;
}

static void press_bench(void)    /* Alt+F11 pressed and released */
{
    keys[VK_F11] = 1; keys[VK_MENU] = 1;
    run_frames(1, 40);
    keys[VK_F11] = 0; keys[VK_MENU] = 0;
    run_frames(1, 40);
}

static void test_benchmark(void)
{
    restart("lfb", NULL, NULL);
    CHECK(g.bench_vk == VK_F11 && g.bench_alt_vk == VK_MENU);
    CHECK(((fn_winopen)hook("_grSstWinOpen@28"))(0, 0, 0, 0, 0, 2, 1) == 1);
    run_frames(60, 10);
    press_bench();
    CHECK(strcmp(g.win[0].line[0], "REC IN 2") == 0);
    run_frames(200, 10);
    CHECK(strncmp(g.win[0].line[0], "REC 0:0", 7) == 0);
    CHECK(strncmp(g.win[0].line[1], "FPS", 3) == 0);
    press_bench();
    CHECK(out_files == 2 && strcmp(g.win[0].line[0], "BENCH SAVED") == 0);
    run_frames(400, 10);
    CHECK(strncmp(g.win[0].line[0], "FPS", 3) == 0);

    /* hidden overlay: only the indicator is drawn */
    g.visible = 0;
    press_bench();
    CHECK(g.win[0].nlines == 1 && strncmp(g.win[0].line[0], "REC IN", 6) == 0);
    memset(fb, 0, sizeof fb);
    run_frames(250, 10);
    {
        int i, drawn = 0, below = 0;           /* in the names' color, not white */

        for (i = 0; i < W * H; i++) {
            if (fb[i] == 0xFBC0)
                drawn++, below += i >= 20 * W;
        }
        CHECK(drawn > 20 && below == 0);
    }

    /* closing the window writes what was recorded */
    ((fn_void)hook("_grSstWinClose@0"))();
    CHECK(out_files == 4 && g.status[0] == '\0');

    /* and so does Glide shutting down */
    CHECK(((fn_winopen)hook("_grSstWinOpen@28"))(0, 0, 0, 0, 0, 2, 1) == 1);
    press_bench();
    run_frames(250, 10);
    ((fn_void)hook("_grGlideShutdown@0"))();
    CHECK(out_files == 6);
}

/* Out of the box: the card, FPS, the lows and the texture memory, with the
 * names in the 3dfx orange and the values in white. */
static void test_default_lines(void)
{
    GrHwConfiguration hw;
    int i, keys = 0;

    memset(&hw, 0, sizeof hw);
    hw.num_sst = 1;
    hw.SSTs[0].type = GR_SSTTYPE_Voodoo2;
    hw.SSTs[0].sstBoard.VoodooConfig.fbRam = 4;
    hw.SSTs[0].sstBoard.VoodooConfig.nTexelfx = 2;
    hw.SSTs[0].sstBoard.VoodooConfig.sliDetect = 1;
    hw.SSTs[0].sstBoard.VoodooConfig.tmuConfig[0].tmuRam = 4;
    hw.SSTs[0].sstBoard.VoodooConfig.tmuConfig[1].tmuRam = 4;
    ini_all_lines = 0;
    ini_show_stats = -1;
    restart("lfb", NULL, NULL);
    CHECK(((fn_query)hook("_grSstQueryHardware@4"))(&hw) == 1);
    CHECK(((fn_winopen)hook("_grSstWinOpen@28"))(0, 0, 0, 0, 0, 2, 1) == 1);
    memset(fb, 0, sizeof fb);
    run_frames(120, 10);
    CHECK(g.win[0].nlines == 6);
    CHECK(strncmp(g.win[0].line[4], "GLIDE ", 6) == 0);
    CHECK(strcmp(g.win[0].line[5], "2X VOODOO2 12MB SLI") == 0);
    CHECK(strncmp(g.win[0].line[0], "FPS ", 4) == 0);
    CHECK(strncmp(g.win[0].line[1], "1% LOW ", 7) == 0);
    CHECK(strncmp(g.win[0].line[2], "0.1% ", 5) == 0);
    CHECK(strncmp(g.win[0].line[3], "MEM ", 4) == 0);
    CHECK(g.style.key_rgb == 0xFF7800 && g.style.rgb == 0xFFFFFF);
    CHECK(g.win[0].scene.nkey > 0 && g.win[0].scene.nkey < g.win[0].scene.n);
    for (i = 0; i < W * H; i++)
        keys += fb[i] == 0xFBC0;              /* FF7800 in RGB565 */
    CHECK(keys > 50 && lit(0, 0, W, H) > 50);
    ini_all_lines = 1;
    ini_show_stats = 0;
}

void vo_shot_take(DWORD now, const vo_card *c)
{
    int i, lit_now = 0;

    (void)now; (void)c;
    shot_takes++;
    for (i = 0; i < W * H; i++)
        lit_now += fb[i] != 0;
    shot_saw_triangles = lit_now;     /* what the picture would contain */
    shot_notice = "SHOT SAVED";
}

static void press_shot(void)     /* Alt+F12 pressed */
{
    keys[VK_F12] = 1; keys[VK_MENU] = 1;
    run_frames(1, 40);
    keys[VK_F12] = 0; keys[VK_MENU] = 0;
}

static void test_screenshot(void)
{
    typedef void (FX_CALL *fn_g)(FxU32);
    int before;

    restart("lfb", NULL, NULL);
    CHECK(g.shot_vk == VK_F12 && g.shot_alt_vk == VK_MENU);
    before = shot_windows;
    CHECK(((fn_winopen)hook("_grSstWinOpen@28"))(0, 0, 0, 0, 0, 2, 1) == 1);
    CHECK(shot_windows == before + 1);
    run_frames(60, 10);

    shot_takes = 0;
    press_shot();
    CHECK(shot_takes == 0);                  /* at the next swap, not this one */
    memset(fb, 0, sizeof fb);
    run_frames(1, 40);
    CHECK(shot_takes == 1 && shot_saw_triangles == 0);     /* before the overlay */
    CHECK(lit(0, 0, W, H) > 0);              /* which was still drawn */
    CHECK(!g.win[0].prev_ok || g.win[0].win_n < 1000);
    run_frames(2, 40);
    CHECK(strcmp(g.win[0].line[0], "SHOT SAVED") == 0);

    shot_overlay = 1;                        /* include_overlay: after drawing */
    press_shot();
    CHECK(strncmp(g.win[0].line[0], "FPS", 3) == 0);       /* the notice is gone */
    memset(fb, 0, sizeof fb);
    run_frames(1, 40);
    CHECK(shot_takes == 2 && shot_saw_triangles > 0);
    shot_overlay = 0;

    shot_busy = 1;
    run_frames(1, 40);
    press_shot();
    run_frames(2, 40);
    CHECK(shot_takes == 2);
    shot_busy = 0;
    shot_notice = NULL;

    ((fn_g)hook("_grGammaCorrectionValue@4"))(0x3FD9999AUL);      /* 1.7f */
    CHECK(shot_gamma[0] == 1700 && shot_gamma[2] == 1700);
    before = shot_finishes;
    ((fn_void)hook("_grSstWinClose@0"))();
    CHECK(shot_finishes == before + 1);
}

int main(void)
{
    GrHwConfiguration hw;
    GrTexInfo ti;

    vo_overlay_init("x.ini", "x.dll");
    CHECK(nhooks == 9);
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
    CHECK(g.win[0].w == W && g.win[0].h == H);

    memset(&ti, 0, sizeof ti);
    ((fn_dlmip)hook("_grTexDownloadMipMap@16"))(0, 0x100000, 0, &ti);          /* 1 MB from 1 MB on */
    ((fn_dllevel)hook("_grTexDownloadMipMapLevel@32"))(1, 0x80000, 0, 0, 0, 0, 3, NULL); /* 512 KB */
    CHECK(vo_tex_used(&g.win[0].tex[0]) == 0x100000UL && vo_tex_used(&g.win[0].tex[1]) == 0x80000UL);

    memset(fb, 0, sizeof fb);
    run_frames(60, 10);   /* 600 ms at 10 ms/frame = 100 FPS */
    CHECK(g.win[0].nlines == 7);
    CHECK(strcmp(g.win[0].line[5], "GLIDE 2.56.0.459") == 0);
    CHECK(strcmp(g.win[0].line[6], "2X VOODOO2 12MB SLI") == 0);
    CHECK(strcmp(g.win[0].line[0], "FPS     100.0") == 0);
    CHECK(strcmp(g.win[0].line[1], "FRAME   10.00 MS") == 0);
    CHECK(strcmp(g.win[0].line[2], "320X200 60HZ") == 0);
    CHECK(strcmp(g.win[0].line[3], "MEM 1.0/4 0.5/4MB FB 0.2/4MB") == 0);
    CHECK(strcmp(g.win[0].line[4], "RAM 45/128MB") == 0);
    CHECK(locks == unlocks && locks == 11);   /* text appears after the first 500 ms */
    CHECK(real_swaps == 63);
    CHECK(lit(0, 0, 200, 70) > 100);          /* text is in the top-left corner */
    CHECK(lit(0, 100, W, H - 100) == 0);      /* and nowhere else */
    CHECK(lit(250, 0, 70, 70) == 0);

    /* bigger text (150%) is taller and still confined to the top-left */
    g.style.size = 150;
    build_lines(&g.win[0]);
    memset(fb, 0, sizeof fb);
    run_frames(1, 10);
    CHECK(lit(0, 0, 200, 130) > 100);
    CHECK(lit(0, 130, W, H - 130) == 0);
    if (getenv("VO_TEST_DUMP")) {   /* ASCII view of the top-left corner */
        int x, y;
        for (y = 0; y < 44; y++) {
            for (x = 0; x < 150; x++) putchar(fb[y * W + x] == 0xFFFF ? '#' : fb[y * W + x] ? '.' : ' ');
            putchar('\n');
        }
    }
    g.style.size = 0;
    build_lines(&g.win[0]);

    /* without SLI the single board holds all the buffers */
    g.win[0].card.sli = 0;
    build_lines(&g.win[0]);
    CHECK(strcmp(g.win[0].line[6], "VOODOO2 12MB SLI OFF") == 0);
    CHECK(strcmp(g.win[0].line[3], "MEM 1.0/4 0.5/4MB FB 0.4/4MB") == 0);
    g.win[0].card.sli = 1;
    build_lines(&g.win[0]);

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
        CHECK(g.win[0].lock_failures == MAX_LOCK_FAILURES);
    }
    lock_ok = 1;

    /* hotkey Alt+R toggles on the press edge only, and a hidden overlay never locks */
    {
        int l = locks;
        g.win[0].lock_failures = 0;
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
    ((fn_void)hook("_grSstWinClose@0"))();
    {
        int l = locks;
        run_frames(5, 10);
        CHECK(locks == l);
    }

    CHECK(strstr(logbuf, "session AVG FPS: ") != NULL);
    CHECK(strstr(logbuf, "session worst frame ms: ") != NULL);
    CHECK(strstr(logbuf, "invalid") == NULL);
    CHECK(count("ab ") == 0);
    test_ab();
    test_ab_text();
    test_f32();
    test_style();
    test_renderers();
    test_boards();
    test_clock();
    test_timing();
    test_session();
    test_voodoo2_name();
    test_benchmark();
    test_default_lines();
    test_screenshot();
    printf(failed ? "%d FAILED\n" : "all overlay tests passed\n", failed);
    return failed != 0;
}
