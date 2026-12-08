/* voodoo-osd self-test - a FAKE glide2x.dll (our own code, MIT). It stands in for
 * the real 3dfx runtime: a 640x480 or 1024x768 RGB565 frame buffer in memory, call counters,
 * a simulated Voodoo2 12 MB, a configurable swap/lock cost, the part of the render
 * state the overlay touches and a small rasterizer for untextured triangles.
 * The buffers are kept as seen on screen (row 0 = top) whatever the origin.
 *
 * Environment:
 *   FAKEGLIDE_FAMILY   0 Voodoo2 (default), 1 Voodoo Graphics, 2 Voodoo Rush,
 *                      3 Banshee or later (poses as an SST-1, like the real one)
 *   FAKEGLIDE_BOARDS   1 or 2 boards (default 1)
 *   FAKEGLIDE_SLI      1 = report an SLI pair (default 0)
 *   FAKEGLIDE_SWAP_US  microseconds every grBufferSwap takes (default 0)
 *   FAKEGLIDE_LOCK_US  microseconds every grLfbLock takes (default 0)
 *   FAKEGLIDE_CORNER   corner kept in the image: 0 tl, 1 tr, 2 bl, 3 br (default 0)
 *
 * On grSstWinClose it writes into the current directory:
 *   fake.bmp   CROP_W x CROP_H pixels of a corner of the last frame shown (RGB332)
 *   fake.txt   counters, one "name value" per line */
#include "fakeutil.h"
#include <glide.h>
#include "fake_table.h"

#define MAX_W 1024
#define MAX_H 768
#define CROP_W 320
#define CROP_H 128

extern unsigned long fk_stub_calls[FK_STUBS];

static int scr_w = 640, scr_h = 480;
static unsigned short back[MAX_W * MAX_H];
static unsigned short front[MAX_W * MAX_H];
static unsigned short clear_color;
static int is_open;

/* What grGlideGetState saves. Must fit in GrState. */
typedef struct {
    FxU32 origin;
    FxU32 cc[5], ac[5], blend[4], mask_rgb, mask_a;
    FxU32 depth_mode, depth_mask, alpha_test, fog, chroma, render_buffer, cull, it_light;
    FxU32 clip[4];
} fk_state_t;

typedef char fk_state_fits[sizeof(fk_state_t) <= sizeof(GrState) ? 1 : -1];

static fk_state_t st;
static unsigned short lfb_flip[MAX_W * MAX_H];  /* LFB view for a lower left origin */
static int lfb_flipped;
static unsigned long n_tri, n_bad_tri, frame_tri, max_frame_tri, n_getstate, n_setstate;

static unsigned long n_swap, n_clear, n_lock, n_unlock, n_query, n_select,
                     n_open, n_close, n_dlmip, n_dllevel, n_init, n_shutdown;

static void spin_us(unsigned long us)
{
    LARGE_INTEGER f, a, b;
    unsigned long want;

    if (us == 0 || us > 1000000UL ||
        !QueryPerformanceFrequency(&f) || !QueryPerformanceCounter(&a))
        return;
    want = (f.LowPart / 1000UL) * us / 1000UL;
    do {
        if (!QueryPerformanceCounter(&b))
            return;
    } while (b.LowPart - a.LowPart < want);
}

/* ---- output files ---- */

static int write_all(HANDLE h, const void *p, DWORD n)
{
    DWORD done = 0;

    return WriteFile(h, p, n, &done, NULL) && done == n;
}

/* Top-left pixel of the corner kept in the image. */
static void crop_origin(int *x0, int *y0)
{
    unsigned long c = env_num("FAKEGLIDE_CORNER", 0);

    *x0 = (c & 1) != 0 ? scr_w - CROP_W : 0;
    *y0 = (c & 2) != 0 ? scr_h - CROP_H : 0;
}

