/* voodoo-osd - on-screen stats. Hooks a handful of Glide 2.x exports:
 *   grBufferSwap          count frames, draw the text into the back buffer (LFB)
 *   grSstQueryHardware    remember board type, RAM and SLI flag reported to the game
 *   grSstSelect           remember which board is in use
 *   grSstWinOpen/Close    window state and screen size
 *   grTexDownload*        track the highest texture address written per TMU
 * A/B mode (Shift+1) switches between drawing and only measuring; see "A/B" below.
 * If a needed function is missing or the INI disables it, nothing is hooked. */
#include "vo.h"
#include <glide.h>

extern const unsigned char vo_font5x7[64][5];

typedef void   (FX_CALL *fn_swap)(int);
typedef FxBool (FX_CALL *fn_query)(GrHwConfiguration *);
typedef void   (FX_CALL *fn_select)(int);
typedef FxBool (FX_CALL *fn_winopen)(FxU32, GrScreenResolution_t, GrScreenRefresh_t,
                                     GrColorFormat_t, GrOriginLocation_t, int, int);
typedef void   (FX_CALL *fn_winclose)(void);
typedef void   (FX_CALL *fn_dlmip)(GrChipID_t, FxU32, FxU32, GrTexInfo *);
typedef void   (FX_CALL *fn_dllevel)(GrChipID_t, FxU32, GrLOD_t, GrLOD_t,
                                     GrAspectRatio_t, GrTextureFormat_t, FxU32, void *);
typedef FxU32  (FX_CALL *fn_memreq)(FxU32, GrTexInfo *);
typedef FxU32  (FX_CALL *fn_calc)(GrLOD_t, GrLOD_t, GrAspectRatio_t, GrTextureFormat_t);
typedef FxBool (FX_CALL *fn_lock)(GrLock_t, GrBuffer_t, GrLfbWriteMode_t,
                                  GrOriginLocation_t, FxBool, GrLfbInfo_t *);
typedef FxBool (FX_CALL *fn_unlock)(GrLock_t, GrBuffer_t);
typedef FxU32  (FX_CALL *fn_dim)(void);

#define MAX_LINES 8
#define LINE_CHARS 40
#define UPDATE_MS 500UL
#define MAX_LOCK_FAILURES 3
#define PAUSE_10 10000UL       /* A/B ignores gaps of 1 s or more (level loads, Alt+Tab) */

enum { AB_OFF = -1, AB_MEASURE = 0, AB_DRAWN = 1 };  /* what a frame did */

typedef struct {
    unsigned long frames, ms, ticks, worst10;   /* ticks: remainder below 1 ms */
} ab_acc_t;

static struct {
    fn_swap swap;
    fn_query query;
    fn_select select;
    fn_winopen winopen;
    fn_winclose winclose;
    fn_dlmip dlmip;
    fn_dllevel dllevel;
    fn_memreq memreq;
    fn_calc calc;
    fn_lock lock;
    fn_unlock unlock;
    fn_dim width;
    fn_dim height;

    int size;                  /* text size in percent of 5x7 pixels; 0 = auto */
    int show_fps, show_frame, show_info, show_res, show_mem, show_ram;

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

    /* frame timing (QueryPerformanceCounter, 32-bit math only) */
    unsigned long qpc_div;     /* counter units per 0.1 ms; 0 = unavailable */
    unsigned long qpc_ms;      /* counter units per ms (finer: used by A/B) */
    LARGE_INTEGER prev;
    int prev_ok;
    unsigned long win_worst10; /* worst frame in the current window, 0.1 ms */
    unsigned long show_worst10;
    unsigned long frame10;     /* average frame time, 0.1 ms */

    int refresh_hz;            /* 0 = unknown */
    unsigned long ram_total_mb, ram_used_mb;

    /* session summary for the log */
    unsigned long tot_frames, tot_ms, fps_min10, fps_max10, worst_all10;
    int summarized;

    GrHwConfiguration hw;
    int have_hw;
    int board;
    char version[24];

    int open;
    FxU32 w, h;
    unsigned long fb_used;     /* bytes taken by color + aux buffers */
    FxU32 tex_top[GLIDE_NUM_TMU];

    DWORD t0;
    unsigned long frames;
    unsigned long fps10;
    char line[MAX_LINES][LINE_CHARS];
    int nlines;
    int lock_failures;
} g;

/* ---- tiny text builders (bounded) ---- */

