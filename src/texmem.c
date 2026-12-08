/* voodoo-osd - texture memory in use: the union of the address ranges the game
 * has downloaded to. Glide has no "free", so it only grows while a window is
 * open. If there are ever more separate ranges than fit, the two closest are
 * joined, which counts the gap between them as used. */
#include "vo_texmem.h"

#define MAX_LEVELS 12           /* 2048 down to 1 */

void vo_tex_reset(vo_texmem *t)
{
    t->n = 0;
}

static void remove_range(vo_texmem *t, int i)
{
    for (; i + 1 < t->n; i++) {
        t->from[i] = t->from[i + 1];
        t->to[i] = t->to[i + 1];
    }
    t->n--;
}

static void join_closest(vo_texmem *t)
{
    int i, best = 0;

    for (i = 1; i + 1 < t->n; i++)
        if (t->from[i + 1] - t->to[i] < t->from[best + 1] - t->to[best])
            best = i;
    t->to[best] = t->to[best + 1];
    remove_range(t, best + 1);
}

void vo_tex_add(vo_texmem *t, unsigned long from, unsigned long to)
{
    int i, j;

    if (to <= from)
        return;
    /* swallow every range that overlaps or touches the new one */
    for (i = 0; i < t->n && t->to[i] < from; i++)
        ;
    while (i < t->n && t->from[i] <= to) {
        if (t->from[i] < from)
            from = t->from[i];
        if (t->to[i] > to)
            to = t->to[i];
        remove_range(t, i);
    }
    if (t->n == VO_TEX_RANGES) {
        join_closest(t);
        vo_tex_add(t, from, to);    /* the join may now touch the new range */
        return;
    }
    for (j = t->n; j > i; j--) {
        t->from[j] = t->from[j - 1];
        t->to[j] = t->to[j - 1];
    }
    t->from[i] = from;
    t->to[i] = to;
    t->n++;
}

unsigned long vo_tex_used(const vo_texmem *t)
{
    unsigned long used = 0;
    int i;

    for (i = 0; i < t->n; i++)
        used += t->to[i] - t->from[i];
    return used;
}

/* Even and odd levels may live in different TMUs. */
static int in_mask(FxI32 lod, FxU32 even_odd)
{
    return (even_odd & ((lod & 1) != 0 ? GR_MIPMAPLEVELMASK_ODD : GR_MIPMAPLEVELMASK_EVEN)) != 0;
}

int vo_tex_level(vo_fn_calc calc, FxI32 this_lod, FxI32 large_lod, FxI32 aspect, FxI32 format,
                 FxU32 even_odd, unsigned long start, unsigned long *from, unsigned long *to)
{
    /* Glide 2 numbers the smaller levels higher, Glide 3 lower */
    FxI32 step = this_lod > large_lod ? 1 : -1;
    FxI32 apart = (this_lod - large_lod) * step;
    FxI32 lod;

    if (apart > MAX_LEVELS || !in_mask(this_lod, even_odd))
        return 0;
    for (lod = large_lod; lod != this_lod; lod += step)
        if (in_mask(lod, even_odd))
            start += calc(lod, lod, aspect, format);
    *from = start;
    *to = start + calc(this_lod, this_lod, aspect, format);
    return 1;
}
