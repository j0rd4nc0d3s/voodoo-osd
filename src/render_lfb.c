/* voodoo-osd - LFB renderer: writes RGB565 pixels into the locked back buffer.
 * Locking waits for the card, which disturbs the frame rate being measured. */
#include "vo_draw.h"

static vo_fn_lock p_lock;
static vo_fn_unlock p_unlock;

int vo_lfb_init(void)
{
    p_lock = (vo_fn_lock)vo_real_proc("_grLfbLock@24");
    p_unlock = (vo_fn_unlock)vo_real_proc("_grLfbUnlock@8");
    return p_lock != NULL && p_unlock != NULL;
}

typedef struct {
    char *base;
    FxU32 stride;
    int w, h;
    int flip;      /* origin is lower left */
} surface_t;

static void fill(const surface_t *s, const vo_rect *r, int off, unsigned short c)
{
    int x, y;

    for (y = r->y0 + off; y < r->y1 + off && y < s->h; y++) {
        int row = s->flip ? s->h - 1 - y : y;
        unsigned short *p = (unsigned short *)(s->base + (FxU32)row * s->stride);

        for (x = r->x0 + off; x < r->x1 + off && x < s->w; x++)
            p[x] = c;
    }
}

/* A write-only lock cannot blend: darken every other pixel instead. */
static void stipple(const surface_t *s, const vo_rect *r)
{
    int x, y;

    for (y = r->y0; y < r->y1 && y < s->h; y++) {
        int row = s->flip ? s->h - 1 - y : y;
        unsigned short *p = (unsigned short *)(s->base + (FxU32)row * s->stride);

        for (x = r->x0 + ((r->x0 + y) & 1); x < r->x1 && x < s->w; x += 2)
            p[x] = 0x0000;
    }
}

static unsigned short rgb565(FxU32 rgb)
{
    return (unsigned short)(((rgb >> 8) & 0xF800UL) | ((rgb >> 5) & 0x07E0UL) |
                            ((rgb >> 3) & 0x001FUL));
}

int vo_lfb_draw(const vo_scene *scene, FxU32 w, FxU32 h)
{
    GrLfbInfo_t info;
    surface_t s;

    info.size = sizeof info;
    if (!p_lock(GR_LFB_WRITE_ONLY | GR_LFB_IDLE, GR_BUFFER_BACKBUFFER,
                GR_LFBWRITEMODE_565, GR_ORIGIN_ANY, FXFALSE, &info))
        return 0;
    if (info.lfbPtr != NULL && info.writeMode == GR_LFBWRITEMODE_565) {
        unsigned short color = rgb565(scene->rgb), names = rgb565(scene->key_rgb);
        int i;

        s.base = (char *)info.lfbPtr;
        s.stride = info.strideInBytes;
        s.w = (int)w;
        s.h = (int)h;
        s.flip = info.origin == GR_ORIGIN_LOWER_LEFT;
        if (scene->background)
            stipple(&s, &scene->box);
        else
            for (i = 0; i < scene->n; i++)      /* shadow first, then the text */
                fill(&s, &scene->r[i], 1, 0x0000);
        for (i = 0; i < scene->n; i++)
            fill(&s, &scene->r[i], 0, i < scene->nkey ? names : color);
    }
    (void)p_unlock(GR_LFB_WRITE_ONLY, GR_BUFFER_BACKBUFFER); /* nothing to do if it fails */
    return 1;
}
