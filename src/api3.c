/* voodoo-osd - Glide 3.x layer. Hooks a handful of exports:
 *   grBufferSwap          count frames, draw the text into the back buffer
 *   grSstSelect           the board the next window opens on
 *   grSstWinOpen/Close    a context: its screen size, format and card
 *   grSelectContext       the context in use: the overlay follows it
 *   grGetProcAddress      to see grSstWinOpenExt (Voodoo4/5, 32 bpp)
 *   grGlideShutdown       forget every window
 *   gamma functions       the gamma screenshots must apply
 *   grTexDownload*        track the texture memory written per TMU
 * The hardware is asked with grGet and grGetString once a window is open.
 * If a needed function is missing or the INI disables it, nothing is hooked. */
#include "vo_core.h"
#include <g3ext.h>
#include "vo_shot.h"

typedef void   (FX_CALL *fn_swap)(FxU32);
typedef void   (FX_CALL *fn_select)(int);
typedef FxU32  (FX_CALL *fn_winopen)(FxU32, FxI32, FxI32, FxI32, FxI32, int, int);
typedef FxU32  (FX_CALL *fn_openext)(FxU32, FxI32, FxI32, FxI32, FxI32, FxU32, int, int);
typedef FxU32  (FX_CALL *fn_ctx)(FxU32);
typedef void   (FX_CALL *fn_void)(void);
typedef FxU32  (FX_CALL *fn_get)(FxU32, FxU32, FxI32 *);
typedef const char *(FX_CALL *fn_string)(FxU32);
typedef void  *(FX_CALL *fn_procaddr)(char *);
typedef void   (FX_CALL *fn_dlmip)(FxI32, FxU32, FxU32, void *);
typedef void   (FX_CALL *fn_dllevel)(FxI32, FxU32, FxI32, FxI32, FxI32, FxI32, FxU32, void *);
typedef FxU32  (FX_CALL *fn_memreq)(FxU32, void *);
typedef void   (FX_CALL *fn_dlpart)(FxI32, FxU32, FxI32, FxI32, FxI32, FxI32, FxU32, void *,
                                    int, int);

/* float arguments are passed on as their bits: no FPU here */
typedef void   (FX_CALL *fn_gamma)(FxU32, FxU32, FxU32);
typedef void   (FX_CALL *fn_ramp)(FxU32, FxU32 *, FxU32 *, FxU32 *);

static struct {
    fn_swap swap;
    fn_select select;
    fn_winopen winopen;
    fn_openext openext;        /* NULL until the game asks for it */
    fn_ctx winclose, selectctx;
    fn_void shutdown;
    fn_get get;
    fn_string string;
    fn_procaddr procaddr;
    fn_gamma gamma;            /* NULL = the DLL has none */
    fn_ramp ramp;
    fn_dlmip dlmip;
    fn_dllevel dllevel;
    fn_memreq memreq;
    fn_dlpart dlpart;          /* NULL = the DLL has none */
    vo_fn_calc calc;

    int board;
    FxU32 ctx[VO_BOARDS];      /* 0 = free slot */
    FxU32 w[VO_BOARDS], h[VO_BOARDS];
    int slot;
    int described;             /* the hardware details are in the log */
} a;

void vo_api_size(FxU32 *w, FxU32 *h)
{
    /* Glide 3 only reports the viewport, which the game may change: keep the
     * size seen when the window opened. */
    *w = a.w[a.slot];
    *h = a.h[a.slot];
}

static long get1(FxU32 pname)
{
    FxI32 v = 0;

    return a.get(pname, sizeof v, &v) == sizeof v && v > 0 ? (long)v : 0;
}

static void log_string(const char *what, FxU32 pname)
{
    const char *s = a.string(pname);

    if (s != NULL)
        vo_log_s(what, s);
}

static void log_hardware(int boards, long num_fb, long num_tmu, long fb, long tmu, long uma)
{
    log_string("glide3: renderer ", GR_RENDERER);
    log_string("glide3: version ", GR_VERSION);
    log_string("glide3: hardware ", GR_HARDWARE);
    log_string("glide3: extensions ", GR_EXTENSION);
    vo_log_n("glide3: boards ", (unsigned long)boards);
    vo_log_n("glide3: frame buffer chips ", (unsigned long)num_fb);
    vo_log_n("glide3: TMUs ", (unsigned long)num_tmu);
    vo_log_n("glide3: frame buffer MB ", (unsigned long)(fb >> 20));
    vo_log_n("glide3: MB per TMU ", (unsigned long)(tmu >> 20));
    vo_log_n("glide3: unified memory MB ", (unsigned long)(uma >> 20));
}