static void dump_bmp(void)
{
    BITMAPFILEHEADER fh;
    BITMAPINFOHEADER ih;
    static RGBQUAD pal[256];
    HANDLE h;
    int x0, y0, i;

    h = CreateFileA("fake.bmp", GENERIC_WRITE, 0, NULL, CREATE_ALWAYS,
                    FILE_ATTRIBUTE_NORMAL, NULL);
    if (h == INVALID_HANDLE_VALUE)
        return;
    fh.bfType = 0x4D42;
    fh.bfOffBits = sizeof fh + sizeof ih + sizeof pal;
    fh.bfSize = fh.bfOffBits + CROP_W * CROP_H;
    fh.bfReserved1 = 0;
    fh.bfReserved2 = 0;
    ih.biSize = sizeof ih;
    ih.biWidth = CROP_W;
    ih.biHeight = CROP_H;
    ih.biPlanes = 1;
    ih.biBitCount = 8;
    ih.biCompression = BI_RGB;
    ih.biSizeImage = CROP_W * CROP_H;
    ih.biXPelsPerMeter = 0;
    ih.biYPelsPerMeter = 0;
    ih.biClrUsed = 256;
    ih.biClrImportant = 0;
    for (i = 0; i < 256; i++) {
        pal[i].rgbRed = (BYTE)((i >> 5) * 255 / 7);
        pal[i].rgbGreen = (BYTE)(((i >> 2) & 7) * 255 / 7);
        pal[i].rgbBlue = (BYTE)((i & 3) * 255 / 3);
        pal[i].rgbReserved = 0;
    }
    crop_origin(&x0, &y0);
    if (write_all(h, &fh, sizeof fh) && write_all(h, &ih, sizeof ih) &&
        write_all(h, pal, sizeof pal)) {
        int y;

        for (y = CROP_H - 1; y >= 0; y--) {          /* BMP rows are bottom-up */
            static unsigned char row[CROP_W];
            int x;

            for (x = 0; x < CROP_W; x++) {
                unsigned p = front[(y0 + y) * scr_w + x0 + x];

                row[x] = (unsigned char)(((p >> 13) << 5) | (((p >> 8) & 7) << 2) |
                                         ((p >> 3) & 3));
            }
            if (!write_all(h, row, sizeof row))
                break;
        }
    }
    CloseHandle(h);
}

static void put_stat(HANDLE h, const char *name, unsigned long v)
{
    char t[96];
    char num[12];
    unsigned n;
    unsigned i = sizeof num;

    lstrcpynA(t, name, 64);      /* bounded and always terminated */
    n = (unsigned)lstrlenA(t);
    t[n++] = ' ';
    do {
        num[--i] = (char)('0' + v % 10UL);
        v /= 10UL;
    } while (v != 0 && i > 0);
    while (i < sizeof num)
        t[n++] = num[i++];
    t[n++] = '\n';
    write_all(h, t, n);
}

static void dump_stats(void)
{
    unsigned long inside = 0, outside = 0, stubs = 0;
    HANDLE h;
    int x, y, x0, y0;
    unsigned i;

    crop_origin(&x0, &y0);
    for (y = 0; y < scr_h; y++) {
        for (x = 0; x < scr_w; x++) {
            if (front[y * scr_w + x] == clear_color)
                continue;
            if (x >= x0 && x < x0 + CROP_W && y >= y0 && y < y0 + CROP_H)
                inside++;
            else
                outside++;
        }
    }
    for (i = 0; i < FK_STUBS; i++)
        stubs += fk_stub_calls[i];

    h = CreateFileA("fake.txt", GENERIC_WRITE, 0, NULL, CREATE_ALWAYS,
                    FILE_ATTRIBUTE_NORMAL, NULL);
    if (h == INVALID_HANDLE_VALUE)
        return;
    put_stat(h, "init", n_init);
    put_stat(h, "query", n_query);
    put_stat(h, "select", n_select);
    put_stat(h, "winopen", n_open);
    put_stat(h, "winclose", n_close);
    put_stat(h, "clear", n_clear);
    put_stat(h, "swap", n_swap);
    put_stat(h, "lock", n_lock);
    put_stat(h, "unlock", n_unlock);
    put_stat(h, "triangles", n_tri);
    put_stat(h, "bad_triangles", n_bad_tri);
    put_stat(h, "max_triangles_per_frame", max_frame_tri);
    put_stat(h, "getstate", n_getstate);
    put_stat(h, "setstate", n_setstate);
    put_stat(h, "texmipmap", n_dlmip);
    put_stat(h, "texlevel", n_dllevel);
    put_stat(h, "stubcalls", stubs);
    put_stat(h, "pixels_in_corner", inside);
    put_stat(h, "pixels_elsewhere", outside);
    CloseHandle(h);
}

