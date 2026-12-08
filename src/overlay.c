/* voodoo-osd - on-screen stats, common to Glide 2.x and 3.x. The API layer
 * (src/api2.c, src/api3.c) hooks Glide and tells this file what happened.
 * Every board (or Glide 3 context) keeps its own window, timing and text, so the
 * overlay follows the one in use.
 * A/B mode (Shift+1) switches between drawing and only measuring; see "A/B" below. */
#include "vo_core.h"
#include "vo_out.h"
#include "vo_stats.h"
#include "vo_bench.h"
#include "vo_cpu.h"

#define MAX_LINES 12
#define LINE_CHARS VO_LINE_CHARS
#define UPDATE_MS 500UL
#define MAX_LOCK_FAILURES 3
#define PAUSE_10 10000UL       /* A/B ignores gaps of 1 s or more (loads, Alt+Tab) */
#define MAX_SKIP_S 600U

enum { R_AUTO, R_GLIDE, R_LFB };

enum { AB_OFF = -1, AB_MEASURE = 0, AB_DRAWN = 1 };  /* what a frame did */

typedef struct {
    unsigned long frames, ms, us, worst10;      /* us: remainder below 1 ms */
} ab_acc_t;

typedef struct {
    int open;
    FxU32 w, h;
    unsigned long fb_used;     /* bytes taken by color + aux buffers */
    FxU32 tex_top[VO_TMUS];
    int refresh_hz;            /* 0 = unknown */
    int lfb_ok;
    vo_card card;

    DWORD t0;
    unsigned long frames;
    unsigned long fps10;
    unsigned long prev;        /* clock at the last swap call */
    int prev_ok;
    unsigned long before;      /* clock just before the real swap */
    unsigned long back;        /* clock when it returned */
    int in_swap, back_ok, cpu_ok;
    unsigned long cpu_us;      /* of the frame being swapped */
    unsigned long win_n, win_us;              /* frame times of this window */
    unsigned long win_pairs, win_cpu, win_wait;
    unsigned long cpu10, wait10;
    int split_ok;              /* cpu10 and wait10 hold a value */
    unsigned long win_worst10; /* worst frame in the current window, 0.1 ms */
    unsigned long show_worst10;
    unsigned long frame10;     /* average frame time, 0.1 ms */

    char line[MAX_LINES][LINE_CHARS];
    int nlines;
    int lock_failures;
    vo_scene scene;            /* rebuilt with the text, drawn every frame */
} win_t;

static struct {
    int active;                /* hooks are in place */
    int renderer;              /* R_GLIDE or R_LFB once initialised */
    vo_style style;            /* size, corner, margin, background, color */
    int show_fps, show_frame, show_info, show_res, show_mem, show_ram;
    int show_cpu;
    int cpu_mhz_logged;
    unsigned long load_sum, load_samples;     /* session, in percent */

    /* hotkey (polled at most every 30 ms), e.g. Alt+R */
    int visible;
    int hot_vk;        /* 0 = no hotkey */
    int hot_alt_vk;    /* 0 = no Alt needed */
    int hot_down;
    DWORD hot_last;

    /* A/B mode */
    int ab_vk, ab_alt_vk, ab_shift, ab_down;
    int ab_used;               /* Shift+1 pressed at least once: log the segments */
    int ab_vsync;              /* the game asked grBufferSwap to wait for vsync */
    int measure_only;
    int ab_last;               /* what the previous swap did: AB_* */
    int ab_seg_mode;           /* AB_* of the open segment */
    unsigned long ab_seg_no;
    ab_acc_t ab_seg;
    ab_acc_t ab_tot[2];        /* indexed by AB_MEASURE / AB_DRAWN */

    int hires;                 /* the clock resolves microseconds */

    /* session statistics, from skip_ms after the first frame */
    int show_stats;
    unsigned long skip_ms;
    DWORD first_tick;
    int started, counting;
    vo_stats session;
    unsigned long split_frames;
    vo_total cpu_total, wait_total;
    unsigned long logged_frames;   /* in the last summary written */

    /* benchmark recording */
    int bench_vk, bench_alt_vk, bench_down;
    int bench_slot;
    int dirty;                 /* rebuild the text at this swap */
    char status[24];           /* the indicator, "" = none */

    unsigned long ram_total_mb, ram_used_mb;

    char version[24];

    int slot;
    win_t win[VO_BOARDS];
} g;

/* ---- tiny text builders (bounded) ---- */

#define cat_u(d, sz, v) vo_cat_dec(d, sz, v, 0)
#define cat_fixed1(d, sz, v) vo_cat_dec(d, sz, v, 1)
#define cat_fixed2(d, sz, v) vo_cat_dec(d, sz, v, 2)

static unsigned long bytes_to_tenths_mb(unsigned long b)
{
    return (b / 1024UL * 10UL + 512UL) / 1024UL; /* rounded, no overflow for < 400 MB */
}