/* The card behind the current context. */
static void describe(vo_card *c)
{
    unsigned char *p = (unsigned char *)c;
    unsigned i;
    long num_fb, num_tmu, fb, tmu, uma;

    for (i = 0; i < sizeof *c; i++)
        p[i] = 0;
    num_fb = get1(GR_NUM_FB);
    num_tmu = get1(GR_NUM_TMU);
    fb = get1(GR_MEMORY_FB);
    tmu = get1(GR_MEMORY_TMU);
    uma = get1(GR_MEMORY_UMA);
    c->boards = (int)get1(GR_NUM_BOARDS);
    c->board = a.board;
    vo_card_from_hardware(c, a.string(GR_HARDWARE));

    if (!a.described) {         /* once: reopening must not fill the log */
        a.described = 1;
        log_hardware(c->boards, num_fb, num_tmu, fb, tmu, uma);
    }

    if (uma > 0 || vo_card_is_uma(c)) {
        if (!vo_card_is_uma(c))
            c->kind = VO_CARD_UMA;
        c->uma_mb = (int)(uma >> 20);
        if (c->kind == VO_CARD_VSA100 && c->chips == 0)
            c->chips = num_fb <= 4 ? (int)num_fb : 0;
        return;
    }
    c->sli = (c->kind == VO_CARD_VOODOO || c->kind == VO_CARD_VOODOO2) && num_fb == 2;
    c->fb_mb = (int)(fb >> 20);
    c->tex_mb = num_tmu <= VO_TMUS ? (int)(num_tmu * (tmu >> 20)) : 0;
    c->tmus = num_tmu <= VO_TMUS ? (int)num_tmu : 0;
}

static int find_slot(FxU32 ctx)
{
    int i;

    for (i = 0; i < VO_BOARDS; i++)
        if (a.ctx[i] == ctx)
            return i;
    return -1;
}

static void use_slot(int slot)
{
    a.slot = slot;
    vo_core_select(slot);
}

/* A window was opened; pixfmt = 0 when it came from plain grSstWinOpen. */
static void opened(FxU32 ctx, FxI32 refresh, FxU32 pixfmt, int buffers)
{
    FxI32 view[4] = { 0, 0, 0, 0 };
    FxI32 bits[4] = { 5, 6, 5, 0 };
    vo_card c;
    int slot, bpp, lfb_ok;

    slot = find_slot(ctx);
    if (slot < 0)
        slot = find_slot(0);
    if (slot < 0)
        slot = 0;
    a.ctx[slot] = ctx;
    use_slot(slot);
    if (a.get(GR_VIEWPORT, sizeof view, view) != sizeof view || view[2] <= 0 || view[3] <= 0) {
        vo_log("glide3: unknown screen size, nothing will be drawn");
        view[2] = view[3] = 0;
    }
    a.w[slot] = (FxU32)view[2];
    a.h[slot] = (FxU32)view[3];
    if (a.get(GR_BITS_RGBA, sizeof bits, bits) != sizeof bits) {
        bits[0] = 5;
        bits[1] = 6;
        bits[2] = 5;
    }
    bpp = bits[0] + bits[1] + bits[2] > 16 ? 4 : 2;
    lfb_ok = bpp == 2 && bits[1] == 6 && (pixfmt == 0 || pixfmt == GR_PIXFMT_RGB_565) &&
             !vo_aa_forced();
    describe(&c);
    vo_core_card(slot, &c);
    vo_core_open(a.w[slot], a.h[slot], buffers, bpp, (int)refresh, lfb_ok);
}

static void FX_CALL hk_swap(FxU32 interval)
{
    if (!vo_layer_inner())
        vo_core_swap((int)interval);
    vo_layer_enter();
    a.swap(interval);
    vo_layer_leave();
}

static void FX_CALL hk_select(int which)
{
    vo_layer_enter();
    a.select(which);
    vo_layer_leave();
    a.board = which;
}

