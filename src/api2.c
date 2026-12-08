/* voodoo-osd - Glide 2.x layer. Hooks a handful of exports:
 *   grBufferSwap          count frames, draw the text into the back buffer
 *   grSstQueryHardware    remember board type, RAM and SLI flag reported to the game
 *   grSstSelect           the board in use: the overlay follows it
 *   grSstWinOpen/Close    window state and screen size
 *   grGlideShutdown       forget every window
 *   grGammaCorrectionValue the gamma screenshots must apply
 *   grTexDownload*        track the texture memory written per TMU
 * If a needed function is missing or the INI disables it, nothing is hooked. */
#include "vo_core.h"

typedef void   (FX_CALL *fn_swap)(int);
typedef FxBool (FX_CALL *fn_query)(GrHwConfiguration *);
typedef void   (FX_CALL *fn_select)(int);
typedef FxBool (FX_CALL *fn_winopen)(FxU32, GrScreenResolution_t, GrScreenRefresh_t,
                                     GrColorFormat_t, GrOriginLocation_t, int, int);
typedef void   (FX_CALL *fn_void)(void);
typedef void   (FX_CALL *fn_dlmip)(GrChipID_t, FxU32, FxU32, GrTexInfo *);
typedef void   (FX_CALL *fn_dllevel)(GrChipID_t, FxU32, GrLOD_t, GrLOD_t,
                                     GrAspectRatio_t, GrTextureFormat_t, FxU32, void *);
typedef FxU32  (FX_CALL *fn_memreq)(FxU32, GrTexInfo *);
typedef void   (FX_CALL *fn_dlpart)(GrChipID_t, FxU32, GrLOD_t, GrLOD_t, GrAspectRatio_t,
                                    GrTextureFormat_t, FxU32, void *, int, int);
typedef FxU32  (FX_CALL *fn_dim)(void);
/* a float argument, passed on as its bits: no FPU here */
typedef void   (FX_CALL *fn_gamma)(FxU32);

static struct {
    fn_swap swap;
    fn_query query;
    fn_select select;
    fn_winopen winopen;
    fn_void winclose, shutdown;
    fn_dlmip dlmip;
    fn_dllevel dllevel;
    fn_memreq memreq;
    fn_dlpart dlpart;          /* NULL = the DLL has none */
    vo_fn_calc calc;
    fn_dim width;
    fn_dim height;
    fn_gamma gamma;            /* NULL = the DLL has none */

    int uma_driver;            /* a Banshee-or-later DLL (2.6x) */
    unsigned minor;            /* of the real DLL version; 0 = unknown */
    unsigned pci;              /* VO_PCI_*, read when first needed */
    int pci_read;
    GrHwConfiguration hw;
    int have_hw;
    int board;
} a;

void vo_api_size(FxU32 *w, FxU32 *h)
{
    *w = a.width();
    *h = a.height();
}

static unsigned pci_bits(void)
{
    if (!a.pci_read) {
        a.pci_read = 1;
        a.pci = vo_pci_scan();
        vo_log_n("overlay: PCI device bits ", a.pci);
    }
    return a.pci;
}

/* What grSstQueryHardware says about board 'b'. The Banshee/Voodoo3 runtime
 * presents itself as a first generation Voodoo with made-up memory sizes, so
 * for those drivers the model comes from the PCI bus and no size is shown. */
static void describe(int b, vo_card *c)
{
    unsigned char *p = (unsigned char *)c;
    unsigned i;
    const GrVoodooConfig_t *v;
    int t;

    for (i = 0; i < sizeof *c; i++)
        p[i] = 0;
    c->board = b;
    if (!a.have_hw || b < 0 || b >= a.hw.num_sst || b >= MAX_NUM_SST)
        return;
    c->boards = a.hw.num_sst;
    if (a.uma_driver) {
        c->kind = vo_card_kind_from_pci(pci_bits());
        return;
    }
    switch (a.hw.SSTs[b].type) {
    case GR_SSTTYPE_VOODOO:
    case GR_SSTTYPE_Voodoo2:
        v = &a.hw.SSTs[b].sstBoard.VoodooConfig;
        c->kind = a.hw.SSTs[b].type == GR_SSTTYPE_Voodoo2 ||
                  vo_card_is_voodoo2(pci_bits(), a.minor) ? VO_CARD_VOODOO2 : VO_CARD_VOODOO;
        c->sli = v->sliDetect != 0;
        c->fb_mb = v->fbRam;
        for (t = 0; t < v->nTexelfx && t < GLIDE_NUM_TMU; t++)
            c->tex_mb += v->tmuConfig[t].tmuRam;
        c->tmus = t;
        break;
    case GR_SSTTYPE_SST96:
        c->kind = VO_CARD_RUSH;
        c->fb_mb = a.hw.SSTs[b].sstBoard.SST96Config.fbRam;
        c->tex_mb = a.hw.SSTs[b].sstBoard.SST96Config.tmuConfig.tmuRam;
        break;
    case GR_SSTTYPE_AT3D:
        c->kind = VO_CARD_AT3D;
        break;
    default:
        break;
    }
}