static void cat_u(char *d, unsigned sz, unsigned long v)
{
    char num[12];
    unsigned i = sizeof num - 1;

    num[i] = '\0';
    do {
        num[--i] = (char)('0' + (v % 10UL));
        v /= 10UL;
    } while (v != 0 && i > 0);
    vo_strlcat(d, sz, num + i);
}

static void cat_fixed1(char *d, unsigned sz, unsigned long v10)
{
    cat_u(d, sz, v10 / 10UL);
    vo_strlcat(d, sz, ".");
    cat_u(d, sz, v10 % 10UL);
}

static unsigned long bytes_to_tenths_mb(unsigned long b)
{
    return (b / 1024UL * 10UL + 512UL) / 1024UL; /* rounded, no overflow for < 400 MB */
}

/* ---- statistics text ---- */

static const char *board_name(GrSstType t)
{
    switch (t) {
    case GR_SSTTYPE_VOODOO:  return "VOODOO";
    case GR_SSTTYPE_SST96:   return "VOODOO RUSH";
    case GR_SSTTYPE_AT3D:    return "AT3D";
    case GR_SSTTYPE_Voodoo2: return "VOODOO2";
    default:                 return "UNKNOWN";
    }
}

static void tex_and_fb_ram(int *fb_mb, int *tex_mb)
{
    int b = g.board;

    *fb_mb = 0;
    *tex_mb = 0;
    if (!g.have_hw || b < 0 || b >= g.hw.num_sst || b >= MAX_NUM_SST)
        return;
    switch (g.hw.SSTs[b].type) {
    case GR_SSTTYPE_VOODOO:
    case GR_SSTTYPE_Voodoo2: {
        const GrVoodooConfig_t *v = &g.hw.SSTs[b].sstBoard.VoodooConfig;
        int i;

        *fb_mb = v->fbRam;
        for (i = 0; i < v->nTexelfx && i < GLIDE_NUM_TMU; i++)
            *tex_mb += v->tmuConfig[i].tmuRam;
        break;
    }
    case GR_SSTTYPE_SST96: {
        const GrSst96Config_t *v = &g.hw.SSTs[b].sstBoard.SST96Config;

        *fb_mb = v->fbRam;
        *tex_mb = v->tmuConfig.tmuRam;
        break;
    }
    default:
        break;
    }
}

/* In SLI each board renders alternate scan lines, so it holds only half of the buffers. */
static unsigned long fb_used_per_board(void)
{
    int b = g.board;
    unsigned long used = g.fb_used;

    if (g.have_hw && b >= 0 && b < g.hw.num_sst && b < MAX_NUM_SST &&
        (g.hw.SSTs[b].type == GR_SSTTYPE_VOODOO || g.hw.SSTs[b].type == GR_SSTTYPE_Voodoo2) &&
        g.hw.SSTs[b].sstBoard.VoodooConfig.sliDetect)
        used = (used + 1UL) / 2UL;
    return used;
}

static void add_line(const char *s)
{
    if (g.nlines < MAX_LINES)
        vo_strlcpy(g.line[g.nlines++], LINE_CHARS, s);
}

static int refresh_to_hz(GrScreenRefresh_t r)
{
    static const unsigned char hz[9] = { 60, 70, 72, 75, 80, 90, 100, 85, 120 };

    return (r >= 0 && r < 9) ? hz[r] : 0;
}

