/* voodoo-osd - the text of the overlay (src/lines.c): which lines there are and
 * how each one is written, from plain numbers. Shared by the proxies and the
 * configuration tool, whose preview must say exactly what the game would show.
 * No Win32, no Glide, no FPU. */
#ifndef VO_LINES_H
#define VO_LINES_H

#include "vo_card.h"

#define VO_LINES_MAX 10             /* every line that exists, plus the indicator */
#define VO_LINES_CHARS 40           /* characters per line, with the end of string */
#define VO_LINES_TMUS 3

/* What is known at the moment the text is built. Memory is in bytes. */
typedef struct {
    const char *status;             /* the indicator ("REC 0:12"...), "" = none */
    int visible;                    /* 0 = only the indicator */
    int show_fps, show_frame, show_stats, hires, show_res, show_mem, show_ram, show_info;
    unsigned long fps10;            /* 0.1 FPS */
    unsigned long frame100;         /* 0.01 ms */
    int have_session;               /* the skipped time is over */
    unsigned long low1_10, low01_10;    /* 1% and 0.1% lows, 0.1 FPS */
    unsigned long width, height;
    int refresh_hz;                 /* 0 = unknown */
    vo_card card;
    unsigned long fb_used;
    unsigned long tex_used[VO_LINES_TMUS];
    unsigned long ram_used_mb, ram_total_mb;    /* total 0 = unknown */
    const char *version;            /* Glide version of the real DLL, "" = unknown */
} vo_lines_in;

/* Writes the lines (at most 'max') into line[] and which characters of each are
 * names into keys[] (bit i = character i); returns how many. */
int vo_lines_build(char line[][VO_LINES_CHARS], unsigned long *keys, int max,
                   const vo_lines_in *in);

/* "1024X768 75HZ" appended to d; the refresh rate only if known. */
void vo_lines_mode(char *d, unsigned size, unsigned long w, unsigned long h, int refresh_hz);

#endif
