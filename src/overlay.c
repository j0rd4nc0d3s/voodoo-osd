/* voodoo-osd - on-screen stats. Hooks a handful of Glide 2.x exports:
 *   grBufferSwap          count frames, draw the text into the back buffer (LFB)
 *   grSstQueryHardware    remember board type, RAM and SLI flag reported to the game
 *   grSstSelect           remember which board is in use
 *   grSstWinOpen/Close    window state and screen size
 *   grTexDownload*        track the highest texture address written per TMU
 * If a needed function is missing or the INI disables it, nothing is hooked. */
#include "vo.h"
#include <glide.h>

extern const unsigned char vo_font5x7[64][5];

typedef void   (FX_CALL *fn_swap)(int);
typedef FxBool (FX_CALL *fn_query)(GrHwConfiguration *);
typedef void   (FX_CALL *fn_select)(int);
typedef FxBool (FX_CALL *fn_winopen)(FxU32, GrScreenResolution_t, GrScreenRefresh_t,
                                     GrColorFormat_t, GrOriginLocation_t, int, int);
typedef void   (FX_CALL *fn_winclose)(void);
typedef void   (FX_CALL *fn_dlmip)(GrChipID_t, FxU32, FxU32, GrTexInfo *);
typedef void   (FX_CALL *fn_dllevel)(GrChipID_t, FxU32, GrLOD_t, GrLOD_t,
                                     GrAspectRatio_t, GrTextureFormat_t, FxU32, void *);
typedef FxU32  (FX_CALL *fn_memreq)(FxU32, GrTexInfo *);
typedef FxU32  (FX_CALL *fn_calc)(GrLOD_t, GrLOD_t, GrAspectRatio_t, GrTextureFormat_t);
typedef FxBool (FX_CALL *fn_lock)(GrLock_t, GrBuffer_t, GrLfbWriteMode_t,
                                  GrOriginLocation_t, FxBool, GrLfbInfo_t *);
typedef FxBool (FX_CALL *fn_unlock)(GrLock_t, GrBuffer_t);
typedef FxU32  (FX_CALL *fn_dim)(void);

#define MAX_LINES 4
#define LINE_CHARS 40
#define UPDATE_MS 500UL
#define MAX_LOCK_FAILURES 3

static struct {
    fn_swap swap;
    fn_query query;
    fn_select select;
    fn_winopen winopen;
    fn_winclose winclose;
    fn_dlmip dlmip;
    fn_dllevel dllevel;
    fn_memreq memreq;
    fn_calc calc;
    fn_lock lock;
    fn_unlock unlock;
    fn_dim width;
    fn_dim height;

    int size;                  /* text size in percent of 5x7 pixels; 0 = auto */
    int show_fps, show_info, show_mem;

    GrHwConfiguration hw;
    int have_hw;
    int board;
    char version[24];

    int open;
    FxU32 w, h;
    unsigned long fb_used;     /* bytes taken by color + aux buffers */
    FxU32 tex_top[GLIDE_NUM_TMU];

    DWORD t0;
    unsigned long frames;
    unsigned long fps10;
    char line[MAX_LINES][LINE_CHARS];
    int nlines;
    int lock_failures;
} g;

/* ---- tiny text builders (bounded) ---- */

static void cat_u(char *d, unsigned sz, unsigned long v)
{
    char num[12];
    unsigned i = sizeof num - 1;

    num[i] = '\0';
    do {
        num[--i] = (char)('0' + (v % 10UL));
        v /= 10UL;
    } while (v != 0 && i > 0);
    vo_strlcat(d, sz, num + i);
}

static void cat_fixed1(char *d, unsigned sz, unsigned long v10)
{
    cat_u(d, sz, v10 / 10UL);
    vo_strlcat(d, sz, ".");
    cat_u(d, sz, v10 % 10UL);
}

static unsigned long bytes_to_tenths_mb(unsigned long b)
{
    return (b / 1024UL * 10UL + 512UL) / 1024UL; /* rounded, no overflow for < 400 MB */
}

/* ---- statistics text ---- */

static const char *board_name(GrSstType t)
{
    switch (t) {
    case GR_SSTTYPE_VOODOO:  return "VOODOO";
    case GR_SSTTYPE_SST96:   return "VOODOO RUSH";
    case GR_SSTTYPE_AT3D:    return "AT3D";
    case GR_SSTTYPE_Voodoo2: return "VOODOO2";
    default:                 return "UNKNOWN";
    }
}