static void build_lines(void)
{
    int b = g.board;
    char t[LINE_CHARS];

    g.nlines = 0;
    if (g.show_fps) {
        vo_strlcpy(t, sizeof t, "FPS ");
        cat_fixed1(t, sizeof t, g.fps10);
        add_line(t);
    }
    if (g.show_frame) {
        vo_strlcpy(t, sizeof t, "FRAME ");
        cat_fixed1(t, sizeof t, g.frame10);
        if (g.qpc_div != 0) {
            vo_strlcat(t, sizeof t, " MAX ");
            cat_fixed1(t, sizeof t, g.show_worst10 > 99999UL ? 99999UL : g.show_worst10);
        }
        vo_strlcat(t, sizeof t, " MS");
        add_line(t);
    }
    if (g.show_info) {
        vo_strlcpy(t, sizeof t, "GLIDE ");
        vo_strlcat(t, sizeof t, g.version[0] != '\0' ? g.version : "2.X");
        add_line(t);
        if (g.have_hw && b >= 0 && b < g.hw.num_sst && b < MAX_NUM_SST) {
            GrSstType ty = g.hw.SSTs[b].type;
            int fb, tex;
            int sli = (ty == GR_SSTTYPE_VOODOO || ty == GR_SSTTYPE_Voodoo2) &&
                      g.hw.SSTs[b].sstBoard.VoodooConfig.sliDetect;

            /* SLI = two boards acting as one: "2X VOODOO2 12MB SLI" (memory is per board) */
            vo_strlcpy(t, sizeof t, sli ? "2X " : "");
            vo_strlcat(t, sizeof t, board_name(ty));
            tex_and_fb_ram(&fb, &tex);
            if (fb + tex > 0) {      /* total on-board memory: tells 8 MB from 12 MB cards */
                vo_strlcat(t, sizeof t, " ");
                cat_u(t, sizeof t, (unsigned long)(fb + tex));
                vo_strlcat(t, sizeof t, "MB");
            }
            if (ty == GR_SSTTYPE_VOODOO || ty == GR_SSTTYPE_Voodoo2)
                vo_strlcat(t, sizeof t, sli ? " SLI" : " SLI OFF");
            add_line(t);
        }
    }
    if (g.show_res && g.w != 0 && g.h != 0) {
        vo_strlcpy(t, sizeof t, "");
        cat_u(t, sizeof t, g.w);
        vo_strlcat(t, sizeof t, "X");
        cat_u(t, sizeof t, g.h);
        if (g.refresh_hz > 0) {
            vo_strlcat(t, sizeof t, " ");
            cat_u(t, sizeof t, (unsigned long)g.refresh_hz);
            vo_strlcat(t, sizeof t, "HZ");
        }
        add_line(t);
    }
    if (g.show_mem) {
        int fb, tex, i;
        unsigned long used = 0;

        for (i = 0; i < GLIDE_NUM_TMU; i++)
            used += g.tex_top[i];
        tex_and_fb_ram(&fb, &tex);
        vo_strlcpy(t, sizeof t, "TEX ");
        cat_fixed1(t, sizeof t, bytes_to_tenths_mb(used));
        if (tex > 0) {
            vo_strlcat(t, sizeof t, "/");
            cat_u(t, sizeof t, (unsigned long)tex);
        }
        vo_strlcat(t, sizeof t, "MB");
        if (g.fb_used > 0 || fb > 0) {
            vo_strlcat(t, sizeof t, " FB ");
            cat_fixed1(t, sizeof t, bytes_to_tenths_mb(fb_used_per_board()));
            if (fb > 0) {
                vo_strlcat(t, sizeof t, "/");
                cat_u(t, sizeof t, (unsigned long)fb);
            }
            vo_strlcat(t, sizeof t, "MB");
        }
        add_line(t);
    }
    if (g.show_ram && g.ram_total_mb != 0) {
        vo_strlcpy(t, sizeof t, "RAM ");
        cat_u(t, sizeof t, g.ram_used_mb);
        vo_strlcat(t, sizeof t, "/");
        cat_u(t, sizeof t, g.ram_total_mb);
        vo_strlcat(t, sizeof t, "MB");
        add_line(t);
    }
}

/* ---- drawing (RGB565 into the locked back buffer) ---- */

typedef struct {
    char *base;
    FxU32 stride;
    FxU32 w, h;
    int flip;      /* origin is lower left */
    int pct;       /* text size in percent */
} surface_t;

static void put_px(const surface_t *s, FxU32 x, FxU32 y, unsigned short c)
{
    FxU32 row;

    if (x >= s->w || y >= s->h)
        return;
    row = s->flip ? s->h - 1 - y : y;
    *(unsigned short *)(s->base + row * s->stride + x * 2) = c;
}

static void fill(const surface_t *s, int xa, int xb, int ya, int yb, unsigned short c)
{
    int x, y;

    for (y = ya; y < yb; y++)
        for (x = xa; x < xb; x++)
            put_px(s, (FxU32)x, (FxU32)y, c);
}

/* Glyph pixel (col,row) covers [col*pct/100, (col+1)*pct/100) screen pixels, so any
 * size >= 100% works (nearest neighbour) and spacing stays even. */
