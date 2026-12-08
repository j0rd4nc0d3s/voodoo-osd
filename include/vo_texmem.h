/* voodoo-osd - which parts of a TMU's memory the game has written
 * (src/texmem.c). Fixed size, no allocation. */
#ifndef VO_TEXMEM_H
#define VO_TEXMEM_H

#include "vo.h"
#include <glide.h>

#define VO_TEX_RANGES 128

typedef struct {
    int n;                      /* ranges in use, sorted and apart */
    unsigned long from[VO_TEX_RANGES], to[VO_TEX_RANGES];       /* 'to' excluded */
} vo_texmem;

void vo_tex_reset(vo_texmem *t);
void vo_tex_add(vo_texmem *t, unsigned long from, unsigned long to);
unsigned long vo_tex_used(const vo_texmem *t);

/* grTexCalcMemRequired of the real DLL (the same shape in Glide 2 and 3). */
typedef FxU32 (FX_CALL *vo_fn_calc)(FxI32, FxI32, FxI32, FxI32);

/* Where one mipmap level lands when it is downloaded on its own: past the
 * larger levels of the same mipmap. 0 = this call writes nothing (the level is
 * not in the even/odd mask). */
int vo_tex_level(vo_fn_calc calc, FxI32 this_lod, FxI32 large_lod, FxI32 aspect, FxI32 format,
                 FxU32 even_odd, unsigned long start, unsigned long *from, unsigned long *to);

#endif