static FxU32 FX_CALL hk_winopen(FxU32 hwnd, FxI32 res, FxI32 refresh, FxI32 cf,
                                FxI32 origin, int ncol, int naux)
{
    int inner = vo_layer_inner();
    FxU32 ctx;

    vo_layer_enter();
    ctx = a.winopen(hwnd, res, refresh, cf, origin, ncol, naux);
    vo_layer_leave();
    if (ctx != 0 && !inner)
        opened(ctx, refresh, 0, (ncol > 0 ? ncol : 0) + (naux > 0 ? naux : 0));
    return ctx;
}

static FxU32 FX_CALL hk_openext(FxU32 hwnd, FxI32 res, FxI32 refresh, FxI32 cf,
                                FxI32 origin, FxU32 pixfmt, int ncol, int naux)
{
    int inner = vo_layer_inner();
    FxU32 ctx;

    vo_layer_enter();
    ctx = a.openext(hwnd, res, refresh, cf, origin, pixfmt, ncol, naux);
    vo_layer_leave();
    if (ctx != 0 && !inner)
        opened(ctx, refresh, pixfmt, (ncol > 0 ? ncol : 0) + (naux > 0 ? naux : 0));
    return ctx;
}

static void *FX_CALL hk_procaddr(char *name)
{
    static const char want[] = "grSstWinOpenExt";
    void *p = a.procaddr(name);
    unsigned i = 0;

    if (p == NULL || name == NULL)
        return p;
    while (want[i] != '\0' && name[i] == want[i])
        i++;
    if (want[i] != '\0' || name[i] != '\0')
        return p;
    a.openext = (fn_openext)p;
    return (void *)hk_openext;
}

static FxU32 FX_CALL hk_winclose(FxU32 ctx)
{
    int slot = vo_layer_inner() ? -1 : find_slot(ctx);
    FxU32 r;

    if (ctx != 0 && slot >= 0) {
        int back = a.slot;

        use_slot(slot);
        vo_core_close();
        a.ctx[slot] = 0;
        use_slot(back);
    }
    vo_layer_enter();
    r = a.winclose(ctx);
    vo_layer_leave();
    return r;
}

static FxU32 FX_CALL hk_selectctx(FxU32 ctx)
{
    int inner = vo_layer_inner();
    FxU32 r;

    vo_layer_enter();
    r = a.selectctx(ctx);
    vo_layer_leave();
    if (r && !inner && ctx != 0 && find_slot(ctx) >= 0)
        use_slot(find_slot(ctx));
    return r;
}

static void FX_CALL hk_shutdown(void)
{
    if (!vo_layer_inner()) {
        int i;

        vo_core_reset();
        for (i = 0; i < VO_BOARDS; i++)
            a.ctx[i] = 0;
        a.slot = 0;
        a.board = 0;
        a.openext = NULL;
    }
    vo_layer_enter();
    a.shutdown();
    vo_layer_leave();
}

static void FX_CALL hk_dlmip(FxI32 tmu, FxU32 start, FxU32 even_odd, void *info)
{
    a.dlmip(tmu, start, even_odd, info);
    if (info != NULL)
        vo_core_tex((int)tmu, start, start + a.memreq(even_odd, info));
}

static void tex_level(FxI32 tmu, FxU32 start, FxI32 this_lod, FxI32 large_lod,
                      FxI32 aspect, FxI32 fmt, FxU32 even_odd)
{
    unsigned long from, to;

    if (vo_tex_level(a.calc, this_lod, large_lod, aspect, fmt, even_odd, start, &from, &to))
        vo_core_tex((int)tmu, from, to);
}

static void FX_CALL hk_dllevel(FxI32 tmu, FxU32 start, FxI32 this_lod, FxI32 large_lod,
                               FxI32 aspect, FxI32 fmt, FxU32 even_odd, void *data)
{
    a.dllevel(tmu, start, this_lod, large_lod, aspect, fmt, even_odd, data);
    tex_level(tmu, start, this_lod, large_lod, aspect, fmt, even_odd);
}

/* Some rows of a level: the whole level is the game's by now. */
static void FX_CALL hk_dlpart(FxI32 tmu, FxU32 start, FxI32 this_lod, FxI32 large_lod,
                              FxI32 aspect, FxI32 fmt, FxU32 even_odd, void *data,
                              int first_row, int last_row)
{
    a.dlpart(tmu, start, this_lod, large_lod, aspect, fmt, even_odd, data, first_row, last_row);
    tex_level(tmu, start, this_lod, large_lod, aspect, fmt, even_odd);
}