static void tex_and_fb_ram(int *fb_mb, int *tex_mb)
{
    int b = g.board;

    *fb_mb = 0;
    *tex_mb = 0;
    if (!g.have_hw || b < 0 || b >= g.hw.num_sst || b >= MAX_NUM_SST)
        return;
    switch (g.hw.SSTs[b].type) {
    case GR_SSTTYPE_VOODOO:
    case GR_SSTTYPE_Voodoo2: {
        const GrVoodooConfig_t *v = &g.hw.SSTs[b].sstBoard.VoodooConfig;
        int i;

        *fb_mb = v->fbRam;
        for (i = 0; i < v->nTexelfx && i < GLIDE_NUM_TMU; i++)
            *tex_mb += v->tmuConfig[i].tmuRam;
        break;
    }
    case GR_SSTTYPE_SST96: {
        const GrSst96Config_t *v = &g.hw.SSTs[b].sstBoard.SST96Config;

        *fb_mb = v->fbRam;
        *tex_mb = v->tmuConfig.tmuRam;
        break;
    }
    default:
        break;
    }
}

static void add_line(const char *s)
{
    if (g.nlines < MAX_LINES)
        vo_strlcpy(g.line[g.nlines++], LINE_CHARS, s);
}

static void build_lines(void)
{
    int b = g.board;

    g.nlines = 0;
    if (g.show_fps) {
        char *l = g.line[0];

        vo_strlcpy(l, LINE_CHARS, "FPS ");
        cat_fixed1(l, LINE_CHARS, g.fps10);
        g.nlines = 1;
    }
    if (g.show_info) {
        char t[LINE_CHARS];

        vo_strlcpy(t, sizeof t, "GLIDE ");
        vo_strlcat(t, sizeof t, g.version[0] != '\0' ? g.version : "2.X");
        add_line(t);
        if (g.have_hw && b >= 0 && b < g.hw.num_sst && b < MAX_NUM_SST) {
            GrSstType ty = g.hw.SSTs[b].type;

            vo_strlcpy(t, sizeof t, board_name(ty));
            if (ty == GR_SSTTYPE_VOODOO || ty == GR_SSTTYPE_Voodoo2)
                vo_strlcat(t, sizeof t, g.hw.SSTs[b].sstBoard.VoodooConfig.sliDetect
                                         ? " SLI ON" : " SLI OFF");
            add_line(t);
        }
    }
    if (g.show_mem) {
        char t[LINE_CHARS];
        int fb, tex, i;
        unsigned long used = 0;

        for (i = 0; i < GLIDE_NUM_TMU; i++)
            used += g.tex_top[i];
        tex_and_fb_ram(&fb, &tex);
        vo_strlcpy(t, sizeof t, "TEX ");
        cat_fixed1(t, sizeof t, bytes_to_tenths_mb(used));
        if (tex > 0) {
            vo_strlcat(t, sizeof t, "/");
            cat_u(t, sizeof t, (unsigned long)tex);
        }
        vo_strlcat(t, sizeof t, "MB");
        if (g.fb_used > 0 || fb > 0) {
            vo_strlcat(t, sizeof t, " FB ");
            cat_fixed1(t, sizeof t, bytes_to_tenths_mb(g.fb_used));
            if (fb > 0) {
                vo_strlcat(t, sizeof t, "/");
                cat_u(t, sizeof t, (unsigned long)fb);
            }
            vo_strlcat(t, sizeof t, "MB");
        }
        add_line(t);
    }
}

/* ---- drawing (RGB565 into the locked back buffer) ---- */

typedef struct {
    char *base;
    FxU32 stride;
    FxU32 w, h;
    int flip;      /* origin is lower left */
    int pct;       /* text size in percent */
} surface_t;

static void put_px(const surface_t *s, FxU32 x, FxU32 y, unsigned short c)
{
    FxU32 row;

    if (x >= s->w || y >= s->h)
        return;
    row = s->flip ? s->h - 1 - y : y;
    *(unsigned short *)(s->base + row * s->stride + x * 2) = c;
}

static void fill(const surface_t *s, int xa, int xb, int ya, int yb, unsigned short c)
{
    int x, y;

    for (y = ya; y < yb; y++)
        for (x = xa; x < xb; x++)
            put_px(s, (FxU32)x, (FxU32)y, c);
}

/* Glyph pixel (col,row) covers [col*pct/100, (col+1)*pct/100) screen pixels, so any
 * size >= 100% works (nearest neighbour) and spacing stays even. */
static void draw_string(const surface_t *s, int x0, int y0, const char *str,
                        unsigned short color)
{
    int ci, col, row;

    for (ci = 0; str[ci] != '\0'; ci++) {
        unsigned char ch = (unsigned char)str[ci];
        const unsigned char *gl;

        if (ch >= 'a' && ch <= 'z')
            ch = (unsigned char)(ch - 'a' + 'A');
        if (ch < 0x20 || ch > 0x5F)
            ch = '?';
        gl = vo_font5x7[ch - 0x20];
        for (col = 0; col < 5; col++) {
            int xa = x0 + (ci * 6 + col) * s->pct / 100;
            int xb = x0 + (ci * 6 + col + 1) * s->pct / 100;

            for (row = 0; row < 7; row++) {
                if (((gl[col] >> row) & 1) == 0)
                    continue;
                fill(s, xa, xb, y0 + row * s->pct / 100, y0 + (row + 1) * s->pct / 100,
                     color);
            }
        }
    }
}

