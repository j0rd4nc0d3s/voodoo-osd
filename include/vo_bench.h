/* voodoo-osd - benchmark recording (src/bench.c). Frame times go to a buffer
 * allocated at start; nothing touches the disk until the recording ends. */
#ifndef VO_BENCH_H
#define VO_BENCH_H

#include "vo.h"

#define VO_BENCH_DELAY_MS 2000UL    /* from the key press to the first frame */

/* What the summary says about the machine and the game. */
typedef struct {
    char glide[40];             /* version and API */
    char card[40];
    char mode[24];              /* resolution and refresh rate */
    char cpu[80];               /* processor and speed */
} vo_bench_info;

/* Reads [benchmark] max_frames and max_files and allocates the buffer.
 * 0 = recording is not possible. */
int vo_bench_init(const char *ini);

/* The recording key: starts the countdown, cancels it, or ends the recording
 * and writes the files. Returns 1 if files were being written (slow). */
int vo_bench_key(DWORD now, const vo_bench_info *info);

/* A frame ended after 'us'. Returns 1 if the buffer filled up and the files
 * were written. */
int vo_bench_frame(DWORD now, unsigned long us);

/* CPU time and swap wait of a frame; counted only while recording. */
void vo_bench_split(unsigned long cpu_us, unsigned long wait_us);

/* Processor load in percent, a couple of times per second. */
void vo_bench_load(int percent);

/* The window or the game is closing: write what there is. 1 = wrote. */
int vo_bench_stop(DWORD now);

/* Text of the on-screen indicator ("REC IN 2", "REC 0:12"...), 0 = none. */
int vo_bench_status(DWORD now, char *out, unsigned size);

#endif