/* ---- statistics text ---- */

static void add_line(win_t *v, const char *s)
{
    if (v->nlines < MAX_LINES)
        vo_strlcpy(v->line[v->nlines++], LINE_CHARS, s);
}

static void build_lines(win_t *v)
{
    const vo_card *c = &v->card;
    char t[LINE_CHARS];

    v->nlines = 0;
    if (g.status[0] != '\0')
        add_line(v, g.status);
    if (!g.visible) {          /* hidden: only the recording indicator */
        vo_scene_build(&v->scene, v->line, v->nlines, &g.style, (int)v->w, (int)v->h);
        return;
    }
    if (g.show_fps) {
        vo_strlcpy(t, sizeof t, "FPS ");
        cat_fixed1(t, sizeof t, v->fps10);
        add_line(v, t);
    }
    if (g.show_frame) {
        vo_strlcpy(t, sizeof t, "FRAME ");
        cat_fixed1(t, sizeof t, v->frame10);
        if (g.hires) {
            vo_strlcat(t, sizeof t, " MAX ");
            cat_fixed1(t, sizeof t, v->show_worst10 > 99999UL ? 99999UL : v->show_worst10);
        }
        vo_strlcat(t, sizeof t, " MS");
        add_line(v, t);
    }
    if (g.show_frame && v->split_ok) {
        vo_strlcpy(t, sizeof t, "CPU ");
        cat_fixed1(t, sizeof t, v->cpu10 > 99999UL ? 99999UL : v->cpu10);
        vo_strlcat(t, sizeof t, " WAIT ");
        cat_fixed1(t, sizeof t, v->wait10 > 99999UL ? 99999UL : v->wait10);
        vo_strlcat(t, sizeof t, " MS");
        add_line(v, t);
    }
    if (g.show_stats && g.hires && g.session.frames != 0) {
        vo_strlcpy(t, sizeof t, "AVG ");
        cat_fixed1(t, sizeof t, vo_stats_fps10(&g.session));
        vo_strlcat(t, sizeof t, " 1% ");
        cat_fixed1(t, sizeof t, vo_stats_low10(&g.session, 100UL));
        vo_strlcat(t, sizeof t, " 0.1% ");
        cat_fixed1(t, sizeof t, vo_stats_low10(&g.session, 1000UL));
        add_line(v, t);
    }
    if (g.show_cpu) {
        t[0] = '\0';
        if (vo_cpu_load() >= 0) {
            vo_strlcat(t, sizeof t, "LOAD ");
            cat_u(t, sizeof t, (unsigned long)vo_cpu_load());
            vo_strlcat(t, sizeof t, "% ");
        }
        if (vo_cpu_mhz() != 0) {
            cat_u(t, sizeof t, vo_cpu_mhz());
            vo_strlcat(t, sizeof t, "MHZ ");
        }
        vo_strlcat(t, sizeof t, vo_cpu_short());   /* last: it may be cut */
        if (t[0] != '\0')
            add_line(v, t);
    }
    if (g.show_info) {
        vo_strlcpy(t, sizeof t, "GLIDE ");
        vo_strlcat(t, sizeof t, g.version[0] != '\0' ? g.version : "?");
        add_line(v, t);
        vo_card_line(c, t, sizeof t);
        if (t[0] != '\0')
            add_line(v, t);
    }
    if (g.show_res && v->w != 0 && v->h != 0) {
        vo_strlcpy(t, sizeof t, "");
        cat_u(t, sizeof t, v->w);
        vo_strlcat(t, sizeof t, "X");
        cat_u(t, sizeof t, v->h);
        if (v->refresh_hz > 0) {
            vo_strlcat(t, sizeof t, " ");
            cat_u(t, sizeof t, (unsigned long)v->refresh_hz);
            vo_strlcat(t, sizeof t, "HZ");
        }
        add_line(v, t);
    }
    if (g.show_mem) {
        int fb = c->fb_mb, tex = c->tex_mb, i;
        unsigned long used = 0;
        /* in SLI each board renders alternate scan lines: half of the buffers each */
        unsigned long fb_used = c->sli ? (v->fb_used + 1UL) / 2UL : v->fb_used;

        for (i = 0; i < VO_TMUS; i++)
            used += v->tex_top[i];
        vo_strlcpy(t, sizeof t, "TEX ");
        cat_fixed1(t, sizeof t, bytes_to_tenths_mb(used));
        if (tex > 0) {
            vo_strlcat(t, sizeof t, "/");
            cat_u(t, sizeof t, (unsigned long)tex);
        }
        vo_strlcat(t, sizeof t, "MB");
        if (v->fb_used > 0 || fb > 0) {
            vo_strlcat(t, sizeof t, " FB ");
            cat_fixed1(t, sizeof t, bytes_to_tenths_mb(fb_used));
            if (fb > 0) {
                vo_strlcat(t, sizeof t, "/");
                cat_u(t, sizeof t, (unsigned long)fb);
            }
            vo_strlcat(t, sizeof t, "MB");
        }
        add_line(v, t);
    }
    if (g.show_ram && g.ram_total_mb != 0) {
        vo_strlcpy(t, sizeof t, "RAM ");
        cat_u(t, sizeof t, g.ram_used_mb);
        vo_strlcat(t, sizeof t, "/");
        cat_u(t, sizeof t, g.ram_total_mb);
        vo_strlcat(t, sizeof t, "MB");
        add_line(v, t);
    }
    vo_scene_build(&v->scene, v->line, v->nlines, &g.style, (int)v->w, (int)v->h);
}