static void draw_all(const surface_t *s)
{
    int pass, i;

    for (pass = 0; pass < 2; pass++) {
        int off = pass == 0 ? 1 : 0;

        for (i = 0; i < g.nlines; i++)
            draw_string(s, 2 + off, 2 + off + i * 9 * s->pct / 100, g.line[i],
                        pass == 0 ? (unsigned short)0x0000 : (unsigned short)0xFFFF);
    }
}

static void draw_overlay(void)
{
    GrLfbInfo_t info;
    surface_t s;

    if (g.nlines == 0 || g.w == 0 || g.h == 0 || g.lock_failures >= MAX_LOCK_FAILURES)
        return;
    info.size = sizeof info;
    if (!g.lock(GR_LFB_WRITE_ONLY | GR_LFB_IDLE, GR_BUFFER_BACKBUFFER,
                GR_LFBWRITEMODE_565, GR_ORIGIN_ANY, FXFALSE, &info)) {
        if (++g.lock_failures >= MAX_LOCK_FAILURES)
            vo_log("overlay disabled: cannot lock the back buffer");
        return;
    }
    if (info.lfbPtr != NULL && info.writeMode == GR_LFBWRITEMODE_565) {
        s.base = (char *)info.lfbPtr;
        s.stride = info.strideInBytes;
        s.w = g.w;
        s.h = g.h;
        s.flip = info.origin == GR_ORIGIN_LOWER_LEFT;
        s.pct = g.size != 0 ? g.size : (g.w >= 800 ? 200 : (g.w >= 640 ? 150 : 100));
        draw_all(&s);
    }
    g.unlock(GR_LFB_WRITE_ONLY, GR_BUFFER_BACKBUFFER);
}

/* ---- hooks ---- */

static void FX_CALL hk_swap(int interval)
{
    if (g.open) {
        DWORD now = GetTickCount();
        DWORD el = now - g.t0;

        g.frames++;
        if (el >= UPDATE_MS) {
            g.fps10 = g.frames * 10000UL / el;
            g.frames = 0;
            g.t0 = now;
            build_lines();
        }
        draw_overlay();
    }
    g.swap(interval);
}

static FxBool FX_CALL hk_query(GrHwConfiguration *hw)
{
    FxBool r = g.query(hw);

    if (r && hw != NULL) {
        const unsigned char *src = (const unsigned char *)hw;
        unsigned char *dst = (unsigned char *)&g.hw;
        unsigned i;

        for (i = 0; i < sizeof g.hw; i++)
            dst[i] = src[i];
        g.have_hw = 1;
    }
    return r;
}

static void FX_CALL hk_select(int which)
{
    g.board = which;
    g.select(which);
}

static FxBool FX_CALL hk_winopen(FxU32 hwnd, GrScreenResolution_t res,
                                 GrScreenRefresh_t refresh, GrColorFormat_t cf,
                                 GrOriginLocation_t origin, int ncol, int naux)
{
    FxBool r = g.winopen(hwnd, res, refresh, cf, origin, ncol, naux);

    if (r) {
        int i;

        g.w = g.width != NULL ? g.width() : 0;
        g.h = g.height != NULL ? g.height() : 0;
        for (i = 0; i < GLIDE_NUM_TMU; i++)
            g.tex_top[i] = 0;
        g.frames = 0;
        g.t0 = GetTickCount();
        g.fb_used = (unsigned long)g.w * g.h * 2UL *
                    (unsigned long)((ncol > 0 ? ncol : 0) + (naux > 0 ? naux : 0));
        g.nlines = 0;
        g.open = 1;
        vo_log_n("overlay: window open, width ", g.w);
        vo_log_n("overlay: window open, height ", g.h);
    }
    return r;
}

static void FX_CALL hk_winclose(void)
{
    g.open = 0;
    g.winclose();
}

static void note_tex(GrChipID_t tmu, FxU32 end)
{
    if (tmu >= 0 && tmu < GLIDE_NUM_TMU && end > g.tex_top[tmu])
        g.tex_top[tmu] = end;
}

static void FX_CALL hk_dlmip(GrChipID_t tmu, FxU32 start, FxU32 even_odd, GrTexInfo *info)
{
    g.dlmip(tmu, start, even_odd, info);
    if (info != NULL)
        note_tex(tmu, start + g.memreq(even_odd, info));
}