/* ---- Glide functions (the exports jump here, see gen-fake.awk) ---- */

void __stdcall fk_grGlideInit(void) { n_init++; }
void __stdcall fk_grGlideShutdown(void) { n_shutdown++; }

static void board(GrHwConfiguration *hw, int n, unsigned long family)
{
    GrVoodooConfig_t *v = &hw->SSTs[n].sstBoard.VoodooConfig;

    if (family == 2) {
        hw->SSTs[n].type = GR_SSTTYPE_SST96;
        hw->SSTs[n].sstBoard.SST96Config.fbRam = 2;
        hw->SSTs[n].sstBoard.SST96Config.nTexelfx = 1;
        hw->SSTs[n].sstBoard.SST96Config.tmuConfig.tmuRam = 4;
        return;
    }
    hw->SSTs[n].type = family == 0 ? GR_SSTTYPE_Voodoo2 : GR_SSTTYPE_VOODOO;
    v->fbRam = family == 1 ? 2 : (family == 3 ? 16 : 4);
    v->fbiRev = 2;
    v->nTexelfx = family == 1 ? 1 : 2;
    v->sliDetect = env_num("FAKEGLIDE_SLI", 0) != 0;
    v->tmuConfig[0].tmuRam = family == 3 ? 2 : (family == 1 ? 2 : 4);
    v->tmuConfig[1].tmuRam = v->tmuConfig[0].tmuRam;
}

FxBool __stdcall fk_grSstQueryHardware(GrHwConfiguration *hw)
{
    unsigned char *p = (unsigned char *)hw;
    unsigned long family = env_num("FAKEGLIDE_FAMILY", 0);
    unsigned i;
    int n;

    n_query++;
    if (hw == NULL)
        return FXFALSE;
    for (i = 0; i < sizeof *hw; i++)
        p[i] = 0;
    hw->num_sst = env_num("FAKEGLIDE_BOARDS", 1) == 2 ? 2 : 1;
    for (n = 0; n < hw->num_sst; n++)
        board(hw, n, family);
    return FXTRUE;
}

void __stdcall fk_grSstSelect(int which)
{
    (void)which;
    n_select++;
}

FxBool __stdcall fk_grSstWinOpen(FxU32 hwnd, GrScreenResolution_t res,
                                 GrScreenRefresh_t refresh, GrColorFormat_t cf,
                                 GrOriginLocation_t origin, int ncol, int naux)
{
    (void)hwnd; (void)refresh; (void)cf; (void)ncol; (void)naux;
    n_open++;
    if (res != GR_RESOLUTION_640x480 && res != GR_RESOLUTION_1024x768)
        return FXFALSE;
    scr_w = res == GR_RESOLUTION_1024x768 ? 1024 : 640;
    scr_h = res == GR_RESOLUTION_1024x768 ? 768 : 480;
    st.origin = (FxU32)origin;
    st.render_buffer = GR_BUFFER_BACKBUFFER;
    st.mask_rgb = 1;
    st.clip[0] = 0;
    st.clip[1] = 0;
    st.clip[2] = scr_w;
    st.clip[3] = scr_h;
    is_open = 1;
    return FXTRUE;
}

void __stdcall fk_grSstWinClose(void)
{
    n_close++;
    if (!is_open)
        return;
    is_open = 0;
    dump_bmp();
    dump_stats();
}

FxU32 __stdcall fk_grSstScreenWidth(void) { return scr_w; }
FxU32 __stdcall fk_grSstScreenHeight(void) { return scr_h; }

