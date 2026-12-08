/* voodoo-osd - Glide renderer: every rectangle is two untextured triangles with
 * iterated color. No texture memory and no LFB lock.
 *
 * The whole Glide state is saved before and restored after, so only what these
 * triangles need is set here. That includes the origin: we draw with an upper
 * left one and grGlideSetState brings back whatever the game had.
 *
 * Glide 3 has no fixed vertex: its vertex layout is saved and restored too.
 *
 * The vertices want floats. They are built with integer code (vo_f32), so this DLL
 * has no x87 instructions: the game's FPU control word and stack are not ours
 * to touch. */
#include "vo_draw.h"

#ifdef VO_GLIDE3
#include <g3ext.h>
typedef void (FX_CALL *fn_state_get)(void *);
typedef void (FX_CALL *fn_state_set)(const void *);
typedef FxU32 (FX_CALL *fn_get)(FxU32, FxU32, FxI32 *);
typedef void (FX_CALL *fn_layout)(FxU32, FxI32, FxU32);
#else
typedef void (FX_CALL *fn_state_get)(GrState *);
typedef void (FX_CALL *fn_state_set)(const GrState *);
#endif
typedef void (FX_CALL *fn_tri)(const void *, const void *, const void *);
typedef void (FX_CALL *fn_combine)(GrCombineFunction_t, GrCombineFactor_t,
                                   GrCombineLocal_t, GrCombineOther_t, FxBool);
typedef void (FX_CALL *fn_blend)(GrAlphaBlendFnc_t, GrAlphaBlendFnc_t,
                                 GrAlphaBlendFnc_t, GrAlphaBlendFnc_t);
typedef void (FX_CALL *fn_int)(FxI32);
typedef void (FX_CALL *fn_int2)(FxI32, FxI32);
typedef void (FX_CALL *fn_clip)(FxU32, FxU32, FxU32, FxU32);

static struct {
    fn_state_get get;
    fn_state_set set;
    fn_tri tri;
    fn_combine color_combine, alpha_combine;
    fn_blend blend;
    fn_int2 color_mask;
    fn_int depth_mode, depth_mask, alpha_test, fog, chroma, render_buffer, cull,
           it_lighting, origin;
    fn_clip clip;
#ifdef VO_GLIDE3
    fn_state_get layout_get;
    fn_state_set layout_set;
    fn_layout layout;
    fn_int coords, disable;
    fn_get glide_get;
#endif
} p;

#ifdef VO_GLIDE3
/* The DLL says how large its state and vertex layout are; nothing is drawn if
 * they do not fit here. */
static FxU32 saved_state[4096];
static FxU32 saved_layout[256];
static int sizes_ok;            /* 0 = not asked yet, 1 = fit, -1 = too large */

typedef struct {
    FxU32 x, y, r, g, b, a;
} vtx_t;
#else
/* The header says GrState is 312 bytes, but the DLL decides how much it writes
 * (later boards have more state), so leave plenty of room. */
static union {
    GrState state;
    FxU32 room[1024];
} saved;

/* GrVertex with the floats as raw IEEE 754 bit patterns. */
typedef struct {
    FxU32 x, y, z, r, g, b, ooz, a, oow;
    FxU32 tmu[GLIDE_NUM_TMU * 3];
} vtx_t;

typedef char vtx_matches_grvertex[sizeof(vtx_t) == sizeof(GrVertex) ? 1 : -1];
#endif

/* IEEE 754 single precision of an integer below 2^24 (exact), 0 otherwise.
 * It runs several times per rectangle: the top bit is found in five steps. */
FxU32 vo_f32(FxU32 v)
{
    FxU32 t = v;
    int e = 0;

    if (v == 0 || v >= 0x1000000UL)
        return 0;
    if (t >= 0x10000UL) { t >>= 16; e += 16; }
    if (t >= 0x100UL) { t >>= 8; e += 8; }
    if (t >= 0x10UL) { t >>= 4; e += 4; }
    if (t >= 0x4UL) { t >>= 2; e += 2; }
    if (t >= 0x2UL) e += 1;
    return ((FxU32)(e + 127) << 23) | ((v << (23 - e)) & 0x7FFFFFUL);
}