static void draw_string(const surface_t *s, int x0, int y0, const char *str,
                        unsigned short color)
{
    int ci, col, row;

    for (ci = 0; str[ci] != '\0'; ci++) {
        unsigned char ch = (unsigned char)str[ci];
        const unsigned char *gl;

        if (ch >= 'a' && ch <= 'z')
            ch = (unsigned char)(ch - 'a' + 'A');
        if (ch < 0x20 || ch > 0x5F)
            ch = '?';
        gl = vo_font5x7[ch - 0x20];
        for (col = 0; col < 5; col++) {
            int xa = x0 + (ci * 6 + col) * s->pct / 100;
            int xb = x0 + (ci * 6 + col + 1) * s->pct / 100;

            for (row = 0; row < 7; row++) {
                if (((gl[col] >> row) & 1) == 0)
                    continue;
                fill(s, xa, xb, y0 + row * s->pct / 100, y0 + (row + 1) * s->pct / 100,
                     color);
            }
        }
    }
}

static void draw_all(const surface_t *s)
{
    int pass, i;

    for (pass = 0; pass < 2; pass++) {
        int off = pass == 0 ? 1 : 0;

        for (i = 0; i < g.nlines; i++)
            draw_string(s, 2 + off, 2 + off + i * 9 * s->pct / 100, g.line[i],
                        pass == 0 ? (unsigned short)0x0000 : (unsigned short)0xFFFF);
    }
}

static void draw_overlay(void)
{
    GrLfbInfo_t info;
    surface_t s;

    if (g.nlines == 0 || g.w == 0 || g.h == 0 || g.lock_failures >= MAX_LOCK_FAILURES)
        return;
    info.size = sizeof info;
    if (!g.lock(GR_LFB_WRITE_ONLY | GR_LFB_IDLE, GR_BUFFER_BACKBUFFER,
                GR_LFBWRITEMODE_565, GR_ORIGIN_ANY, FXFALSE, &info)) {
        if (++g.lock_failures >= MAX_LOCK_FAILURES)
            vo_log("overlay disabled: cannot lock the back buffer");
        return;
    }
    if (info.lfbPtr != NULL && info.writeMode == GR_LFBWRITEMODE_565) {
        s.base = (char *)info.lfbPtr;
        s.stride = info.strideInBytes;
        s.w = g.w;
        s.h = g.h;
        s.flip = info.origin == GR_ORIGIN_LOWER_LEFT;
        s.pct = g.size != 0 ? g.size : 100;
        draw_all(&s);
    }
    g.unlock(GR_LFB_WRITE_ONLY, GR_BUFFER_BACKBUFFER);
}

/* ---- A/B: what does drawing cost? ----
 * The time from one grBufferSwap to the next belongs to what the earlier one did
 * (drew or not). A segment is a run of frames in the same mode. */

static void cat_fixed2(char *d, unsigned sz, unsigned long v100)
{
    cat_u(d, sz, v100 / 100UL);
    vo_strlcat(d, sz, ".");
    cat_u(d, sz, v100 / 10UL % 10UL);
    cat_u(d, sz, v100 % 10UL);
}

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
    a->frames = a->ms = a->ticks = a->worst10 = 0;
}

static unsigned long ab_ticks_to_t10(unsigned long ticks)   /* 0.1 ms, no overflow */
{
    return ticks / g.qpc_ms * 10UL + ticks % g.qpc_ms * 10UL / g.qpc_ms;
}