static void FX_CALL hk_dllevel(GrChipID_t tmu, FxU32 start, GrLOD_t this_lod,
                               GrLOD_t large_lod, GrAspectRatio_t aspect,
                               GrTextureFormat_t fmt, FxU32 even_odd, void *data)
{
    g.dllevel(tmu, start, this_lod, large_lod, aspect, fmt, even_odd, data);
    note_tex(tmu, start + g.calc(this_lod, this_lod, aspect, fmt));
}

/* ---- setup ---- */

static void read_version(const char *path)
{
    static char buf[2048];
    DWORD dummy = 0, n;
    VS_FIXEDFILEINFO *ff = NULL;
    UINT len = 0;

    n = GetFileVersionInfoSizeA((LPSTR)path, &dummy);
    if (n == 0 || n > sizeof buf)
        return;
    if (!GetFileVersionInfoA((LPSTR)path, 0, n, buf))
        return;
    if (!VerQueryValueA(buf, "\\", (LPVOID *)&ff, &len) || ff == NULL ||
        len < sizeof *ff || ff->dwSignature != 0xFEEF04BDUL)
        return;
    g.version[0] = '\0';
    cat_u(g.version, sizeof g.version, HIWORD(ff->dwFileVersionMS));
    vo_strlcat(g.version, sizeof g.version, ".");
    cat_u(g.version, sizeof g.version, LOWORD(ff->dwFileVersionMS));
    vo_strlcat(g.version, sizeof g.version, ".");
    cat_u(g.version, sizeof g.version, HIWORD(ff->dwFileVersionLS));
    vo_strlcat(g.version, sizeof g.version, ".");
    cat_u(g.version, sizeof g.version, LOWORD(ff->dwFileVersionLS));
}

void vo_overlay_init(const char *ini, const char *real_dll_path)
{
    UINT v;

    if (GetPrivateProfileIntA("overlay", "enabled", 1, ini) == 0) {
        vo_log("overlay: disabled in INI (pure pass-through)");
        return;
    }
    v = GetPrivateProfileIntA("overlay", "size", 0, ini);
    g.size = (v >= 100 && v <= 400) ? (int)v : 0; /* out of range: automatic */
    g.show_fps = GetPrivateProfileIntA("overlay", "fps", 1, ini) != 0;
    g.show_info = GetPrivateProfileIntA("overlay", "info", 1, ini) != 0;
    g.show_mem = GetPrivateProfileIntA("overlay", "memory", 1, ini) != 0;

    g.swap = (fn_swap)vo_real_proc("_grBufferSwap@4");
    g.query = (fn_query)vo_real_proc("_grSstQueryHardware@4");
    g.select = (fn_select)vo_real_proc("_grSstSelect@4");
    g.winopen = (fn_winopen)vo_real_proc("_grSstWinOpen@28");
    g.winclose = (fn_winclose)vo_real_proc("_grSstWinClose@0");
    g.dlmip = (fn_dlmip)vo_real_proc("_grTexDownloadMipMap@16");
    g.dllevel = (fn_dllevel)vo_real_proc("_grTexDownloadMipMapLevel@32");
    g.memreq = (fn_memreq)vo_real_proc("_grTexTextureMemRequired@8");
    g.calc = (fn_calc)vo_real_proc("_grTexCalcMemRequired@16");
    g.lock = (fn_lock)vo_real_proc("_grLfbLock@24");
    g.unlock = (fn_unlock)vo_real_proc("_grLfbUnlock@8");
    g.width = (fn_dim)vo_real_proc("_grSstScreenWidth@0");
    g.height = (fn_dim)vo_real_proc("_grSstScreenHeight@0");

    if (g.swap == NULL || g.lock == NULL || g.unlock == NULL ||
        g.winopen == NULL || g.winclose == NULL || g.query == NULL ||
        g.select == NULL || g.dlmip == NULL || g.dllevel == NULL ||
        g.memreq == NULL || g.calc == NULL || g.width == NULL || g.height == NULL) {
        vo_log("overlay: the real glide2x.dll lacks a needed export; pass-through only");
        return;
    }
    read_version(real_dll_path);
    vo_log_s("overlay: real Glide version ", g.version);

    if (vo_install("_grBufferSwap@4", (void *)hk_swap) &&
        vo_install("_grSstQueryHardware@4", (void *)hk_query) &&
        vo_install("_grSstSelect@4", (void *)hk_select) &&
        vo_install("_grSstWinOpen@28", (void *)hk_winopen) &&
        vo_install("_grSstWinClose@0", (void *)hk_winclose) &&
        vo_install("_grTexDownloadMipMap@16", (void *)hk_dlmip) &&
        vo_install("_grTexDownloadMipMapLevel@32", (void *)hk_dllevel))
        vo_log("overlay: hooks installed");
    else
        vo_log("overlay: failed to install hooks");
}
