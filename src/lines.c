/* voodoo-osd - the text of the overlay: which lines there are and how each one
 * is written (see include/vo_lines.h). */
#include "vo.h"
#include "vo_lines.h"

typedef struct {
    char (*line)[VO_LINES_CHARS];
    unsigned long *keys;
    int max, nlines;
} lines_t;

static unsigned long bytes_to_tenths_mb(unsigned long b)
{
    return (b / 1024UL * 10UL + 512UL) / 1024UL; /* rounded, no overflow for < 400 MB */
}

/* ---- statistics text ---- */

/* The bits of 'len' characters (below 32) starting at 'from'. */
static unsigned long name_bits(unsigned from, unsigned len)
{
    return from + len < 32U ? ((1UL << len) - 1UL) << from : 0;
}

static void add_line(lines_t *v, const char *s, unsigned long names)
{
    if (v->nlines < v->max) {
        v->keys[v->nlines] = names;
        vo_strlcpy(v->line[v->nlines++], VO_LINES_CHARS, s);
    }
}

/* "LABEL  value": the label in a column of 7, the value right aligned in 6, so
 * the numbers line up. Spaces cost nothing to draw. */
static void add_pair(lines_t *v, const char *label, const char *value, const char *unit)
{
    char t[VO_LINES_CHARS];
    unsigned n;

    vo_strlcpy(t, sizeof t, label);
    for (n = vo_strlen(t); n < 7; n++)
        vo_strlcat(t, sizeof t, " ");
    for (n = vo_strlen(value); n < 6; n++)
        vo_strlcat(t, sizeof t, " ");
    vo_strlcat(t, sizeof t, value);
    vo_strlcat(t, sizeof t, unit);
    add_line(v, t, name_bits(0, vo_strlen(label)));
}

static void add_value(lines_t *v, const char *label, unsigned long value, int decimals,
                      const char *unit)
{
    char num[16];

    num[0] = '\0';
    vo_cat_dec(num, sizeof num, value, decimals);
    add_pair(v, label, num, unit);
}

void vo_lines_mode(char *d, unsigned size, unsigned long w, unsigned long h, int refresh_hz)
{
    vo_cat_dec(d, size, w, 0);
    vo_strlcat(d, size, "X");
    vo_cat_dec(d, size, h, 0);
    if (refresh_hz > 0) {
        vo_strlcat(d, size, " ");
        vo_cat_dec(d, size, (unsigned long)refresh_hz, 0);
        vo_strlcat(d, size, "HZ");
    }
}

int vo_lines_build(char line[][VO_LINES_CHARS], unsigned long *keys, int max,
                   const vo_lines_in *in)
{
    lines_t out;
    lines_t *v = &out;
    const vo_card *c = &in->card;
    char t[VO_LINES_CHARS];

    out.line = line;
    out.keys = keys;
    out.max = max;
    out.nlines = 0;
    if (in->status[0] != '\0')
        add_line(v, in->status, name_bits(0, vo_strlen(in->status)));
    if (!in->visible)          /* hidden: only the recording indicator */
        return out.nlines;
    if (in->show_fps)
        add_value(v, "FPS", in->fps10, 1, "");
    if (in->show_frame)
        add_value(v, "FRAME", in->frame100, 2, " MS");
    if (in->show_stats && in->hires) {     /* "--" until the skipped time is over */
        if (in->have_session) {
            add_value(v, "1% LOW", in->low1_10, 1, "");
            add_value(v, "0.1%", in->low01_10, 1, "");
        } else {
            add_pair(v, "1% LOW", "--", "");
            add_pair(v, "0.1%", "--", "");
        }
    }
    if (in->show_res && in->width != 0 && in->height != 0) {
        t[0] = '\0';
        vo_lines_mode(t, sizeof t, in->width, in->height, in->refresh_hz);
        add_line(v, t, 0);
    }
    if (in->show_mem) {
        int fb = c->fb_mb, tex = c->tex_mb, i;
        unsigned long names = name_bits(0, 3);
        /* in SLI each board renders alternate scan lines: half of the buffers each */
        unsigned long fb_used = c->sli ? (in->fb_used + 1UL) / 2UL : in->fb_used;

        vo_strlcpy(t, sizeof t, "MEM ");
        if (tex > 0 && c->tmus > 1 && c->tmus <= VO_LINES_TMUS) {   /* used/total of each TMU */
            for (i = 0; i < c->tmus; i++) {
                if (i != 0)
                    vo_strlcat(t, sizeof t, " ");
                vo_cat_dec(t, sizeof t, bytes_to_tenths_mb(in->tex_used[i]), 1);
                vo_strlcat(t, sizeof t, "/");
                vo_cat_dec(t, sizeof t, (unsigned long)(tex / c->tmus), 0);
            }
        } else {
            unsigned long used = 0;

            for (i = 0; i < VO_LINES_TMUS; i++)
                used += in->tex_used[i];
            vo_cat_dec(t, sizeof t, bytes_to_tenths_mb(used), 1);
            if (tex > 0) {
                vo_strlcat(t, sizeof t, "/");
                vo_cat_dec(t, sizeof t, (unsigned long)tex, 0);
            }
        }
        vo_strlcat(t, sizeof t, "MB");
        if (in->fb_used > 0 || fb > 0) {
            names |= name_bits(vo_strlen(t) + 1U, 2);
            vo_strlcat(t, sizeof t, " FB ");
            vo_cat_dec(t, sizeof t, bytes_to_tenths_mb(fb_used), 1);
            if (fb > 0) {
                vo_strlcat(t, sizeof t, "/");
                vo_cat_dec(t, sizeof t, (unsigned long)fb, 0);
            }
            vo_strlcat(t, sizeof t, "MB");
        }
        add_line(v, t, names);
    }
    if (in->show_ram && in->ram_total_mb != 0) {
        vo_strlcpy(t, sizeof t, "RAM ");
        vo_cat_dec(t, sizeof t, in->ram_used_mb, 0);
        vo_strlcat(t, sizeof t, "/");
        vo_cat_dec(t, sizeof t, in->ram_total_mb, 0);
        vo_strlcat(t, sizeof t, "MB");
        add_line(v, t, name_bits(0, 3));
    }
    if (in->show_info) {
        vo_strlcpy(t, sizeof t, "GLIDE ");
        vo_strlcat(t, sizeof t, in->version[0] != '\0' ? in->version : "?");
        add_line(v, t, name_bits(0, 5));
        vo_card_line(c, t, sizeof t);
        if (t[0] != '\0')
            add_line(v, t, 0);
    }
    return out.nlines;
}