static void ab_add(ab_acc_t *a, unsigned long ticks, unsigned long t10)
{
    a->frames++;
    a->ticks += ticks;
    a->ms += a->ticks / g.qpc_ms;
    a->ticks %= g.qpc_ms;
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

/* ---- hooks ---- */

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

static void poll_hotkeys(DWORD now)
{
    if (now - g.hot_last < 30UL)
        return;
    g.hot_last = now;
    if (key_pressed(g.hot_vk, g.hot_alt_vk, 0, &g.hot_down))
        g.visible = !g.visible;
    if (key_pressed(g.ab_vk, g.ab_alt_vk, g.ab_shift, &g.ab_down)) {
        g.measure_only = !g.measure_only;
        g.ab_used = 1;
    }
}

/* Records the frame that just ended. */
static void note_frame_time(void)
{
    LARGE_INTEGER q;

    if (g.qpc_div == 0 || !QueryPerformanceCounter(&q))
        return;
    if (g.prev_ok) {
        unsigned long ticks = (unsigned long)(q.LowPart - g.prev.LowPart);
        unsigned long t10 = ticks / g.qpc_div;

        if (t10 > g.win_worst10)
            g.win_worst10 = t10;
        if (g.ab_vk != 0 && g.ab_last != AB_OFF) {
            unsigned long ab10 = ab_ticks_to_t10(ticks);

            if (ab10 < PAUSE_10) {
                ab_add(&g.ab_seg, ticks, ab10);
                ab_add(&g.ab_tot[g.ab_last], ticks, ab10);
            }
        }
    }
    g.prev = q;
    g.prev_ok = 1;
}

static void update_window(DWORD now, DWORD el)
{
    MEMORYSTATUS ms;

    g.fps10 = g.frames * 10000UL / el;
    g.frame10 = el * 10UL / g.frames;
    g.show_worst10 = g.win_worst10;
    if (g.fps10 < g.fps_min10)
        g.fps_min10 = g.fps10;
    if (g.fps10 > g.fps_max10)
        g.fps_max10 = g.fps10;
    if (g.win_worst10 > g.worst_all10)
        g.worst_all10 = g.win_worst10;
    g.tot_frames += g.frames;
    g.tot_ms += el;
    g.frames = 0;
    g.win_worst10 = 0;
    g.t0 = now;
    if (g.show_ram) {
        ms.dwLength = sizeof ms;
        GlobalMemoryStatus(&ms);
        g.ram_total_mb = ms.dwTotalPhys >> 20;
        g.ram_used_mb = ms.dwTotalPhys > ms.dwAvailPhys
                        ? (ms.dwTotalPhys - ms.dwAvailPhys) >> 20 : 0;
    }
    build_lines();
}

static void FX_CALL hk_swap(int interval)
{
    if (g.open) {
        DWORD now = GetTickCount();
        DWORD el = now - g.t0;
        int draw;

        g.frames++;
        note_frame_time();
        poll_hotkeys(now);
        if (el >= UPDATE_MS)
            update_window(now, el);
        draw = g.visible && !g.measure_only && g.lock_failures < MAX_LOCK_FAILURES;
        if (g.ab_vk != 0 && g.nlines != 0) {    /* no text yet: nothing to compare */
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
            draw_overlay();
    }
    g.swap(interval);
}

static FxBool FX_CALL hk_query(GrHwConfiguration *hw)
{
    FxBool r = g.query(hw);

    if (r && hw != NULL) {
        const unsigned char *src = (const unsigned char *)hw;
        unsigned char *dst = (unsigned char *)&g.hw;
        unsigned i;

        for (i = 0; i < sizeof g.hw; i++)
            dst[i] = src[i];
        g.have_hw = 1;
    }
    return r;
}

static void FX_CALL hk_select(int which)
{
    g.board = which;
    g.select(which);
}

static FxBool FX_CALL hk_winopen(FxU32 hwnd, GrScreenResolution_t res,
                                 GrScreenRefresh_t refresh, GrColorFormat_t cf,
                                 GrOriginLocation_t origin, int ncol, int naux)
{
    FxBool r = g.winopen(hwnd, res, refresh, cf, origin, ncol, naux);

    if (r) {
        int i;

        g.w = g.width != NULL ? g.width() : 0;
        g.h = g.height != NULL ? g.height() : 0;
        for (i = 0; i < GLIDE_NUM_TMU; i++)
            g.tex_top[i] = 0;
        g.frames = 0;
        g.t0 = GetTickCount();
        g.fb_used = (unsigned long)g.w * g.h * 2UL *
                    (unsigned long)((ncol > 0 ? ncol : 0) + (naux > 0 ? naux : 0));
        g.refresh_hz = refresh_to_hz(refresh);
        g.prev_ok = 0;
        g.win_worst10 = 0;
        g.nlines = 0;
        g.ab_last = AB_OFF;
        g.open = 1;
        vo_log_n("overlay: window open, width ", g.w);
        vo_log_n("overlay: window open, height ", g.h);
    }
    return r;
}

static void log_fixed(const char *msg, unsigned long v10)
{
    char t[LINE_CHARS];

    vo_strlcpy(t, sizeof t, "");
    cat_fixed1(t, sizeof t, v10);
    vo_log_s(msg, t);
}

/* Written once per session: a few integer divisions and three log lines. */
static void log_summary(void)
{
    unsigned long f = g.tot_frames, m = g.tot_ms;

    if (g.summarized || f == 0 || m < 1000UL)
        return;
    g.summarized = 1;
    vo_log_n("session seconds: ", m / 1000UL);
    vo_log_n("session frames: ", f);
    while (f > 400000UL) {      /* keep f * 10000 inside 32 bits, no 64-bit math */
        f /= 2;
        m /= 2;
    }
    log_fixed("session fps average: ", f * 10000UL / m);
    log_fixed("session fps min (500 ms window): ", g.fps_min10);
    log_fixed("session fps max (500 ms window): ", g.fps_max10);
    if (g.qpc_div != 0)
        log_fixed("session worst frame ms: ", g.worst_all10);
}

void vo_overlay_shutdown(void)
{
    if (g.swap != NULL) {
        ab_finish();
        log_summary();
    }
}

static void FX_CALL hk_winclose(void)
{
    ab_finish();
    log_summary();
    g.open = 0;
    g.winclose();
}

static void note_tex(GrChipID_t tmu, FxU32 end)
{
    if (tmu >= 0 && tmu < GLIDE_NUM_TMU && end > g.tex_top[tmu])
        g.tex_top[tmu] = end;
}

static void FX_CALL hk_dlmip(GrChipID_t tmu, FxU32 start, FxU32 even_odd, GrTexInfo *info)
{
    g.dlmip(tmu, start, even_odd, info);
    if (info != NULL)
        note_tex(tmu, start + g.memreq(even_odd, info));
}

static void FX_CALL hk_dllevel(GrChipID_t tmu, FxU32 start, GrLOD_t this_lod,
                               GrLOD_t large_lod, GrAspectRatio_t aspect,
                               GrTextureFormat_t fmt, FxU32 even_odd, void *data)
{
    g.dllevel(tmu, start, this_lod, large_lod, aspect, fmt, even_odd, data);
    note_tex(tmu, start + g.calc(this_lod, this_lod, aspect, fmt));
}

/* ---- setup ---- */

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

static void read_version(const char *path)
{
    static char buf[2048];
    DWORD dummy = 0, n;
    VS_FIXEDFILEINFO *ff = NULL;
    UINT len = 0;

    n = GetFileVersionInfoSizeA((LPSTR)path, &dummy);
    if (n == 0 || n > sizeof buf)
        return;
    if (!GetFileVersionInfoA((LPSTR)path, 0, n, buf))
        return;
    if (!VerQueryValueA(buf, "\\", (LPVOID *)&ff, &len) || ff == NULL ||
        len < sizeof *ff || ff->dwSignature != 0xFEEF04BDUL)
        return;
    g.version[0] = '\0';
    cat_u(g.version, sizeof g.version, HIWORD(ff->dwFileVersionMS));
    vo_strlcat(g.version, sizeof g.version, ".");
    cat_u(g.version, sizeof g.version, LOWORD(ff->dwFileVersionMS));
    vo_strlcat(g.version, sizeof g.version, ".");
    cat_u(g.version, sizeof g.version, HIWORD(ff->dwFileVersionLS));
    vo_strlcat(g.version, sizeof g.version, ".");
    cat_u(g.version, sizeof g.version, LOWORD(ff->dwFileVersionLS));
}

/* [overlay] <key_name>/<alt_name> -> virtual keys; *vk = 0 disables the hotkey. */
static void read_hotkey(const char *ini, const char *key_name, const char *alt_name,
                        const char *def, int def_alt, int *vk, int *alt_vk)
{
    char key[16];
    DWORD n = GetPrivateProfileStringA("overlay", key_name, def, key, sizeof key, ini);

    *vk = n < sizeof key - 1 ? parse_key(key) : 0;
    *alt_vk = 0;
    if (*vk != 0) {
        UINT alt = GetPrivateProfileIntA("overlay", alt_name, def_alt, ini);

        /* 1 = either Alt key, 2 = left Alt only (Windows 9x may not tell them apart) */
        *alt_vk = alt == 1 ? VK_MENU : (alt == 2 ? VK_LMENU : 0);
    } else if (key[0] != '\0' && !(key[0] == 'N' || key[0] == 'n')) {
        vo_log_s("overlay: invalid key, hotkey disabled: ", key_name);
    }
}

void vo_overlay_init(const char *ini, const char *real_dll_path)
{
    UINT v;

    if (GetPrivateProfileIntA("overlay", "enabled", 1, ini) == 0) {
        vo_log("overlay: disabled in INI (pure pass-through)");
        return;
    }
    v = GetPrivateProfileIntA("overlay", "size", 0, ini);
    g.size = (v >= 100 && v <= 400) ? (int)v : 0; /* out of range: automatic */
    g.show_fps = GetPrivateProfileIntA("overlay", "fps", 1, ini) != 0;
    g.show_frame = GetPrivateProfileIntA("overlay", "frametime", 1, ini) != 0;
    g.show_info = GetPrivateProfileIntA("overlay", "info", 1, ini) != 0;
    g.show_res = GetPrivateProfileIntA("overlay", "resolution", 1, ini) != 0;
    g.show_mem = GetPrivateProfileIntA("overlay", "memory", 1, ini) != 0;
    g.show_ram = GetPrivateProfileIntA("overlay", "ram", 1, ini) != 0;
    g.visible = GetPrivateProfileIntA("overlay", "start_visible", 1, ini) != 0;

    read_hotkey(ini, "hotkey_key", "hotkey_alt", "R", 1, &g.hot_vk, &g.hot_alt_vk);
    read_hotkey(ini, "ab_key", "ab_alt", "1", 0, &g.ab_vk, &g.ab_alt_vk);
    g.ab_shift = GetPrivateProfileIntA("overlay", "ab_shift", 1, ini) != 0;
    if (g.ab_vk != 0 && g.ab_vk == g.hot_vk && g.ab_alt_vk == g.hot_alt_vk && !g.ab_shift) {
        vo_log("overlay: ab_key is the same as hotkey_key, A/B disabled");
        g.ab_vk = 0;
    }
    g.ab_last = AB_OFF;
    g.ab_seg_mode = AB_OFF;
    g.fps_min10 = 0xFFFFFFFFUL;
    {
        LARGE_INTEGER f;

        if (QueryPerformanceFrequency(&f) && f.HighPart == 0) {
            g.qpc_div = f.LowPart / 10000UL;   /* counter units per 0.1 ms */
            g.qpc_ms = f.LowPart / 1000UL;
        }
        if (g.qpc_div == 0)
            vo_log("overlay: no usable high-resolution timer; worst frame and A/B disabled");
    }
    if (g.qpc_div == 0)
        g.ab_vk = 0;

    g.swap = (fn_swap)vo_real_proc("_grBufferSwap@4");
    g.query = (fn_query)vo_real_proc("_grSstQueryHardware@4");
    g.select = (fn_select)vo_real_proc("_grSstSelect@4");
    g.winopen = (fn_winopen)vo_real_proc("_grSstWinOpen@28");
    g.winclose = (fn_winclose)vo_real_proc("_grSstWinClose@0");
    g.dlmip = (fn_dlmip)vo_real_proc("_grTexDownloadMipMap@16");
    g.dllevel = (fn_dllevel)vo_real_proc("_grTexDownloadMipMapLevel@32");
    g.memreq = (fn_memreq)vo_real_proc("_grTexTextureMemRequired@8");
    g.calc = (fn_calc)vo_real_proc("_grTexCalcMemRequired@16");
    g.lock = (fn_lock)vo_real_proc("_grLfbLock@24");
    g.unlock = (fn_unlock)vo_real_proc("_grLfbUnlock@8");
    g.width = (fn_dim)vo_real_proc("_grSstScreenWidth@0");
    g.height = (fn_dim)vo_real_proc("_grSstScreenHeight@0");

    if (g.swap == NULL || g.lock == NULL || g.unlock == NULL ||
        g.winopen == NULL || g.winclose == NULL || g.query == NULL ||
        g.select == NULL || g.dlmip == NULL || g.dllevel == NULL ||
        g.memreq == NULL || g.calc == NULL || g.width == NULL || g.height == NULL) {
        vo_log("overlay: the real glide2x.dll lacks a needed export; pass-through only");
        return;
    }
    read_version(real_dll_path);
    vo_log_s("overlay: real Glide version ", g.version);

    if (vo_install("_grBufferSwap@4", (void *)hk_swap) &&
        vo_install("_grSstQueryHardware@4", (void *)hk_query) &&
        vo_install("_grSstSelect@4", (void *)hk_select) &&
        vo_install("_grSstWinOpen@28", (void *)hk_winopen) &&
        vo_install("_grSstWinClose@0", (void *)hk_winclose) &&
        vo_install("_grTexDownloadMipMap@16", (void *)hk_dlmip) &&
        vo_install("_grTexDownloadMipMapLevel@32", (void *)hk_dllevel))
        vo_log("overlay: hooks installed");
    else
        vo_log("overlay: failed to install hooks");
}
