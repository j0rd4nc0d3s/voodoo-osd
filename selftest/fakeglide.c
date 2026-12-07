/* voodoo-osd self-test - a FAKE glide2x.dll (our own code, MIT). It stands in for
 * the real 3dfx runtime: a 640x480 RGB565 frame buffer in memory, call counters,
 * a simulated Voodoo2 12 MB and a configurable swap/lock cost.
 *
 * Environment:
 *   FAKEGLIDE_SLI      1 = report an SLI pair (default 0)
 *   FAKEGLIDE_SWAP_US  microseconds every grBufferSwap takes (default 0)
 *   FAKEGLIDE_LOCK_US  microseconds every grLfbLock takes (default 0)
 *
 * On grSstWinClose it writes into the current directory:
 *   fake.bmp   the top-left CROP_W x CROP_H pixels of the last frame shown
 *   fake.txt   counters, one "name value" per line */
#include "fakeutil.h"
#include <glide.h>
#include "fake_table.h"

#define SCR_W 640
#define SCR_H 480
#define CROP_W 256
#define CROP_H 96

extern unsigned long fk_stub_calls[FK_STUBS];

static unsigned short back[SCR_W * SCR_H];
static unsigned short front[SCR_W * SCR_H];
static unsigned short clear_color;
static int is_open;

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

static void dump_bmp(void)
{
    BITMAPFILEHEADER fh;
    BITMAPINFOHEADER ih;
    HANDLE h;

    h = CreateFileA("fake.bmp", GENERIC_WRITE, 0, NULL, CREATE_ALWAYS,
                    FILE_ATTRIBUTE_NORMAL, NULL);
    if (h == INVALID_HANDLE_VALUE)
        return;
    fh.bfType = 0x4D42;
    fh.bfSize = sizeof fh + sizeof ih + CROP_W * CROP_H * 3;
    fh.bfReserved1 = 0;
    fh.bfReserved2 = 0;
    fh.bfOffBits = sizeof fh + sizeof ih;
    ih.biSize = sizeof ih;
    ih.biWidth = CROP_W;
    ih.biHeight = CROP_H;
    ih.biPlanes = 1;
    ih.biBitCount = 24;
    ih.biCompression = BI_RGB;
    ih.biSizeImage = CROP_W * CROP_H * 3;
    ih.biXPelsPerMeter = 0;
    ih.biYPelsPerMeter = 0;
    ih.biClrUsed = 0;
    ih.biClrImportant = 0;
    if (write_all(h, &fh, sizeof fh) && write_all(h, &ih, sizeof ih)) {
        static unsigned char row[CROP_W * 3];
        int x, y;

        for (y = CROP_H - 1; y >= 0; y--) {          /* BMP rows are bottom-up */
            for (x = 0; x < CROP_W; x++) {
                unsigned p = front[y * SCR_W + x];

                row[x * 3 + 0] = (unsigned char)((p & 0x1F) << 3);
                row[x * 3 + 1] = (unsigned char)(((p >> 5) & 0x3F) << 2);
                row[x * 3 + 2] = (unsigned char)(((p >> 11) & 0x1F) << 3);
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
    int x, y;
    unsigned i;

    for (y = 0; y < SCR_H; y++) {
        for (x = 0; x < SCR_W; x++) {
            if (front[y * SCR_W + x] == clear_color)
                continue;
            if (x < CROP_W && y < CROP_H)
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

FxBool __stdcall fk_grSstQueryHardware(GrHwConfiguration *hw)
{
    unsigned char *p = (unsigned char *)hw;
    GrVoodooConfig_t *v;
    unsigned i;

    n_query++;
    if (hw == NULL)
        return FXFALSE;
    for (i = 0; i < sizeof *hw; i++)
        p[i] = 0;
    hw->num_sst = 1;
    hw->SSTs[0].type = GR_SSTTYPE_Voodoo2;
    v = &hw->SSTs[0].sstBoard.VoodooConfig;
    v->fbRam = 4;
    v->fbiRev = 2;
    v->nTexelfx = 2;
    v->sliDetect = env_num("FAKEGLIDE_SLI", 0) != 0;
    v->tmuConfig[0].tmuRam = 4;
    v->tmuConfig[1].tmuRam = 4;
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
    (void)hwnd; (void)refresh; (void)cf; (void)origin; (void)ncol; (void)naux;
    n_open++;
    if (res != GR_RESOLUTION_640x480)
        return FXFALSE;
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

FxU32 __stdcall fk_grSstScreenWidth(void) { return SCR_W; }
FxU32 __stdcall fk_grSstScreenHeight(void) { return SCR_H; }

/* Simplification: the low 16 bits of 'color' are used as an RGB565 value. */
void __stdcall fk_grBufferClear(GrColor_t color, GrAlpha_t alpha, FxU16 depth)
{
    unsigned i;

    (void)alpha; (void)depth;
    n_clear++;
    clear_color = (unsigned short)color;
    for (i = 0; i < SCR_W * SCR_H; i++)
        back[i] = clear_color;
}

void __stdcall fk_grBufferSwap(int interval)
{
    unsigned i;

    (void)interval;
    n_swap++;
    for (i = 0; i < SCR_W * SCR_H; i++)
        front[i] = back[i];
    spin_us(env_num("FAKEGLIDE_SWAP_US", 0));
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
    info->lfbPtr = back;
    info->strideInBytes = SCR_W * 2;
    info->writeMode = GR_LFBWRITEMODE_565;
    info->origin = GR_ORIGIN_UPPER_LEFT;
    return FXTRUE;
}

FxBool __stdcall fk_grLfbUnlock(GrLock_t type, GrBuffer_t buffer)
{
    (void)type; (void)buffer;
    n_unlock++;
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

BOOL __stdcall DllEntry(HINSTANCE self, DWORD reason, LPVOID reserved)
{
    (void)self; (void)reason; (void)reserved;
    return TRUE;
}