/* Simplification: the low 16 bits of 'color' are used as an RGB565 value. */
void __stdcall fk_grBufferClear(GrColor_t color, GrAlpha_t alpha, FxU16 depth)
{
    unsigned i;

    (void)alpha; (void)depth;
    n_clear++;
    clear_color = (unsigned short)color;
    for (i = 0; i < (unsigned)(scr_w * scr_h); i++)
        back[i] = clear_color;
}

void __stdcall fk_grBufferSwap(int interval)
{
    unsigned i;

    (void)interval;
    n_swap++;
    if (frame_tri > max_frame_tri)
        max_frame_tri = frame_tri;
    frame_tri = 0;
    for (i = 0; i < (unsigned)(scr_w * scr_h); i++)
        front[i] = back[i];
    spin_us(env_num("FAKEGLIDE_SWAP_US", 0));
}

static void flip_copy(unsigned short *dst, const unsigned short *src)
{
    int x, y;

    for (y = 0; y < scr_h; y++)
        for (x = 0; x < scr_w; x++)
            dst[y * scr_w + x] = src[(scr_h - 1 - y) * scr_w + x];
}

FxBool __stdcall fk_grLfbLock(GrLock_t type, GrBuffer_t buffer, GrLfbWriteMode_t mode,
                              GrOriginLocation_t origin, FxBool pipeline,
                              GrLfbInfo_t *info)
{
    (void)type; (void)origin; (void)pipeline;
    n_lock++;
    if (!is_open || buffer != GR_BUFFER_BACKBUFFER ||
        mode != GR_LFBWRITEMODE_565 || info == NULL)
        return FXFALSE;
    spin_us(env_num("FAKEGLIDE_LOCK_US", 0));
    lfb_flipped = st.origin == GR_ORIGIN_LOWER_LEFT;
    if (lfb_flipped)
        flip_copy(lfb_flip, back);
    info->lfbPtr = lfb_flipped ? lfb_flip : back;
    info->strideInBytes = scr_w * 2;
    info->writeMode = GR_LFBWRITEMODE_565;
    info->origin = (GrOriginLocation_t)st.origin;
    return FXTRUE;
}

FxBool __stdcall fk_grLfbUnlock(GrLock_t type, GrBuffer_t buffer)
{
    (void)type; (void)buffer;
    n_unlock++;
    if (lfb_flipped)
        flip_copy(back, lfb_flip);
    lfb_flipped = 0;
    return FXTRUE;
}

void __stdcall fk_grTexDownloadMipMap(GrChipID_t tmu, FxU32 start, FxU32 even_odd,
                                      GrTexInfo *info)
{
    (void)tmu; (void)start; (void)even_odd; (void)info;
    n_dlmip++;
}

void __stdcall fk_grTexDownloadMipMapLevel(GrChipID_t tmu, FxU32 start, GrLOD_t lod,
                                           GrLOD_t large_lod, GrAspectRatio_t aspect,
                                           GrTextureFormat_t fmt, FxU32 even_odd,
                                           void *data)
{
    (void)tmu; (void)start; (void)lod; (void)large_lod; (void)aspect; (void)fmt;
    (void)even_odd; (void)data;
    n_dllevel++;
}

FxU32 __stdcall fk_grTexTextureMemRequired(FxU32 even_odd, GrTexInfo *info)
{
    (void)even_odd; (void)info;
    return 1024UL * 1024UL;
}

FxU32 __stdcall fk_grTexCalcMemRequired(GrLOD_t a, GrLOD_t b, GrAspectRatio_t c,
                                        GrTextureFormat_t d)
{
    (void)a; (void)b; (void)c; (void)d;
    return 512UL * 1024UL;
}

/* ---- render state ---- */

void __stdcall fk_grGlideGetState(GrState *s)
{
    const unsigned char *src = (const unsigned char *)&st;
    unsigned char *dst = (unsigned char *)s;
    unsigned i;

    n_getstate++;
    for (i = 0; s != NULL && i < sizeof *s; i++)
        dst[i] = i < sizeof st ? src[i] : 0;
}

