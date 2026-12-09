/* voodoo-osd - every glideovl.ini option in one table (src/options.c).
 * The proxies read their configuration through it; the configuration tool uses
 * the same table to know what exists, what is valid and what the default is.
 * Win32 ANSI API only, no FPU, no C runtime. */
#ifndef VO_OPTS_H
#define VO_OPTS_H

#include "vo.h"

enum {
    VO_OT_BOOL,         /* 0 or 1; the proxy takes any non-zero number as 1 */
    VO_OT_INT,          /* min..max; anything else is replaced by 'def' */
    VO_OT_CHOICE,       /* one of 'names'; anything else is the first one */
    VO_OT_KEY,          /* a letter, a digit, F1..F12 or "none" */
    VO_OT_ALT,          /* 0 = the key alone, 1 = either Alt, 2 = left Alt */
    VO_OT_GAMMA,        /* "auto" or 1.0 .. 3.0 */
    VO_OT_DIR,          /* absolute folder, empty = the default */
    VO_OT_DLL           /* absolute path to a .dll, empty = the default */
};

typedef struct {
    const char *section;
    const char *key;
    int type;
    long def;                       /* BOOL, INT, ALT: value when missing or invalid */
    long min, max;                  /* INT: valid range; CHOICE: max = names - 1 */
    const char *const *names;       /* CHOICE */
    const char *text;               /* KEY, GAMMA: default text; DIR, DLL: "" */
    int quiet;                      /* INT: an out of range value is not logged */
} vo_opt;

/* In the order of glideovl.ini. */
enum {
    VO_O_LOG, VO_O_REAL_DLL, VO_O_REAL_DLL3,
    VO_O_BENCHMARKS_DIR, VO_O_SCREENSHOTS_DIR,
    VO_O_SKIP_SECONDS, VO_O_STATS_SHOW,
    VO_O_BENCH_KEY, VO_O_BENCH_ALT, VO_O_BENCH_MAX_FRAMES, VO_O_BENCH_MAX_FILES,
    VO_O_SHOT_KEY, VO_O_SHOT_ALT, VO_O_SHOT_FORMAT, VO_O_SHOT_GAMMA, VO_O_SHOT_OVERLAY,
    VO_O_ENABLED, VO_O_RENDERER, VO_O_SIZE, VO_O_CORNER, VO_O_MARGIN,
    VO_O_COLOR, VO_O_LABEL_COLOR, VO_O_BACKGROUND,
    VO_O_START_VISIBLE, VO_O_HOTKEY_KEY, VO_O_HOTKEY_ALT,
    VO_O_AB_KEY, VO_O_AB_SHIFT, VO_O_AB_ALT,
    VO_O_FPS, VO_O_FRAMETIME, VO_O_INFO, VO_O_RESOLUTION, VO_O_MEMORY, VO_O_RAM,
    VO_O_COUNT
};

extern const vo_opt vo_opts[VO_O_COUNT];

/* The option [section] key (names compared without regard to case), or -1. */
int vo_opt_find(const char *section, const char *key);

/* BOOL (0/1), INT, ALT (0/1/2) and CHOICE (index): the value the proxy uses.
 * Logs a value it replaces. */
long vo_opt_get(const char *ini, int id);

/* The text as it is in the file (DIR, DLL, KEY, GAMMA); the length Windows
 * returns, which is size - 1 or size - 2 when the text did not fit. */
unsigned vo_opt_text(const char *ini, int id, char *out, unsigned size);

/* A KEY option and its ALT option -> virtual key codes; *vk = 0 disables the
 * hotkey. */
void vo_opt_hotkey(const char *ini, int key_id, int alt_id, int *vk, int *alt_vk);

/* GAMMA: thousandths in 1000..3000, or 0 = auto. */
unsigned long vo_opt_gamma(const char *ini);

/* "R", "7", "F11" -> virtual key code; 0 for anything else, "none" included. */
int vo_opt_key_parse(const char *text);

/* 1 = writing 'text' as the value gives exactly that value when the proxy reads
 * it (and not a default). The configuration tool checks with this before writing.
 * For a DIR option this checks the form of the path only: the tool also calls
 * vo_out_check (src/output.c), which looks at the drive and the folders. */
int vo_opt_valid(int id, const char *text);

/* The hotkeys as read (virtual key 0 = none, alt 0 = the key alone). */
typedef struct {
    int hot_vk, hot_alt;
    int ab_vk, ab_alt, ab_shift;
    int bench_vk, bench_alt;
    int shot_vk, shot_alt;
} vo_keys;

/* Hotkeys the proxy switches off because another one uses the same key. */
enum { VO_CONFLICT_AB = 1, VO_CONFLICT_BENCH = 2, VO_CONFLICT_SHOT = 4 };
unsigned vo_opt_conflicts(const vo_keys *k);

/* 0xRRGGBB of the color of the values (index of "color") and of the names
 * (index of "label_color"). */
unsigned long vo_opt_color_rgb(int index);
unsigned long vo_opt_label_rgb(int index);

#endif
