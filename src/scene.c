/* voodoo-osd - turns the text into rectangles, shared by both renderers. */
#include "vo_draw.h"

extern const unsigned char vo_font5x7[64][5];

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
void vo_scene_build(vo_scene *s, char lines[][VO_LINE_CHARS], int n,
                    int x, int y, int pct, int w, int h)
{
    int i, ci;

    s->n = 0;
    for (i = 0; i < n; i++) {
        for (ci = 0; ci < VO_LINE_CHARS && lines[i][ci] != '\0'; ci++) {
            unsigned char ch = (unsigned char)lines[i][ci];

            if (ch >= 'a' && ch <= 'z')
                ch = (unsigned char)(ch - 'a' + 'A');
            if (ch < 0x20 || ch > 0x5F)
                ch = '?';
            add_glyph(s, vo_font5x7[ch - 0x20], ci * 6, x, y + i * 9 * pct / 100,
                      pct, w, h);
        }
    }
}
