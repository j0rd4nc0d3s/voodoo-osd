/* voodoo-osd - statistics of a run of frame times (src/stats.c): fixed size,
 * integer only. Used for the session and, later, for benchmarks. */
#ifndef VO_STATS_H
#define VO_STATS_H

#include "vo_clock.h"

/* Histogram: 20 us steps below 20 ms, 100 us below 100 ms, 2 ms below 1 s. */
#define VO_STATS_BINS (1000 + 800 + 450)
#define VO_PAUSE_US 1000000UL   /* this long is a load or Alt+Tab, not a frame */

typedef struct {
    unsigned long ms, us;       /* a total that does not wrap; us < 1000 */
} vo_total;

void vo_total_add(vo_total *t, unsigned long us);      /* us below 4000 s */

typedef struct {
    unsigned long bin[VO_STATS_BINS];
    unsigned long frames;
    vo_total time;
    unsigned long worst_us;
    unsigned long sec_frames, sec_us;   /* the second being filled */
    unsigned long best10, low_sec10;    /* FPS of the best and worst second */
    int seconds;                        /* 1 = at least one whole second */
} vo_stats;

void vo_stats_reset(vo_stats *s);
/* A frame of VO_PAUSE_US or more is left out and ends the current second. */
void vo_stats_add(vo_stats *s, unsigned long us);
unsigned long vo_stats_fps10(const vo_stats *s);       /* average FPS x 10 */
unsigned long vo_stats_frame_us(const vo_stats *s);    /* average frame time */
/* Average FPS x 10 of the slowest 1/'part' of the frames, at least one:
 * 100 = "1% low", 1000 = "0.1% low". 0 without frames. */
unsigned long vo_stats_low10(const vo_stats *s, unsigned long part);

#endif
