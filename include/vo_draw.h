/* voodoo-osd - what to draw (src/scene.c) and the two ways of drawing it
 * (src/render_glide.c, src/render_lfb.c). */
#ifndef VO_DRAW_H
#define VO_DRAW_H

#include "vo.h"
#include <glide.h>

#define VO_LINE_CHARS 40

/* Upper bound of text rectangles per frame. With the shadow each one is drawn
 * twice, as two triangles: at most 4 * VO_MAX_RECTS = 4096 triangles per frame. */
#define VO_MAX_RECTS 1024

/* Screen pixels, origin top left, x1/y1 excluded. */
typedef struct {
    short x0, y0, x1, y1;
} vo_rect;

typedef struct {
    int n;
    vo_rect r[VO_MAX_RECTS];    /* lit parts of the text */
} vo_scene;

/* Rectangles of 'n' lines of text at (x, y), 'pct' percent of the 5x7 font,
 * clipped to w x h. Glyph pixels are merged into runs. */
void vo_scene_build(vo_scene *s, char lines[][VO_LINE_CHARS], int n,
                    int x, int y, int pct, int w, int h);

/* LFB backend: lock the back buffer and write the pixels. */
typedef FxBool (FX_CALL *vo_fn_lock)(GrLock_t, GrBuffer_t, GrLfbWriteMode_t,
                                     GrOriginLocation_t, FxBool, GrLfbInfo_t *);
typedef FxBool (FX_CALL *vo_fn_unlock)(GrLock_t, GrBuffer_t);

int vo_lfb_init(void);          /* 1 = the real DLL has what is needed */
int vo_lfb_draw(const vo_scene *s, FxU32 w, FxU32 h);  /* 0 = could not lock */

/* Glide backend: untextured triangles with iterated color. */
int vo_glide_init(void);        /* 1 = the real DLL has what is needed */
void vo_glide_draw(const vo_scene *s, FxU32 w, FxU32 h);

#endif