/* ---- drawing ---- */

static void draw_overlay(win_t *v)
{
    if (v->nlines == 0 || v->w == 0 || v->h == 0)
        return;
    if (g.renderer == R_GLIDE) {
        vo_glide_draw(&v->scene, v->w, v->h);
    } else if (!vo_lfb_draw(&v->scene, v->w, v->h)) {
        if (++v->lock_failures >= MAX_LOCK_FAILURES)
            vo_log("overlay disabled: cannot lock the back buffer");
    }
}

/* ---- A/B: what does drawing cost? ----
 * The time from one grBufferSwap to the next belongs to what the earlier one did
 * (drew or not). A segment is a run of frames in the same mode. */

/* Average frame time in microseconds; frames must not be 0. */
static unsigned long ab_avg_us(const ab_acc_t *a)
{
    unsigned long f = a->frames, m = a->ms;

    while (m > 4000000UL) {      /* keep m * 1000 inside 32 bits */
        f /= 2;
        m /= 2;
    }
    return f != 0 ? m * 1000UL / f : 0;
}

static void ab_reset(ab_acc_t *a)
{
    a->frames = a->ms = a->us = a->worst10 = 0;
}

static void ab_add(ab_acc_t *a, unsigned long us)
{
    unsigned long t10 = us / 100UL;

    a->frames++;
    a->us += us;
    a->ms += a->us / 1000UL;
    a->us %= 1000UL;
    if (t10 > a->worst10)
        a->worst10 = t10;
}

/* "<what>12.3 s, 740 frames, fps 60.1, frame ms avg 16.63 worst 33.4" */
static void ab_log_acc(const char *what, const ab_acc_t *a)
{
    char t[128];
    unsigned long f = a->frames, m = a->ms;

    while (f > 400000UL) {
        f /= 2;
        m /= 2;
    }
    t[0] = '\0';
    cat_fixed1(t, sizeof t, a->ms / 100UL);
    vo_strlcat(t, sizeof t, " s, ");
    cat_u(t, sizeof t, a->frames);
    vo_strlcat(t, sizeof t, " frames, fps ");
    cat_fixed1(t, sizeof t, m != 0 ? f * 10000UL / m : 0);
    vo_strlcat(t, sizeof t, ", frame ms avg ");
    cat_fixed2(t, sizeof t, (ab_avg_us(a) + 5UL) / 10UL);
    vo_strlcat(t, sizeof t, " worst ");
    cat_fixed1(t, sizeof t, a->worst10);
    vo_log_s(what, t);
}

/* Closes the open segment; returns 1 if a line was written. */
static int ab_end_segment(void)
{
    int wrote = 0;

    if (g.ab_used && g.ab_seg.frames != 0) {
        char t[64];

        vo_strlcpy(t, sizeof t, "ab segment ");
        cat_u(t, sizeof t, ++g.ab_seg_no);
        vo_strlcat(t, sizeof t, g.ab_seg_mode == AB_DRAWN ? " (overlay): "
                                                          : " (measure only): ");
        ab_log_acc(t, &g.ab_seg);
        wrote = 1;
    }
    ab_reset(&g.ab_seg);
    return wrote;
}

static void ab_compare(void)
{
    const ab_acc_t *on = &g.ab_tot[AB_DRAWN];
    const ab_acc_t *off = &g.ab_tot[AB_MEASURE];
    unsigned long a, b, diff;
    const char *sign;
    char t[96];

    if (!g.ab_used || (on->frames == 0 && off->frames == 0))
        return;
    if (on->frames != 0)
        ab_log_acc("ab total (overlay): ", on);
    if (off->frames != 0)
        ab_log_acc("ab total (measure only): ", off);
    a = ab_avg_us(on);
    b = ab_avg_us(off);
    if (a == 0 || b == 0) {
        vo_log("ab: no comparison, both modes are needed");
        return;
    }
    sign = a >= b ? "+" : "-";
    diff = a >= b ? a - b : b - a;
    if (diff > 1000000UL)
        diff = 1000000UL;
    vo_strlcpy(t, sizeof t, sign);
    cat_fixed2(t, sizeof t, (diff + 5UL) / 10UL);
    vo_strlcat(t, sizeof t, " ms/frame (");
    vo_strlcat(t, sizeof t, sign);
    cat_fixed1(t, sizeof t, diff * 1000UL / b);
    vo_strlcat(t, sizeof t, "% frame time)");
    vo_log_s("ab overlay cost: ", t);
    if (g.ab_vsync)
        vo_log("ab note: the game waits for vsync, which can hide or inflate the cost");
}