static void FX_CALL hk_gamma(FxU32 red, FxU32 green, FxU32 blue)
{
    if (!vo_layer_inner())
        vo_core_gamma(red, green, blue);
    vo_layer_enter();
    a.gamma(red, green, blue);
    vo_layer_leave();
}

static void FX_CALL hk_ramp(FxU32 entries, FxU32 *red, FxU32 *green, FxU32 *blue)
{
    if (!vo_layer_inner())
        vo_shot_game_table(entries, red, green, blue);
    vo_layer_enter();
    a.ramp(entries, red, green, blue);
    vo_layer_leave();
}

void vo_overlay_init(const char *ini, const char *real_dll_path)
{
    unsigned major, minor;

    if (!vo_core_config(ini))
        return;
    a.swap = (fn_swap)vo_real_proc("_grBufferSwap@4");
    a.select = (fn_select)vo_real_proc("_grSstSelect@4");
    a.winopen = (fn_winopen)vo_real_proc("_grSstWinOpen@28");
    a.winclose = (fn_ctx)vo_real_proc("_grSstWinClose@4");
    a.selectctx = (fn_ctx)vo_real_proc("_grSelectContext@4");
    a.shutdown = (fn_void)vo_real_proc("_grGlideShutdown@0");
    a.get = (fn_get)vo_real_proc("_grGet@12");
    a.string = (fn_string)vo_real_proc("_grGetString@4");
    a.procaddr = (fn_procaddr)vo_real_proc("_grGetProcAddress@4");
    a.gamma = (fn_gamma)vo_real_proc("_guGammaCorrectionRGB@12");
    a.ramp = (fn_ramp)vo_real_proc("_grLoadGammaTable@16");
    a.dlmip = (fn_dlmip)vo_real_proc("_grTexDownloadMipMap@16");
    a.dllevel = (fn_dllevel)vo_real_proc("_grTexDownloadMipMapLevel@32");
    a.memreq = (fn_memreq)vo_real_proc("_grTexTextureMemRequired@8");
    a.calc = (vo_fn_calc)vo_real_proc("_grTexCalcMemRequired@16");
    a.dlpart = (fn_dlpart)vo_real_proc("_grTexDownloadMipMapLevelPartial@40");

    if (a.swap == NULL || a.select == NULL || a.winopen == NULL || a.winclose == NULL ||
        a.selectctx == NULL || a.shutdown == NULL || a.get == NULL || a.string == NULL ||
        a.procaddr == NULL || a.dlmip == NULL || a.dllevel == NULL || a.memreq == NULL ||
        a.calc == NULL) {
        vo_log("overlay: the real glide3x.dll lacks a needed export; pass-through only");
        return;
    }
    if (!vo_core_renderer(ini))
        return;
    vo_core_version(real_dll_path, &major, &minor);

    if (vo_install("_grBufferSwap@4", (void *)hk_swap) &&
        vo_install("_grSstSelect@4", (void *)hk_select) &&
        vo_install("_grSstWinOpen@28", (void *)hk_winopen) &&
        vo_install("_grSstWinClose@4", (void *)hk_winclose) &&
        vo_install("_grSelectContext@4", (void *)hk_selectctx) &&
        vo_install("_grGetProcAddress@4", (void *)hk_procaddr) &&
        vo_install("_grGlideShutdown@0", (void *)hk_shutdown) &&
        vo_install("_grTexDownloadMipMap@16", (void *)hk_dlmip) &&
        vo_install("_grTexDownloadMipMapLevel@32", (void *)hk_dllevel) &&
        (a.dlpart == NULL ||
         vo_install("_grTexDownloadMipMapLevelPartial@40", (void *)hk_dlpart)) &&
        (a.gamma == NULL || vo_install("_guGammaCorrectionRGB@12", (void *)hk_gamma)) &&
        (a.ramp == NULL || vo_install("_grLoadGammaTable@16", (void *)hk_ramp)))
        vo_log("overlay: hooks installed");
    else
        vo_log("overlay: failed to install hooks");
}