static void keep_hw(const GrHwConfiguration *hw)
{
    const unsigned char *src = (const unsigned char *)hw;
    unsigned char *dst = (unsigned char *)&a.hw;
    unsigned i;

    for (i = 0; i < sizeof a.hw; i++)
        dst[i] = src[i];
    if (!a.have_hw)
        vo_log_n("overlay: boards reported by Glide: ", (unsigned long)a.hw.num_sst);
    a.have_hw = 1;
}

static void FX_CALL hk_swap(int interval)
{
    if (!vo_layer_inner())
        vo_core_swap(interval);
    vo_layer_enter();
    a.swap(interval);
    vo_layer_leave();
}

static FxBool FX_CALL hk_query(GrHwConfiguration *hw)
{
    FxBool r;

    vo_layer_enter();
    r = a.query(hw);
    vo_layer_leave();
    if (r && hw != NULL)
        keep_hw(hw);
    return r;
}

static void FX_CALL hk_select(int which)
{
    vo_layer_enter();
    a.select(which);
    vo_layer_leave();
    a.board = which;
    vo_core_select(which);
}

static FxBool FX_CALL hk_winopen(FxU32 hwnd, GrScreenResolution_t res,
                                 GrScreenRefresh_t refresh, GrColorFormat_t cf,
                                 GrOriginLocation_t origin, int ncol, int naux)
{
    int inner = vo_layer_inner();
    FxBool r;

    vo_layer_enter();
    r = a.winopen(hwnd, res, refresh, cf, origin, ncol, naux);
    vo_layer_leave();
    if (r && !inner) {
        vo_card c;
        FxU32 w, h;

        if (!a.have_hw) {       /* the game never asked: ask now */
            static GrHwConfiguration hw;

            if (a.query(&hw))
                keep_hw(&hw);
        }
        describe(a.board, &c);
        vo_core_select(a.board);
        vo_core_card(a.board, &c);
        vo_api_size(&w, &h);
        vo_core_open(w, h, (ncol > 0 ? ncol : 0) + (naux > 0 ? naux : 0), 2,
                     (int)refresh, !vo_aa_forced());
    }
    return r;
}

static void FX_CALL hk_winclose(void)
{
    if (!vo_layer_inner())
        vo_core_close();
    vo_layer_enter();
    a.winclose();
    vo_layer_leave();
}

static void FX_CALL hk_shutdown(void)
{
    if (!vo_layer_inner()) {
        vo_core_reset();
        a.board = 0;
    }
    vo_layer_enter();
    a.shutdown();
    vo_layer_leave();
}

static void FX_CALL hk_dlmip(GrChipID_t tmu, FxU32 start, FxU32 even_odd, GrTexInfo *info)
{
    a.dlmip(tmu, start, even_odd, info);
    if (info != NULL)
        vo_core_tex((int)tmu, start, start + a.memreq(even_odd, info));
}

static void tex_level(GrChipID_t tmu, FxU32 start, GrLOD_t this_lod, GrLOD_t large_lod,
                      GrAspectRatio_t aspect, GrTextureFormat_t fmt, FxU32 even_odd)
{
    unsigned long from, to;

    if (vo_tex_level(a.calc, this_lod, large_lod, aspect, fmt, even_odd, start, &from, &to))
        vo_core_tex((int)tmu, from, to);
}