/* End of a window: last segment, comparison, and start from zero. */
static void ab_finish(void)
{
    ab_end_segment();
    ab_compare();
    ab_reset(&g.ab_tot[AB_MEASURE]);
    ab_reset(&g.ab_tot[AB_DRAWN]);
    g.ab_seg_no = 0;
    g.ab_last = AB_OFF;
    g.ab_vsync = 0;
}

/* ---- keys ---- */

/* 1 on the press edge of key (+ optional Alt and/or Shift). */
static int key_pressed(int vk, int alt_vk, int shift, int *was_down)
{
    int down, edge;

    if (vk == 0)
        return 0;
    down = (GetAsyncKeyState(vk) & 0x8000) != 0;
    if (down && alt_vk != 0)
        down = (GetAsyncKeyState(alt_vk) & 0x8000) != 0;
    if (down && shift)
        down = (GetAsyncKeyState(VK_SHIFT) & 0x8000) != 0;
    edge = down && !*was_down;
    *was_down = down;
    return edge;
}

static void poll_hotkeys(void)
{
    if (key_pressed(g.hot_vk, g.hot_alt_vk, 0, &g.hot_down)) {
        g.visible = !g.visible;
        g.dirty = 1;
    }
    if (key_pressed(g.ab_vk, g.ab_alt_vk, g.ab_shift, &g.ab_down)) {
        g.measure_only = !g.measure_only;
        g.ab_used = 1;
    }
}

/* What the benchmark summary says about this window. */
static void bench_info(const win_t *v, vo_bench_info *i)
{
    vo_strlcpy(i->glide, sizeof i->glide, g.version[0] != '\0' ? g.version : "?");
#ifdef VO_GLIDE3
    vo_strlcat(i->glide, sizeof i->glide, " (glide3x)");
#else
    vo_strlcat(i->glide, sizeof i->glide, " (glide2x)");
#endif
    vo_card_line(&v->card, i->card, sizeof i->card);
    i->mode[0] = '\0';
    cat_u(i->mode, sizeof i->mode, v->w);
    vo_strlcat(i->mode, sizeof i->mode, "X");
    cat_u(i->mode, sizeof i->mode, v->h);
    if (v->refresh_hz > 0) {
        vo_strlcat(i->mode, sizeof i->mode, " ");
        cat_u(i->mode, sizeof i->mode, (unsigned long)v->refresh_hz);
        vo_strlcat(i->mode, sizeof i->mode, "HZ");
    }
    vo_strlcpy(i->cpu, sizeof i->cpu, vo_cpu_model());
    if (vo_cpu_mhz() != 0) {
        vo_strlcat(i->cpu, sizeof i->cpu, ", about ");
        cat_u(i->cpu, sizeof i->cpu, vo_cpu_mhz());
        vo_strlcat(i->cpu, sizeof i->cpu, " MHz");
    }
}

/* Writing the files takes a while: the frame that contains it is not measured. */
static void bench_wrote(win_t *v)
{
    v->prev_ok = 0;
    g.ab_last = AB_OFF;
}

static void poll_bench(win_t *v, DWORD now)
{
    char status[sizeof g.status];
    unsigned i = 0;

    if (key_pressed(g.bench_vk, g.bench_alt_vk, 0, &g.bench_down)) {
        vo_bench_info info;

        bench_info(v, &info);
        g.bench_slot = g.slot;
        if (vo_bench_key(now, &info))
            bench_wrote(v);
    }
    if (!vo_bench_status(now, status, sizeof status))
        status[0] = '\0';
    while (status[i] != '\0' && status[i] == g.status[i])
        i++;
    if (status[i] != g.status[i]) {
        vo_strlcpy(g.status, sizeof g.status, status);
        g.dirty = 1;
    }
}

/* ---- frames ---- */

/* Records the frame that just ended and the CPU part of it. */
static void note_frame_time(win_t *v)
{
    unsigned long now = vo_clock_now();
    int full = 0;

    if (v->prev_ok) {
        unsigned long us = vo_clock_us(now - v->prev);
        unsigned long t10 = us / 100UL;

        if (g.counting)
            vo_stats_add(&g.session, us);
        v->win_n++;
        v->win_us += us;
        full = vo_bench_frame(GetTickCount(), us);
        if (t10 > v->win_worst10)
            v->win_worst10 = t10;
        if (g.ab_vk != 0 && g.ab_last != AB_OFF && t10 < PAUSE_10) {
            ab_add(&g.ab_seg, us);
            ab_add(&g.ab_tot[g.ab_last], us);
        }
    }
    v->cpu_ok = v->back_ok;
    if (v->back_ok)
        v->cpu_us = vo_clock_us(now - v->back);
    v->prev = now;
    v->prev_ok = 1;
    if (full)
        bench_wrote(v);
}

