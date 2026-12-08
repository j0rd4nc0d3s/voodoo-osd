/* Host-side test of the frame statistics with synthetic frame times.
 * Build and run with:  make test */
#include <stdio.h>
#include "vo_stats.h"

static int failures;
#define CHECK(c) do { if (!(c)) { printf("FAIL line %d: %s\n", __LINE__, #c); failures++; } } while (0)

static vo_stats s;

static void add(int n, unsigned long us)
{
    while (n-- > 0)
        vo_stats_add(&s, us);
}

int main(void)
{
    unsigned long i;

    vo_stats_reset(&s);
    CHECK(vo_stats_fps10(&s) == 0 && vo_stats_frame_us(&s) == 0);
    CHECK(vo_stats_low10(&s, 100) == 0 && !s.seconds);

    /* 990 frames of 10.01 ms and 10 of 50.05 ms (both the middle of a bin):
     * 10.4104 s, 96.05 FPS; 1% low = 10 frames of 50.05 ms = 19.98 FPS */
    add(990, 10010);
    add(10, 50050);
    CHECK(s.frames == 1000 && s.time.ms == 10410 && s.time.us == 400);
    CHECK(vo_stats_fps10(&s) == 960);
    CHECK(vo_stats_frame_us(&s) == 10410);
    CHECK(vo_stats_low10(&s, 100) == 199);
    CHECK(vo_stats_low10(&s, 1000) == 199);
    CHECK(s.worst_us == 50050);

    /* one 200 ms hitch (bin of 2 ms, middle 201 ms) is the 0.1% low... */
    add(1, 201000);
    CHECK(vo_stats_low10(&s, 1000) == 79);      /* 2 frames: 251.05 ms -> 7.9 */
    CHECK(s.worst_us == 201000);

    /* the slowest 1% mixes bins: 5 x 40.05 ms + 5 x 10.01 ms = 39.9 FPS */
    vo_stats_reset(&s);
    add(995, 10010);
    add(5, 40050);
    CHECK(vo_stats_low10(&s, 100) == 399);
    CHECK(vo_stats_low10(&s, 1000) == 249);     /* one frame of 40.05 ms */

    /* fewer than 100 frames: the lows are the single slowest one */
    vo_stats_reset(&s);
    add(9, 10010);
    add(1, 20050);
    CHECK(vo_stats_low10(&s, 100) == 498 && vo_stats_low10(&s, 1000) == 498);

    /* best and worst second: 1 s at 100 FPS, 1 s at 25 FPS, half a second more */
    vo_stats_reset(&s);
    add(100, 10000);
    add(25, 40000);
    add(100, 5000);
    CHECK(s.seconds && s.best10 == 1000 && s.low_sec10 == 250);

    /* a pause is not a frame and does not join the halves of a second */
    vo_stats_reset(&s);
    add(50, 10000);
    add(1, 5000000);
    add(50, 10000);
    CHECK(s.frames == 100 && s.worst_us == 10000 && !s.seconds);
    add(1, VO_PAUSE_US);
    CHECK(s.frames == 100);

    /* the edges of every range land inside the histogram */
    vo_stats_reset(&s);
    add(1, 0); add(1, 19999); add(1, 20000); add(1, 99999);
    add(1, 100000); add(1, VO_PAUSE_US - 1);
    CHECK(s.frames == 6);
    CHECK(s.bin[0] == 1 && s.bin[999] == 1 && s.bin[1000] == 1 && s.bin[1799] == 1);
    CHECK(s.bin[1800] == 1 && s.bin[VO_STATS_BINS - 1] == 1);

    /* two hours at 200 FPS, then slow: nothing overflows */
    vo_stats_reset(&s);
    for (i = 0; i < 1440000UL; i++)
        vo_stats_add(&s, 5010);
    CHECK(vo_stats_fps10(&s) == 1996 && vo_stats_low10(&s, 100) == 1996);
    CHECK(vo_stats_frame_us(&s) == 5010);
    for (i = 0; i < 100000UL; i++)
        vo_stats_add(&s, 501000);
    CHECK(vo_stats_low10(&s, 100) == 19);

    if (failures != 0) {
        printf("%d stats test(s) failed\n", failures);
        return 1;
    }
    puts("all stats tests passed");
    return 0;
}