#define PROC(field, type, name) \
    do { p.field = (type)vo_real_proc(name); ok = ok && p.field != NULL; } while (0)

int vo_glide_init(void)
{
    int ok = 1;

    PROC(get, fn_state_get, "_grGlideGetState@4");
    PROC(set, fn_state_set, "_grGlideSetState@4");
    PROC(tri, fn_tri, "_grDrawTriangle@12");
    PROC(color_combine, fn_combine, "_grColorCombine@20");
    PROC(alpha_combine, fn_combine, "_grAlphaCombine@20");
    PROC(blend, fn_blend, "_grAlphaBlendFunction@16");
    PROC(color_mask, fn_int2, "_grColorMask@8");
    PROC(depth_mode, fn_int, "_grDepthBufferMode@4");
    PROC(depth_mask, fn_int, "_grDepthMask@4");
    PROC(alpha_test, fn_int, "_grAlphaTestFunction@4");
    PROC(fog, fn_int, "_grFogMode@4");
    PROC(chroma, fn_int, "_grChromakeyMode@4");
    PROC(render_buffer, fn_int, "_grRenderBuffer@4");
    PROC(cull, fn_int, "_grCullMode@4");
    PROC(it_lighting, fn_int, "_grAlphaControlsITRGBLighting@4");
    PROC(origin, fn_int, "_grSstOrigin@4");
    PROC(clip, fn_clip, "_grClipWindow@16");
#ifdef VO_GLIDE3
    PROC(layout_get, fn_state_get, "_grGlideGetVertexLayout@4");
    PROC(layout_set, fn_state_set, "_grGlideSetVertexLayout@4");
    PROC(layout, fn_layout, "_grVertexLayout@12");
    PROC(coords, fn_int, "_grCoordinateSpace@4");
    PROC(disable, fn_int, "_grDisable@4");
    PROC(glide_get, fn_get, "_grGet@12");
    sizes_ok = 0;
#endif
    return ok;
}

#ifdef VO_GLIDE3
static int fits(FxU32 pname, unsigned room)
{
    FxI32 n = 0;

    return p.glide_get(pname, sizeof n, &n) == sizeof n && n > 0 && (unsigned)n <= room;
}

/* Our vertex: window coordinates and float color; everything else off. */
static void setup_layout(void)
{
    static const FxU32 off[] = {
        GR_PARAM_Z, GR_PARAM_W, GR_PARAM_Q, GR_PARAM_FOG_EXT, GR_PARAM_PARGB,
        GR_PARAM_ST0, GR_PARAM_ST1, GR_PARAM_ST2, GR_PARAM_Q0, GR_PARAM_Q1, GR_PARAM_Q2
    };
    unsigned i;

    p.coords(GR_WINDOW_COORDS);
    for (i = 0; i < sizeof off / sizeof off[0]; i++)
        p.layout(off[i], 0, GR_PARAM_DISABLE);
    p.layout(GR_PARAM_XY, 0, GR_PARAM_ENABLE);
    p.layout(GR_PARAM_RGB, 2 * sizeof(FxU32), GR_PARAM_ENABLE);
    p.layout(GR_PARAM_A, 5 * sizeof(FxU32), GR_PARAM_ENABLE);
    p.disable(GR_STENCIL_MODE_EXT);      /* Voodoo4/5: ignored elsewhere */
}
#endif

