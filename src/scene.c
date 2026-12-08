/* voodoo-osd - turns the text into rectangles, shared by both renderers. */
#include "vo_draw.h"

extern const unsigned char vo_font5x7[64][5];

int vo_auto_size(int h)
{
    int k = h / 360;            /* 480, 600 -> 1; 768, 1024 -> 2; 1200 -> 3 */

    return 100 * (k < 1 ? 1 : (k > 4 ? 4 : k));
}

static void add(vo_scene *s, int x0, int y0, int x1, int y1, int w, int h)
{
    vo_rect *r;

    if (x1 > w)
        x1 = w;
    if (y1 > h)
        y1 = h;
    if (x0 >= x1 || y0 >= y1 || s->n >= VO_MAX_RECTS)
        return;
    r = &s->r[s->n++];
    r->x0 = (short)x0;
    r->y0 = (short)y0;
    r->x1 = (short)x1;
    r->y1 = (short)y1;
}

/* The horizontal run of lit pixels that starts at column 'col' of a 5-bit row;
 * returns its end (== col when that pixel is dark or not the start of a run). */
static int run_end(unsigned bits, int col)
{
    int end = col;

    if (col > 0 && (bits & (1u << (col - 1))) != 0)
        return col;
    while (end < 5 && (bits & (1u << end)) != 0)
        end++;
    return end;
}

/* One glyph: horizontal runs, and equal runs of consecutive rows joined.
 * Glyph pixel (col,row) covers [col*pct/100, (col+1)*pct/100) screen pixels, so any
 * size >= 100% works (nearest neighbour) and spacing stays even. */
static void add_glyph(vo_scene *s, const unsigned char *gl, int first_col,
                      int x, int y, int pct, int w, int h)
{
    unsigned bits[8];
    int row, col;

    for (row = 0; row < 7; row++) {
        bits[row] = 0;
        for (col = 0; col < 5; col++)
            bits[row] |= (unsigned)((gl[col] >> row) & 1) << col;
    }
    bits[7] = 0;
    for (row = 0; row < 7; row++) {
        for (col = 0; col < 5; col++) {
            int end = run_end(bits[row], col);
            int last;

            if (end == col || (row > 0 && run_end(bits[row - 1], col) == end))
                continue;       /* nothing here, or already part of the row above */
            for (last = row + 1; last < 7 && run_end(bits[last], col) == end; last++)
                ;
            add(s, x + (first_col + col) * pct / 100, y + row * pct / 100,
                x + (first_col + end) * pct / 100, y + last * pct / 100, w, h);
        }
    }
}

/* const would reject the callers' char[][N] in C. */
/* cppcheck-suppress constParameter */
void vo_scene_build(vo_scene *s, char lines[][VO_LINE_CHARS], const unsigned long *keys, int n,
                    const vo_style *st, int w, int h)
{
    int pct = st->size != 0 ? st->size : vo_auto_size(h);
    int pad = st->background ? 2 * pct / 100 : 0;
    int shadow = st->background ? 0 : 1;
    int chars = 0, bw, bh, x, y, i, ci, pass;

    s->n = 0;
    s->background = st->background;
    s->rgb = st->rgb;
    s->key_rgb = st->key_rgb;
    s->nkey = 0;
    for (i = 0; i < n; i++) {
        for (ci = 0; ci < VO_LINE_CHARS && lines[i][ci] != '\0'; ci++)
            ;
        if (ci > chars)
            chars = ci;
    }
    if (chars == 0) {
        s->background = 0;
        return;
    }
    /* a character is 6 columns and a line 9 rows, minus the gap after the last one */
    bw = (chars * 6 - 1) * pct / 100 + 2 * pad + shadow;
    bh = ((n - 1) * 9 + 7) * pct / 100 + 2 * pad + shadow;
    x = (st->corner == VO_TOP_RIGHT || st->corner == VO_BOTTOM_RIGHT)
        ? w - st->margin - bw : st->margin;
    y = (st->corner == VO_BOTTOM_LEFT || st->corner == VO_BOTTOM_RIGHT)
        ? h - st->margin - bh : st->margin;
    if (x < 0)
        x = 0;
    if (y < 0)
        y = 0;
    s->box.x0 = (short)x;
    s->box.y0 = (short)y;
    s->box.x1 = (short)(x + bw < w ? x + bw : w);
    s->box.y1 = (short)(y + bh < h ? y + bh : h);
    x += pad;
    y += pad;
    for (pass = 0; pass < 2; pass++) {      /* the names first, then the values */
        for (i = 0; i < n; i++) {
            unsigned long names = keys != 0 ? keys[i] : 0;

            for (ci = 0; ci < VO_LINE_CHARS && lines[i][ci] != '\0'; ci++) {
                unsigned char ch = (unsigned char)lines[i][ci];
                int is_name = ci < 32 && ((names >> ci) & 1UL) != 0;

                if (is_name != (pass == 0))
                    continue;
                if (ch >= 'a' && ch <= 'z')
                    ch = (unsigned char)(ch - 'a' + 'A');
                if (ch < 0x20 || ch > 0x5F)
                    ch = '?';
                add_glyph(s, vo_font5x7[ch - 0x20], ci * 6, x, y + i * 9 * pct / 100,
                          pct, w, h);
            }
        }
        if (pass == 0)
            s->nkey = s->n;
    }
}