void vo_core_swapped(void)
{
    win_t *v = &g.win[g.slot];
    unsigned long now, wait;

    if (!v->open || !v->in_swap)
        return;
    v->in_swap = 0;
    now = vo_clock_now();
    wait = vo_clock_us(now - v->before);
    v->back = now;
    v->back_ok = 1;
    if (!v->cpu_ok)
        return;
    vo_bench_split(v->cpu_us, wait);
    v->win_pairs++;
    v->win_cpu += v->cpu_us;
    v->win_wait += wait;
    if (g.counting && v->cpu_us < VO_PAUSE_US && wait < VO_PAUSE_US) {
        g.split_frames++;
        vo_total_add(&g.cpu_total, v->cpu_us);
        vo_total_add(&g.wait_total, wait);
    }
}

/* Processor speed and load, a couple of times per second. */
static void update_cpu(void)
{
    int load;

    vo_cpu_sample();
    if (!g.cpu_mhz_logged && vo_cpu_mhz() != 0) {
        g.cpu_mhz_logged = 1;
        vo_log_n("cpu: MHz, about ", vo_cpu_mhz());
    }
    load = vo_cpu_load();
    if (load < 0)
        return;
    if (g.counting) {
        g.load_sum += (unsigned long)load;
        g.load_samples++;
    }
    vo_bench_load(load);
}

static void update_window(win_t *v, DWORD now, DWORD el)
{
    MEMORYSTATUS ms;
    FxU32 w = 0, h = 0;

    if (g.hires && v->win_us != 0) {
        v->fps10 = vo_muldiv(v->win_n, 10000000UL, v->win_us);
        v->frame10 = v->win_us / v->win_n / 100UL;
    } else {
        v->fps10 = v->frames * 10000UL / el;
        v->frame10 = el * 10UL / v->frames;
    }
    v->split_ok = g.hires && v->win_pairs != 0;
    if (v->split_ok) {
        v->cpu10 = v->win_cpu / v->win_pairs / 100UL;
        v->wait10 = v->win_wait / v->win_pairs / 100UL;
    }
    v->win_n = v->win_us = 0;
    v->win_pairs = v->win_cpu = v->win_wait = 0;
    v->show_worst10 = v->win_worst10;
    v->frames = 0;
    v->win_worst10 = 0;
    v->t0 = now;
    update_cpu();
    if (g.show_ram) {
        ms.dwLength = sizeof ms;
        GlobalMemoryStatus(&ms);
        g.ram_total_mb = ms.dwTotalPhys >> 20;
        g.ram_used_mb = ms.dwTotalPhys > ms.dwAvailPhys
                        ? (ms.dwTotalPhys - ms.dwAvailPhys) >> 20 : 0;
    }
    /* a game in a window (Voodoo Rush) can be resized without reopening */
    vo_api_size(&w, &h);
    if (w != 0 && h != 0) {
        v->w = w;
        v->h = h;
    }
    build_lines(v);
}

void vo_core_swap(int interval)
{
    win_t *v = &g.win[g.slot];
    DWORD now, el;
    int draw;

    if (!v->open)
        return;
    now = GetTickCount();
    el = now - v->t0;
    v->frames++;
    if (!g.started) {
        g.started = 1;
        g.first_tick = now;
    }
    /* the frame that ends here counts if it began after the skipped time */
    note_frame_time(v);
    if (!g.counting && now - g.first_tick >= g.skip_ms)
        g.counting = 1;
    if (now - g.hot_last >= 30UL) {
        g.hot_last = now;
        poll_hotkeys();
        poll_bench(v, now);
    }
    if (el >= UPDATE_MS) {
        update_window(v, now, el);
        g.dirty = 0;
    } else if (g.dirty) {
        build_lines(v);
        g.dirty = 0;
    }
    draw = (g.visible || g.status[0] != '\0') && !g.measure_only && v->lock_failures < MAX_LOCK_FAILURES &&
           (g.renderer != R_LFB || v->lfb_ok);
    if (g.ab_vk != 0 && v->nlines != 0) {   /* no text yet: nothing to compare */
        int mode = draw ? AB_DRAWN : AB_MEASURE;
        int wrote = 0;

        if (interval > 0)
            g.ab_vsync = 1;
        if (mode != g.ab_seg_mode) {
            wrote = ab_end_segment();
            g.ab_seg_mode = mode;
        }
        /* writing the log takes time: leave the frame that contains it out */
        g.ab_last = wrote ? AB_OFF : mode;
    }
    if (draw)
        draw_overlay(v);
    if (g.hires) {
        v->before = vo_clock_now();
        v->in_swap = 1;
    }
}