static void FX_CALL hk_dllevel(GrChipID_t tmu, FxU32 start, GrLOD_t this_lod,
                               GrLOD_t large_lod, GrAspectRatio_t aspect,
                               GrTextureFormat_t fmt, FxU32 even_odd, void *data)
{
    a.dllevel(tmu, start, this_lod, large_lod, aspect, fmt, even_odd, data);
    tex_level(tmu, start, this_lod, large_lod, aspect, fmt, even_odd);
}

/* Some rows of a level: the whole level is the game's by now. */
static void FX_CALL hk_dlpart(GrChipID_t tmu, FxU32 start, GrLOD_t this_lod,
                              GrLOD_t large_lod, GrAspectRatio_t aspect,
                              GrTextureFormat_t fmt, FxU32 even_odd, void *data,
                              int first_row, int last_row)
{
    a.dlpart(tmu, start, this_lod, large_lod, aspect, fmt, even_odd, data, first_row, last_row);
    tex_level(tmu, start, this_lod, large_lod, aspect, fmt, even_odd);
}

static void FX_CALL hk_gamma(FxU32 value)
{
    if (!vo_layer_inner())
        vo_core_gamma(value, value, value);
    vo_layer_enter();
    a.gamma(value);
    vo_layer_leave();
}

void vo_overlay_init(const char *ini, const char *real_dll_path)
{
    unsigned major, minor;

    if (!vo_core_config(ini))
        return;
    a.swap = (fn_swap)vo_real_proc("_grBufferSwap@4");
    a.query = (fn_query)vo_real_proc("_grSstQueryHardware@4");
    a.select = (fn_select)vo_real_proc("_grSstSelect@4");
    a.winopen = (fn_winopen)vo_real_proc("_grSstWinOpen@28");
    a.winclose = (fn_void)vo_real_proc("_grSstWinClose@0");
    a.shutdown = (fn_void)vo_real_proc("_grGlideShutdown@0");
    a.dlmip = (fn_dlmip)vo_real_proc("_grTexDownloadMipMap@16");
    a.dllevel = (fn_dllevel)vo_real_proc("_grTexDownloadMipMapLevel@32");
    a.memreq = (fn_memreq)vo_real_proc("_grTexTextureMemRequired@8");
    a.calc = (vo_fn_calc)vo_real_proc("_grTexCalcMemRequired@16");
    a.dlpart = (fn_dlpart)vo_real_proc("_grTexDownloadMipMapLevelPartial@40");
    a.width = (fn_dim)vo_real_proc("_grSstScreenWidth@0");
    a.height = (fn_dim)vo_real_proc("_grSstScreenHeight@0");
    a.gamma = (fn_gamma)vo_real_proc("_grGammaCorrectionValue@4");

    if (a.swap == NULL || a.winopen == NULL || a.winclose == NULL ||
        a.shutdown == NULL || a.query == NULL || a.select == NULL ||
        a.dlmip == NULL || a.dllevel == NULL || a.memreq == NULL ||
        a.calc == NULL || a.width == NULL || a.height == NULL) {
        vo_log("overlay: the real glide2x.dll lacks a needed export; pass-through only");
        return;
    }
    if (!vo_core_renderer(ini))
        return;
    vo_core_version(real_dll_path, &major, &minor);
    a.uma_driver = major == 2 && minor >= 60 && minor < 70;
    a.minor = minor;

    if (vo_install("_grBufferSwap@4", (void *)hk_swap) &&
        vo_install("_grSstQueryHardware@4", (void *)hk_query) &&
        vo_install("_grSstSelect@4", (void *)hk_select) &&
        vo_install("_grSstWinOpen@28", (void *)hk_winopen) &&
        vo_install("_grSstWinClose@0", (void *)hk_winclose) &&
        vo_install("_grGlideShutdown@0", (void *)hk_shutdown) &&
        vo_install("_grTexDownloadMipMap@16", (void *)hk_dlmip) &&
        vo_install("_grTexDownloadMipMapLevel@32", (void *)hk_dllevel) &&
        (a.dlpart == NULL ||
         vo_install("_grTexDownloadMipMapLevelPartial@40", (void *)hk_dlpart)) &&
        (a.gamma == NULL || vo_install("_grGammaCorrectionValue@4", (void *)hk_gamma)))
        vo_log("overlay: hooks installed");
    else
        vo_log("overlay: failed to install hooks");
}