void __stdcall fk_grGlideSetState(const GrState *s)
{
    const unsigned char *src = (const unsigned char *)s;
    unsigned char *dst = (unsigned char *)&st;
    unsigned i;

    n_setstate++;
    for (i = 0; s != NULL && i < sizeof st; i++)
        dst[i] = src[i];
}

static void set5(FxU32 *d, FxU32 a, FxU32 b, FxU32 c, FxU32 e, FxU32 f)
{
    d[0] = a; d[1] = b; d[2] = c; d[3] = e; d[4] = f;
}

void __stdcall fk_grColorCombine(FxU32 f, FxU32 fac, FxU32 l, FxU32 o, FxU32 inv)
{
    set5(st.cc, f, fac, l, o, inv);
}

void __stdcall fk_grAlphaCombine(FxU32 f, FxU32 fac, FxU32 l, FxU32 o, FxU32 inv)
{
    set5(st.ac, f, fac, l, o, inv);
}

void __stdcall fk_grAlphaBlendFunction(FxU32 a, FxU32 b, FxU32 c, FxU32 d)
{
    st.blend[0] = a; st.blend[1] = b; st.blend[2] = c; st.blend[3] = d;
}

void __stdcall fk_grColorMask(FxU32 rgb, FxU32 a) { st.mask_rgb = rgb; st.mask_a = a; }
void __stdcall fk_grDepthBufferMode(FxU32 v) { st.depth_mode = v; }
void __stdcall fk_grDepthMask(FxU32 v) { st.depth_mask = v; }
void __stdcall fk_grAlphaTestFunction(FxU32 v) { st.alpha_test = v; }
void __stdcall fk_grFogMode(FxU32 v) { st.fog = v; }
void __stdcall fk_grChromakeyMode(FxU32 v) { st.chroma = v; }
void __stdcall fk_grRenderBuffer(FxU32 v) { st.render_buffer = v; }
void __stdcall fk_grCullMode(FxU32 v) { st.cull = v; }
void __stdcall fk_grAlphaControlsITRGBLighting(FxU32 v) { st.it_light = v; }
void __stdcall fk_grSstOrigin(FxU32 v) { st.origin = v; }

void __stdcall fk_grClipWindow(FxU32 x0, FxU32 y0, FxU32 x1, FxU32 y1)
{
    st.clip[0] = x0; st.clip[1] = y0; st.clip[2] = x1; st.clip[3] = y1;
}

/* ---- triangles ---- */

/* Integer value of a float's bits, without the FPU; -1 if it is not a small
 * non-negative integer (the overlay only uses those). */
static long f2i(FxU32 bits)
{
    long e = (long)((bits >> 23) & 0xFF) - 127;
    FxU32 m = (bits & 0x7FFFFFUL) | 0x800000UL;

    if (bits == 0)
        return 0;
    if ((bits & 0x80000000UL) != 0 || e < 0 || e > 22 || (m & ((1UL << (23 - e)) - 1)) != 0)
        return -1;
    return (long)(m >> (23 - e));
}

static int state_ok(const fk_state_t *s, long alpha)
{
    int i;

    for (i = 0; i < 2; i++) {
        const FxU32 *c = i == 0 ? s->cc : s->ac;

        if (c[0] != GR_COMBINE_FUNCTION_LOCAL || c[2] != GR_COMBINE_LOCAL_ITERATED || c[4] != 0)
            return 0;
    }
    if (alpha < 255 && (s->blend[0] != GR_BLEND_SRC_ALPHA ||
                        s->blend[1] != GR_BLEND_ONE_MINUS_SRC_ALPHA))
        return 0;
    return s->mask_rgb != 0 && s->depth_mode == GR_DEPTHBUFFER_DISABLE &&
           s->depth_mask == 0 && s->alpha_test == GR_CMP_ALWAYS && s->fog == GR_FOG_DISABLE &&
           s->chroma == GR_CHROMAKEY_DISABLE && s->render_buffer == GR_BUFFER_BACKBUFFER &&
           s->cull == GR_CULL_DISABLE && s->it_light == 0;
}