/* ---- windows and boards ---- */

int vo_aa_forced(void)
{
    char t[4];
    DWORD n = GetEnvironmentVariableA("FX_GLIDE_AA_SAMPLE", t, sizeof t);

    return n == 1 && t[0] > '1' && t[0] <= '9';
}

void vo_core_select(int slot)
{
    g.slot = slot >= 0 && slot < VO_BOARDS ? slot : 0;
}

void vo_core_card(int slot, const vo_card *c)
{
    if (slot >= 0 && slot < VO_BOARDS)
        g.win[slot].card = *c;
}

void vo_core_open(FxU32 w, FxU32 h, int buffers, int bytes_per_pixel,
                  int refresh, int lfb_ok)
{
    static const unsigned char hz[9] = { 60, 70, 72, 75, 80, 90, 100, 85, 120 };
    win_t *v = &g.win[g.slot];
    char t[LINE_CHARS];
    int i;

    v->w = w;
    v->h = h;
    for (i = 0; i < VO_TMUS; i++)
        v->tex_top[i] = 0;
    v->frames = 0;
    v->fps10 = 0;
    v->frame10 = 0;
    v->show_worst10 = 0;
    v->t0 = GetTickCount();
    v->fb_used = (unsigned long)w * h * (unsigned long)bytes_per_pixel *
                 (unsigned long)(buffers > 0 && buffers <= 8 ? buffers : 0);
    v->refresh_hz = refresh >= 0 && refresh < 9 ? hz[refresh] : 0;
    v->prev_ok = 0;
    v->back_ok = v->in_swap = v->split_ok = 0;
    v->win_n = v->win_us = 0;
    v->win_pairs = v->win_cpu = v->win_wait = 0;
    v->win_worst10 = 0;
    v->nlines = 0;
    v->lock_failures = 0;
    v->lfb_ok = lfb_ok;
    g.ab_last = AB_OFF;
    v->open = 1;
    vo_log_n("overlay: window open, width ", w);
    vo_log_n("overlay: window open, height ", h);
    vo_card_line(&v->card, t, sizeof t);
    if (t[0] != '\0')
        vo_log_s("overlay: card ", t);
    if (!lfb_ok && g.renderer == R_LFB)
        vo_log("overlay: nothing drawn, the LFB renderer only writes plain RGB565");
}

static void log_fixed(const char *msg, unsigned long v10)
{
    char t[LINE_CHARS];

    vo_strlcpy(t, sizeof t, "");
    cat_fixed1(t, sizeof t, v10);
    vo_log_s(msg, t);
}

/* Average of a total over the split frames, in ms with two decimals. */
static void log_ms2(const char *msg, unsigned long us)
{
    char t[LINE_CHARS];

    t[0] = '\0';
    cat_fixed2(t, sizeof t, (us + 5UL) / 10UL);
    vo_log_s(msg, t);
}

/* Totals since the skipped time, written when a window closes. A later one
 * (the game reopened) replaces it, so the last in the log is the session's. */
static void log_summary(void)
{
    const vo_stats *s = &g.session;

    if (s->frames == 0 || s->frames == g.logged_frames)
        return;
    g.logged_frames = s->frames;
    vo_log_n("session skipped seconds: ", g.skip_ms / 1000UL);
    vo_log_n("session seconds: ", s->time.ms / 1000UL);
    vo_log_n("session frames: ", s->frames);
    log_fixed("session fps average: ", vo_stats_fps10(s));
    log_ms2("session frame ms average: ", vo_stats_frame_us(s));
    if (g.hires) {
        log_fixed("session fps 1% low: ", vo_stats_low10(s, 100UL));
        log_fixed("session fps 0.1% low: ", vo_stats_low10(s, 1000UL));
        log_fixed("session worst frame ms: ", s->worst_us / 100UL);
    }
    if (s->seconds) {
        log_fixed("session fps best second: ", s->best10);
        log_fixed("session fps worst second: ", s->low_sec10);
    }
    if (g.load_samples != 0)
        vo_log_n("session cpu load percent: ", g.load_sum / g.load_samples);
    if (g.split_frames != 0) {
        log_ms2("session cpu ms average: ",
                vo_muldiv(g.cpu_total.ms, 1000UL, g.split_frames));
        log_ms2("session swap wait ms average: ",
                vo_muldiv(g.wait_total.ms, 1000UL, g.split_frames));
    }
}

void vo_overlay_shutdown(void)
{
    if (g.active) {
        vo_bench_stop(GetTickCount());
        vo_cpu_stop();
        ab_finish();
        log_summary();
    }
}

void vo_core_close(void)
{
    if (g.slot == g.bench_slot)
        vo_bench_stop(GetTickCount());
    g.status[0] = '\0';
    ab_finish();
    log_summary();
    g.win[g.slot].open = 0;
}

