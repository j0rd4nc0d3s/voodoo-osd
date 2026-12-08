/* voodoo-osd - what to draw (src/scene.c) and the two ways of drawing it
 * (src/render_glide.c, src/render_lfb.c). */
#ifndef VO_DRAW_H
#define VO_DRAW_H

#include "vo.h"
#include <glide.h>

#define VO_LINE_CHARS 40

/* Upper bound of text rectangles per frame. With the shadow each one is drawn
 * twice, as two triangles: at most 4 * VO_MAX_RECTS = 6144 triangles per frame.
 * With the background there is no shadow: 2 * VO_MAX_RECTS + 2. */
#define VO_MAX_RECTS 1536

/* Screen pixels, origin top left, x1/y1 excluded. */
typedef struct {
    short x0, y0, x1, y1;
} vo_rect;

enum { VO_TOP_LEFT, VO_TOP_RIGHT, VO_BOTTOM_LEFT, VO_BOTTOM_RIGHT };

#define VO_BG_ALPHA 128         /* black background: half transparent */

/* How the user wants the text (from the INI). */
typedef struct {
    int size;                   /* percent of the 5x7 font; 0 = by resolution */
    int corner;                 /* VO_TOP_LEFT ... */
    int margin;                 /* pixels from the two screen edges */
    int background;
    FxU32 rgb;                  /* color of the values, 0xRRGGBB */
    FxU32 key_rgb;              /* color of the names */
} vo_style;

typedef struct {
    int n;
    vo_rect r[VO_MAX_RECTS];    /* lit parts of the text */
    vo_rect box;                /* background, only if 'background' */
    int background;             /* no background: the text gets a shadow */
    int nkey;                   /* the first nkey rectangles are names */
    FxU32 rgb, key_rgb;
} vo_scene;

/* Text size used on a screen 'h' pixels high when the INI says automatic: a whole
 * multiple of the font, so it stays crisp. */
int vo_auto_size(int h);

/* Rectangles of 'n' lines of text in a corner of a w x h screen, clipped to it.
 * Glyph pixels are merged into runs. Bit i of keys[line] marks character i as
 * part of a name rather than a value; keys may be NULL. */
void vo_scene_build(vo_scene *s, char lines[][VO_LINE_CHARS], const unsigned long *keys, int n,
                    const vo_style *st, int w, int h);

/* LFB backend: lock the back buffer and write the pixels. */
typedef FxBool (FX_CALL *vo_fn_lock)(GrLock_t, GrBuffer_t, GrLfbWriteMode_t,
                                     GrOriginLocation_t, FxBool, GrLfbInfo_t *);
typedef FxBool (FX_CALL *vo_fn_unlock)(GrLock_t, GrBuffer_t);

int vo_lfb_init(void);          /* 1 = the real DLL has what is needed */
int vo_lfb_draw(const vo_scene *s, FxU32 w, FxU32 h);  /* 0 = could not lock */

/* Glide backend: untextured triangles with iterated color. */
/* Bit pattern of (float)v for v < 2^24, without the FPU. */
FxU32 vo_f32(FxU32 v);

int vo_glide_init(void);        /* 1 = the real DLL has what is needed */
void vo_glide_draw(const vo_scene *s, FxU32 w, FxU32 h);

#endif