static unsigned short blend565(unsigned short old, long r, long g, long b, long a)
{
    if (a < 255) {
        r = (r * a + (long)((old >> 11) << 3) * (255 - a)) / 255;
        g = (g * a + (long)(((old >> 5) & 0x3F) << 2) * (255 - a)) / 255;
        b = (b * a + (long)((old & 0x1F) << 3) * (255 - a)) / 255;
    }
    return (unsigned short)(((r >> 3) << 11) | ((g >> 2) << 5) | (b >> 3));
}

/* Is the pixel center (px, py) on the inner side of edge a->b? Doubled coordinates.
 * Pixels exactly on an edge belong to top and left edges only. */
static int inside(long ax, long ay, long bx, long by, long px, long py)
{
    long e = (bx - ax) * (py - ay) - (by - ay) * (px - ax);

    return e > 0 || (e == 0 && (by < ay || (by == ay && bx > ax)));
}

/* One color per triangle (that of the first vertex): enough for the overlay. */
void __stdcall fk_grDrawTriangle(const GrVertex *a, const GrVertex *b, const GrVertex *c)
{
    const GrVertex *v[3];
    const FxU32 *c0;
    long x[3], y[3], r, g, bl, al, px, py, x0, x1, y0, y1;
    int i;

    n_tri++;
    frame_tri++;
    v[0] = a; v[1] = b; v[2] = c;
    for (i = 0; i < 3; i++) {
        const FxU32 *bits = (const FxU32 *)v[i];

        x[i] = f2i(bits[GR_VERTEX_X_OFFSET]);
        y[i] = f2i(bits[GR_VERTEX_Y_OFFSET]);
        if (x[i] < 0 || y[i] < 0 || x[i] > scr_w || y[i] > scr_h) {
            n_bad_tri++;
            return;
        }
    }
    c0 = (const FxU32 *)a;
    r = f2i(c0[GR_VERTEX_R_OFFSET]);
    g = f2i(c0[GR_VERTEX_G_OFFSET]);
    bl = f2i(c0[GR_VERTEX_B_OFFSET]);
    al = f2i(c0[GR_VERTEX_A_OFFSET]);
    if (!state_ok(&st, al) || r < 0 || g < 0 || bl < 0 || al < 0) {
        n_bad_tri++;
        return;
    }
    if ((x[1] - x[0]) * (y[2] - y[0]) < (y[1] - y[0]) * (x[2] - x[0])) {
        long t = x[1]; x[1] = x[2]; x[2] = t;
        t = y[1]; y[1] = y[2]; y[2] = t;
    }
    x0 = x1 = x[0];
    y0 = y1 = y[0];
    for (i = 1; i < 3; i++) {
        if (x[i] < x0) x0 = x[i];
        if (x[i] > x1) x1 = x[i];
        if (y[i] < y0) y0 = y[i];
        if (y[i] > y1) y1 = y[i];
    }
    for (py = y0; py < y1; py++) {
        for (px = x0; px < x1; px++) {
            long sx = 2 * px + 1, sy = 2 * py + 1, row;

            if ((FxU32)px < st.clip[0] || (FxU32)px >= st.clip[2] ||
                (FxU32)py < st.clip[1] || (FxU32)py >= st.clip[3] ||
                !inside(2 * x[0], 2 * y[0], 2 * x[1], 2 * y[1], sx, sy) ||
                !inside(2 * x[1], 2 * y[1], 2 * x[2], 2 * y[2], sx, sy) ||
                !inside(2 * x[2], 2 * y[2], 2 * x[0], 2 * y[0], sx, sy))
                continue;
            row = st.origin == GR_ORIGIN_LOWER_LEFT ? scr_h - 1 - py : py;
            back[row * scr_w + px] = blend565(back[row * scr_w + px], r, g, bl, al);
        }
    }
}

BOOL __stdcall DllEntry(HINSTANCE self, DWORD reason, LPVOID reserved)
{
    (void)self; (void)reason; (void)reserved;
    return TRUE;
}