static void setup(FxU32 w, FxU32 h)
{
    p.origin(GR_ORIGIN_UPPER_LEFT);
    p.render_buffer(GR_BUFFER_BACKBUFFER);
    p.clip(0, 0, w, h);
    p.cull(GR_CULL_DISABLE);
    p.color_combine(GR_COMBINE_FUNCTION_LOCAL, GR_COMBINE_FACTOR_NONE,
                    GR_COMBINE_LOCAL_ITERATED, GR_COMBINE_OTHER_NONE, FXFALSE);
    p.alpha_combine(GR_COMBINE_FUNCTION_LOCAL, GR_COMBINE_FACTOR_NONE,
                    GR_COMBINE_LOCAL_ITERATED, GR_COMBINE_OTHER_NONE, FXFALSE);
    p.it_lighting(FXFALSE);
    p.blend(GR_BLEND_SRC_ALPHA, GR_BLEND_ONE_MINUS_SRC_ALPHA, GR_BLEND_ONE, GR_BLEND_ZERO);
    p.color_mask(FXTRUE, FXFALSE);
    p.depth_mode(GR_DEPTHBUFFER_DISABLE);
    p.depth_mask(FXFALSE);
    p.alpha_test(GR_CMP_ALWAYS);
    p.fog(GR_FOG_DISABLE);
    p.chroma(GR_CHROMAKEY_DISABLE);
}

/* The four corners of the rectangle being drawn. Static: the fields that never
 * change stay zero and nothing is built per frame. */
static vtx_t quad[4];

/* Color of the rectangles that follow (converted once, not per vertex). */
static void set_color(FxU32 rgb, FxU32 alpha)
{
    FxU32 r = vo_f32((rgb >> 16) & 0xFF), g = vo_f32((rgb >> 8) & 0xFF);
    FxU32 b = vo_f32(rgb & 0xFF), a = vo_f32(alpha);
    int i;

    for (i = 0; i < 4; i++) {
        quad[i].r = r;
        quad[i].g = g;
        quad[i].b = b;
        quad[i].a = a;
#ifndef VO_GLIDE3
        quad[i].oow = vo_f32(1);
#endif
    }
}

static void rect(int x0, int y0, int x1, int y1)
{
    quad[0].x = quad[3].x = vo_f32((FxU32)x0);
    quad[1].x = quad[2].x = vo_f32((FxU32)x1);
    quad[0].y = quad[1].y = vo_f32((FxU32)y0);
    quad[2].y = quad[3].y = vo_f32((FxU32)y1);
    p.tri(&quad[0], &quad[1], &quad[2]);
    p.tri(&quad[0], &quad[2], &quad[3]);
}

/* Rectangles from..to-1 in one color. */
static void text(const vo_scene *s, int from, int to, int off, int w, int h, FxU32 rgb)
{
    int i;

    set_color(rgb, 255);
    for (i = from; i < to; i++) {
        int x1 = s->r[i].x1 + off, y1 = s->r[i].y1 + off;

        rect(s->r[i].x0 + off, s->r[i].y0 + off, x1 < w ? x1 : w, y1 < h ? y1 : h);
    }
}

void vo_glide_draw(const vo_scene *s, FxU32 w, FxU32 h)
{
    if (s->n == 0)
        return;
#ifdef VO_GLIDE3
    if (sizes_ok == 0) {
        sizes_ok = fits(GR_GLIDE_STATE_SIZE, sizeof saved_state) &&
                   fits(GR_GLIDE_VERTEXLAYOUT_SIZE, sizeof saved_layout) ? 1 : -1;
        if (sizes_ok < 0)
            vo_log("overlay: cannot save the Glide state, the Glide renderer draws nothing");
    }
    if (sizes_ok < 0)
        return;
    p.get(saved_state);
    p.layout_get(saved_layout);
    setup_layout();
#else
    p.get(&saved.state);
#endif
    setup(w, h);
    if (s->background) {
        set_color(0x000000UL, VO_BG_ALPHA);
        rect(s->box.x0, s->box.y0, s->box.x1, s->box.y1);
    } else {
        text(s, 0, s->n, 1, (int)w, (int)h, 0x000000UL); /* shadow first */
    }
    text(s, 0, s->nkey, 0, (int)w, (int)h, s->key_rgb);
    text(s, s->nkey, s->n, 0, (int)w, (int)h, s->rgb);
#ifdef VO_GLIDE3
    p.layout_set(saved_layout);
    p.set(saved_state);
#else
    p.set(&saved.state);
#endif
}
