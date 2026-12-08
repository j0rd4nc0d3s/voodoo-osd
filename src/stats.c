/* voodoo-osd - frame time statistics. A histogram stands in for the list of
 * frame times, so a session of any length takes the same memory and nothing is
 * ever sorted. A frame counts as the middle of its bin in the "lows". */
#include "vo_stats.h"

typedef struct {
    unsigned long from_us, step_us;
    int first;                  /* its first bin */
} range_t;

static const range_t ranges[] = {
    { 0UL, 20UL, 0 }, { 20000UL, 100UL, 1000 }, { 100000UL, 2000UL, 1800 }
};

void vo_total_add(vo_total *t, unsigned long us)
{
    t->us += us;
    t->ms += t->us / 1000UL;
    t->us %= 1000UL;
}

void vo_stats_reset(vo_stats *s)
{
    unsigned char *p = (unsigned char *)s;
    unsigned i;

    for (i = 0; i < sizeof *s; i++)
        p[i] = 0;
}

static int bin_of(unsigned long us)
{
    int r = us >= ranges[2].from_us ? 2 : (us >= ranges[1].from_us ? 1 : 0);

    return ranges[r].first + (int)((us - ranges[r].from_us) / ranges[r].step_us);
}

static unsigned long middle_of(int bin)
{
    int r = bin >= ranges[2].first ? 2 : (bin >= ranges[1].first ? 1 : 0);

    return ranges[r].from_us + (unsigned long)(bin - ranges[r].first) * ranges[r].step_us +
           ranges[r].step_us / 2UL;
}

void vo_stats_add(vo_stats *s, unsigned long us)
{
    if (us >= VO_PAUSE_US) {
        s->sec_frames = s->sec_us = 0;
        return;
    }
    s->bin[bin_of(us)]++;
    s->frames++;
    vo_total_add(&s->time, us);
    if (us > s->worst_us)
        s->worst_us = us;
    s->sec_frames++;
    s->sec_us += us;
    if (s->sec_us >= 1000000UL) {
        unsigned long fps10 = vo_muldiv(s->sec_frames, 10000000UL, s->sec_us);

        if (!s->seconds || fps10 > s->best10)
            s->best10 = fps10;
        if (!s->seconds || fps10 < s->low_sec10)
            s->low_sec10 = fps10;
        s->seconds = 1;
        s->sec_frames = s->sec_us = 0;
    }
}

/* FPS x 10 of 'frames' frames that took 't'. */
static unsigned long rate10(unsigned long frames, const vo_total *t)
{
    if (t->ms < 4000000UL) {    /* fits in microseconds */
        unsigned long us = t->ms * 1000UL + t->us;

        return us != 0 ? vo_muldiv(frames, 10000000UL, us) : 0;
    }
    return vo_muldiv(frames, 10000UL, t->ms);
}

unsigned long vo_stats_fps10(const vo_stats *s)
{
    return rate10(s->frames, &s->time);
}

unsigned long vo_stats_frame_us(const vo_stats *s)
{
    if (s->frames == 0)
        return 0;
    if (s->time.ms < 4000000UL)
        return (s->time.ms * 1000UL + s->time.us) / s->frames;
    return vo_muldiv(s->time.ms, 1000UL, s->frames);
}

unsigned long vo_stats_low10(const vo_stats *s, unsigned long part)
{
    unsigned long want, left;
    vo_total t;
    int b;

    if (s->frames == 0 || part == 0)
        return 0;
    want = s->frames / part + (s->frames % part != 0);
    t.ms = t.us = 0;
    left = want;
    for (b = VO_STATS_BINS - 1; b >= 0 && left != 0; b--) {
        unsigned long n = s->bin[b] < left ? s->bin[b] : left;

        if (n != 0) {
            unsigned long mid = middle_of(b);

            /* in steps that vo_total_add can take */
            left -= n;
            while (n != 0) {
                unsigned long k = n < 2000UL ? n : 2000UL;

                vo_total_add(&t, k * mid);
                n -= k;
            }
        }
    }
    return rate10(want, &t);
}