void vo_core_reset(void)
{
    int i;

    vo_bench_stop(GetTickCount());
    g.status[0] = '\0';
    ab_finish();
    log_summary();
    vo_cpu_stop();
    for (i = 0; i < VO_BOARDS; i++)
        g.win[i].open = 0;
    g.slot = 0;
}

void vo_core_tex(int tmu, FxU32 end)
{
    if (tmu >= 0 && tmu < VO_TMUS && end > g.win[g.slot].tex_top[tmu])
        g.win[g.slot].tex_top[tmu] = end;
}

/* ---- configuration ---- */

/* "R", "5", "F9" -> virtual-key code; 0 = none/invalid. */
static int parse_key(const char *k)
{
    if (k[0] == '\0')
        return 0;
    if (k[1] == '\0') {
        char c = k[0];

        if (c >= 'a' && c <= 'z')
            c = (char)(c - 'a' + 'A');
        return ((c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9')) ? c : 0;
    }
    if ((k[0] == 'F' || k[0] == 'f') && k[1] >= '0' && k[1] <= '9') {
        unsigned long n = 0;
        int i;

        for (i = 1; k[i] >= '0' && k[i] <= '9' && i < 4; i++)
            n = n * 10UL + (unsigned long)(k[i] - '0');
        if (k[i] == '\0' && n >= 1 && n <= 12)
            return (int)(VK_F1 + n - 1);
    }
    return 0;
}

void vo_core_version(const char *path, unsigned *major, unsigned *minor)
{
    static char buf[2048];
    DWORD dummy = 0, n;
    VS_FIXEDFILEINFO *ff = NULL;
    UINT len = 0;

    *major = 0;
    *minor = 0;
    g.version[0] = '\0';
    n = GetFileVersionInfoSizeA((LPSTR)path, &dummy);
    if (n == 0 || n > sizeof buf)
        return;
    if (!GetFileVersionInfoA((LPSTR)path, 0, n, buf))
        return;
    if (!VerQueryValueA(buf, "\\", (LPVOID *)&ff, &len) || ff == NULL ||
        len < sizeof *ff || ff->dwSignature != 0xFEEF04BDUL)
        return;
    *major = HIWORD(ff->dwFileVersionMS);
    *minor = LOWORD(ff->dwFileVersionMS);
    cat_u(g.version, sizeof g.version, *major);
    vo_strlcat(g.version, sizeof g.version, ".");
    cat_u(g.version, sizeof g.version, *minor);
    vo_strlcat(g.version, sizeof g.version, ".");
    cat_u(g.version, sizeof g.version, HIWORD(ff->dwFileVersionLS));
    vo_strlcat(g.version, sizeof g.version, ".");
    cat_u(g.version, sizeof g.version, LOWORD(ff->dwFileVersionLS));
    vo_log_s("overlay: real Glide version ", g.version);
}

/* [section] <key_name>/<alt_name> -> virtual keys; *vk = 0 disables the hotkey. */
static void read_hotkey(const char *ini, const char *section, const char *key_name, const char *alt_name,
                        const char *def, int def_alt, int *vk, int *alt_vk)
{
    char key[16];
    DWORD n = GetPrivateProfileStringA(section, key_name, def, key, sizeof key, ini);

    *vk = n < sizeof key - 1 ? parse_key(key) : 0;
    *alt_vk = 0;
    if (*vk != 0) {
        UINT alt = GetPrivateProfileIntA(section, alt_name, def_alt, ini);

        /* 1 = either Alt key, 2 = left Alt only (Windows 9x may not tell them apart) */
        *alt_vk = alt == 1 ? VK_MENU : (alt == 2 ? VK_LMENU : 0);
    } else if (key[0] != '\0' && !(key[0] == 'N' || key[0] == 'n')) {
        vo_log_s("overlay: invalid key, hotkey disabled: ", key_name);
    }
}

/* [overlay] <key> = one of 'names'; returns its index, 0 (the default) if invalid. */
static int read_choice(const char *ini, const char *key, const char *const *names, int count)
{
    char t[16];
    DWORD n = GetPrivateProfileStringA("overlay", key, names[0], t, sizeof t, ini);
    int i;

    for (i = 0; n < sizeof t - 1 && i < count; i++) {
        unsigned len = 0;

        while (names[i][len] != '\0')
            len++;
        if (n == len && vo_ends_with_nocase(t, names[i]))  /* same length: equal */
            return i;
    }
    vo_log_s("overlay: invalid value, using the default for ", key);
    return 0;
}

static void read_style(const char *ini)
{
    static const char *const corners[] = { "tl", "tr", "bl", "br" };    /* VO_TOP_LEFT.. */
    static const char *const colors[] = {
        "white", "green", "yellow", "cyan", "orange", "magenta"
    };
    static const FxU32 rgb[] = {
        0xFFFFFFUL, 0x00FF00UL, 0xFFFF00UL, 0x00FFFFUL, 0xFF8000UL, 0xFF00FFUL
    };
    UINT v;

    v = GetPrivateProfileIntA("overlay", "size", 0, ini);
    g.style.size = (v >= 100 && v <= 400) ? (int)v : 0; /* out of range: automatic */
    g.style.corner = read_choice(ini, "corner", corners, 4);
    v = GetPrivateProfileIntA("overlay", "margin", 2, ini);
    g.style.margin = v <= 64 ? (int)v : 2;
    if (v > 64)
        vo_log("overlay: margin out of range (0..64), using 2");
    g.style.rgb = rgb[read_choice(ini, "color", colors, 6)];
    g.style.background = GetPrivateProfileIntA("overlay", "background", 1, ini) != 0;
}

/* The renderer that will be used, or R_AUTO when none works. */
static int init_renderer(int wanted)
{
    if (wanted != R_LFB) {
        if (vo_glide_init())
            return R_GLIDE;
        vo_log("overlay: the Glide renderer cannot start, trying the LFB one");
    }
    return vo_lfb_init() ? R_LFB : R_AUTO;
}

int vo_core_config(const char *ini)
{
    if (GetPrivateProfileIntA("overlay", "enabled", 1, ini) == 0) {
        vo_log("overlay: disabled in INI (pure pass-through)");
        return 0;
    }
    read_style(ini);
    g.show_fps = GetPrivateProfileIntA("overlay", "fps", 1, ini) != 0;
    g.show_frame = GetPrivateProfileIntA("overlay", "frametime", 1, ini) != 0;
    g.show_info = GetPrivateProfileIntA("overlay", "info", 0, ini) != 0;
    g.show_res = GetPrivateProfileIntA("overlay", "resolution", 0, ini) != 0;
    g.show_mem = GetPrivateProfileIntA("overlay", "memory", 0, ini) != 0;
    g.show_ram = GetPrivateProfileIntA("overlay", "ram", 0, ini) != 0;
    g.show_cpu = GetPrivateProfileIntA("overlay", "cpu", 0, ini) != 0;
    g.visible = GetPrivateProfileIntA("overlay", "start_visible", 1, ini) != 0;

    read_hotkey(ini, "overlay", "hotkey_key", "hotkey_alt", "R", 1, &g.hot_vk, &g.hot_alt_vk);
    read_hotkey(ini, "overlay", "ab_key", "ab_alt", "1", 0, &g.ab_vk, &g.ab_alt_vk);
    g.ab_shift = GetPrivateProfileIntA("overlay", "ab_shift", 1, ini) != 0;
    if (g.ab_vk != 0 && g.ab_vk == g.hot_vk && g.ab_alt_vk == g.hot_alt_vk && !g.ab_shift) {
        vo_log("overlay: ab_key is the same as hotkey_key, A/B disabled");
        g.ab_vk = 0;
    }
    read_hotkey(ini, "benchmark", "key", "alt", "F11", 1, &g.bench_vk, &g.bench_alt_vk);
    if (g.bench_vk != 0 && g.bench_vk == g.hot_vk && g.bench_alt_vk == g.hot_alt_vk) {
        vo_log("benchmark: its key is the same as hotkey_key, recording disabled");
        g.bench_vk = 0;
    }
    g.ab_last = AB_OFF;
    g.ab_seg_mode = AB_OFF;
    g.show_stats = GetPrivateProfileIntA("stats", "show", 0, ini) != 0;
    {
        UINT skip = GetPrivateProfileIntA("stats", "skip_seconds", 20, ini);

        if (skip > MAX_SKIP_S) {
            vo_log("stats: skip_seconds out of range (0..600), using 20");
            skip = 20;
        }
        g.skip_ms = skip * 1000UL;
    }
    g.hires = vo_clock_init();
    if (!g.hires) {
        vo_log("overlay: no high-resolution timer; worst frame, CPU/wait and A/B disabled");
        g.ab_vk = 0;
        g.bench_vk = 0;
    }

    return 1;
}

int vo_core_renderer(const char *ini)
{
    static const char *const renderers[] = { "auto", "glide", "lfb" };  /* R_AUTO.. */

    g.renderer = init_renderer(read_choice(ini, "renderer", renderers, 3));
    if (g.renderer == R_AUTO) {
        vo_log("overlay: no usable renderer; pass-through only");
        return 0;
    }
    vo_log_s("overlay: renderer ", g.renderer == R_GLIDE ? "glide" : "lfb");
    g.active = 1;
    vo_out_init(ini);
    vo_cpu_init();
    vo_log_s("cpu: ", vo_cpu_model());
    if (g.bench_vk != 0 && !vo_bench_init(ini))
        g.bench_vk = 0;
    return 1;
}
