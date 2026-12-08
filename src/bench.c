/* voodoo-osd - benchmark recording. Idle -> countdown -> recording; the frame
 * times are written as a Fraps style CSV plus a text summary when it ends. */
#include "vo_bench.h"
#include "vo_out.h"
#include "vo_stats.h"

#define MIN_FRAMES 1000U
#define MAX_FRAMES 500000U      /* 2 MB of buffer, a CSV of about 10 MB */
#define DEF_FRAMES 100000U
#define MAX_FILES 999U
#define DEF_FILES 100U
#define NOTICE_MS 3000UL
#define LONGEST_US 600000000UL  /* a frame is cut here, so totals cannot wrap */

enum { IDLE, COUNTDOWN, RECORDING };

static struct {
    unsigned long *us;          /* the buffer; NULL = recording unavailable */
    unsigned long size, n;
    unsigned max_files;
    int state;
    DWORD since;                /* key press, then start of the recording */
    SYSTEMTIME when;
    vo_bench_info info;
    vo_stats stats;
    vo_total time, cpu, wait;
    unsigned long splits, pauses;
    unsigned long load_sum, loads;
    int full;
    const char *notice;
    DWORD notice_at;
} b;

/* the file being written */
static struct {
    HANDLE h;
    unsigned len;
    int ok;
    char buf[4096];
} out;

int vo_bench_init(const char *ini)
{
    UINT v;
    unsigned long i;

    b.state = IDLE;
    b.notice = NULL;
    v = GetPrivateProfileIntA("benchmark", "max_files", DEF_FILES, ini);
    if (v < 1 || v > MAX_FILES) {
        vo_log("benchmark: max_files out of range (1..999), using 100");
        v = DEF_FILES;
    }
    b.max_files = v;
    v = GetPrivateProfileIntA("benchmark", "max_frames", DEF_FRAMES, ini);
    if (v < MIN_FRAMES || v > MAX_FRAMES) {
        vo_log("benchmark: max_frames out of range (1000..500000), using 100000");
        v = DEF_FRAMES;
    }
    b.size = v;
    /* called once per process: games may restart Glide, not the DLL */
    b.us = (unsigned long *)VirtualAlloc(NULL, b.size * sizeof *b.us,
                                         MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE);
    if (b.us == NULL) {
        vo_log("benchmark: no memory for the buffer, recording disabled");
        return 0;
    }
    for (i = 0; i < b.size; i += 1024UL)    /* take the page faults now */
        b.us[i] = 0;
    return 1;
}

static void notice(DWORD now, const char *text)
{
    b.notice = text;
    b.notice_at = now;
}

/* ---- writing ---- */

static void flush(void)
{
    DWORD done = 0;

    if (out.ok && out.len != 0 &&
        (!WriteFile(out.h, out.buf, out.len, &done, NULL) || done != out.len))
        out.ok = 0;
    out.len = 0;
}

static void put(const char *s)
{
    while (*s != '\0') {
        if (out.len == sizeof out.buf)
            flush();
        out.buf[out.len++] = *s++;
    }
}

static void put_line(const char *label, const char *value)
{
    put(label);
    put(value);
    put("\r\n");
}

static void put_num(const char *label, unsigned long v, int decimals)
{
    char t[24];

    t[0] = '\0';
    vo_cat_dec(t, sizeof t, v, decimals);
    put_line(label, t);
}

static void write_csv(void)
{
    vo_total t;
    unsigned long i;
    char num[40];

    put("Frame, Time (ms)\r\n");
    t.ms = t.us = 0;
    for (i = 0; i <= b.n && out.ok; i++) {
        if (i != 0)
            vo_total_add(&t, b.us[i - 1]);
        num[0] = '\0';
        vo_cat_dec(num, sizeof num, i + 1UL, 0);
        vo_strlcat(num, sizeof num, ", ");
        vo_cat_dec(num, sizeof num, t.ms, 0);
        vo_strlcat(num, sizeof num, t.us < 10UL ? ".00" : (t.us < 100UL ? ".0" : "."));
        vo_cat_dec(num, sizeof num, t.us, 0);
        put_line("", num);
    }
}

static void put_date(void)
{
    static const char sep[] = { '-', '-', ' ', ':', ':', '\0' };
    unsigned v[6];
    char t[24];
    int i;

    v[0] = b.when.wYear;
    v[1] = b.when.wMonth;
    v[2] = b.when.wDay;
    v[3] = b.when.wHour;
    v[4] = b.when.wMinute;
    v[5] = b.when.wSecond;
    t[0] = '\0';
    for (i = 0; i < 6; i++) {
        char s[2];

        if (v[i] < 10U)
            vo_strlcat(t, sizeof t, "0");
        vo_cat_dec(t, sizeof t, v[i], 0);
        s[0] = sep[i];
        s[1] = '\0';
        vo_strlcat(t, sizeof t, s);
    }
    put_line("Date: ", t);
}

static void put_os(void)
{
    OSVERSIONINFOA os;
    char t[48];
    int nt;

    os.dwOSVersionInfoSize = sizeof os;
    if (!GetVersionExA(&os))
        return;
    nt = os.dwPlatformId == VER_PLATFORM_WIN32_NT;
    vo_strlcpy(t, sizeof t, nt ? "Windows NT " : "Windows ");
    vo_cat_dec(t, sizeof t, os.dwMajorVersion, 0);
    vo_strlcat(t, sizeof t, ".");
    vo_cat_dec(t, sizeof t, os.dwMinorVersion, 0);
    vo_strlcat(t, sizeof t, ".");
    /* Windows 9x repeats the version in the high half of the build number */
    vo_cat_dec(t, sizeof t, nt ? os.dwBuildNumber : os.dwBuildNumber & 0xFFFFUL, 0);
    put_line("OS: ", t);
}

static void write_summary(void)
{
    const vo_stats *s = &b.stats;
    char exe[40];

    vo_out_exe(exe, sizeof exe);
    put("voodoo-osd benchmark\r\n");
    put_line("Game: ", exe);
    put_date();
    put_line("Glide: ", b.info.glide);
    put_line("Card: ", b.info.card);
    put_line("Resolution: ", b.info.mode);
    put_line("CPU: ", b.info.cpu);
    put_os();
    put_num("Duration (s): ", b.time.ms, 3);
    put_num("Frames: ", b.n, 0);
    put_num("FPS average: ", vo_stats_fps10(s), 1);
    put_num("Frame ms average: ", (vo_stats_frame_us(s) + 5UL) / 10UL, 2);
    put_num("FPS 1% low: ", vo_stats_low10(s, 100UL), 1);
    put_num("FPS 0.1% low: ", vo_stats_low10(s, 1000UL), 1);
    if (s->seconds) {
        put_num("FPS best second: ", s->best10, 1);
        put_num("FPS worst second: ", s->low_sec10, 1);
    }
    put_num("Worst frame ms: ", s->worst_us / 100UL, 1);
    if (b.loads != 0)
        put_num("CPU load percent: ", b.load_sum / b.loads, 0);
    if (b.splits != 0) {
        put_num("CPU ms average: ", (vo_muldiv(b.cpu.ms, 1000UL, b.splits) + 5UL) / 10UL, 2);
        put_num("Swap wait ms average: ",
                (vo_muldiv(b.wait.ms, 1000UL, b.splits) + 5UL) / 10UL, 2);
    }
    if (b.pauses != 0)
        put_num("Pauses of 1 s or more, left out of the figures above: ", b.pauses, 0);
    if (b.full)
        put("The recording ended because the buffer was full (max_frames).\r\n");
}

/* Creates one file, fills it with 'body' and removes it if that failed. */
static int write_file(const char *tag, const char *ext, unsigned long need, void (*body)(void))
{
    char path[MAX_PATH];

    out.h = vo_out_create(VO_OUT_BENCHMARKS, &b.when, tag, ext, need, path, sizeof path);
    if (out.h == INVALID_HANDLE_VALUE)
        return 0;
    out.len = 0;
    out.ok = 1;
    body();
    flush();
    if (!CloseHandle(out.h))
        out.ok = 0;
    if (!out.ok) {
        vo_log_s("benchmark: write failed, removing ", path);
        if (!DeleteFileA(path))
            vo_log_s("benchmark: could not remove ", path);
        return 0;
    }
    vo_log_s("benchmark: saved ", path);
    return 1;
}

static void save(DWORD now)
{
    int ok = 0;

    if (vo_out_count(VO_OUT_BENCHMARKS, "*_frametimes*.csv") >= b.max_files)
        vo_log("benchmark: not saved, the folder already holds max_files recordings");
    else
        ok = write_file("_frametimes", "csv", (b.n + 1UL) * 24UL + 32UL, write_csv) &&
             write_file("_summary", "txt", 2048UL, write_summary);
    notice(now, ok ? "BENCH SAVED" : "BENCH NOT SAVED");
}

/* ---- recording ---- */

int vo_bench_stop(DWORD now)
{
    int had = b.state == RECORDING && b.n != 0;

    b.state = IDLE;
    if (had)
        save(now);
    return had;
}

int vo_bench_key(DWORD now, const vo_bench_info *info)
{
    if (b.us == NULL)
        return 0;
    if (b.state != IDLE)
        return vo_bench_stop(now);
    if (vo_out_dir(VO_OUT_BENCHMARKS)[0] == '\0') {
        notice(now, "BENCH NOT SAVED");
        return 0;
    }
    b.info = *info;
    b.state = COUNTDOWN;
    b.since = now;
    b.notice = NULL;
    return 0;
}

static void begin(DWORD now)
{
    b.state = RECORDING;
    b.since = now;
    b.n = b.splits = b.pauses = 0;
    b.load_sum = b.loads = 0;
    b.full = 0;
    b.time.ms = b.time.us = 0;
    b.cpu.ms = b.cpu.us = 0;
    b.wait.ms = b.wait.us = 0;
    vo_stats_reset(&b.stats);
    GetLocalTime(&b.when);
}

int vo_bench_frame(DWORD now, unsigned long us)
{
    if (b.state == COUNTDOWN) {
        if (now - b.since >= VO_BENCH_DELAY_MS)
            begin(now);     /* the frame that ends here is not kept */
        return 0;
    }
    if (b.state != RECORDING)
        return 0;
    if (us > LONGEST_US)
        us = LONGEST_US;
    b.us[b.n++] = us;
    vo_total_add(&b.time, us);
    if (us >= VO_PAUSE_US)
        b.pauses++;
    vo_stats_add(&b.stats, us);
    if (b.n < b.size)
        return 0;
    b.full = 1;
    return vo_bench_stop(now);
}

void vo_bench_split(unsigned long cpu_us, unsigned long wait_us)
{
    if (b.state != RECORDING || cpu_us >= VO_PAUSE_US || wait_us >= VO_PAUSE_US)
        return;
    b.splits++;
    vo_total_add(&b.cpu, cpu_us);
    vo_total_add(&b.wait, wait_us);
}

void vo_bench_load(int percent)
{
    if (b.state != RECORDING || percent < 0 || percent > 100)
        return;
    b.load_sum += (unsigned long)percent;
    b.loads++;
}

int vo_bench_status(DWORD now, char *text, unsigned size)
{
    if (b.state == COUNTDOWN) {
        unsigned long left = now - b.since < VO_BENCH_DELAY_MS
                             ? VO_BENCH_DELAY_MS - (now - b.since) : 0;

        vo_strlcpy(text, size, "REC IN ");
        vo_cat_dec(text, size, (left + 999UL) / 1000UL, 0);
        return 1;
    }
    if (b.state == RECORDING) {
        unsigned long s = (now - b.since) / 1000UL;

        vo_strlcpy(text, size, "REC ");
        vo_cat_dec(text, size, s / 60UL, 0);
        vo_strlcat(text, size, s % 60UL < 10UL ? ":0" : ":");
        vo_cat_dec(text, size, s % 60UL, 0);
        return 1;
    }
    if (b.notice != NULL && now - b.notice_at < NOTICE_MS) {
        vo_strlcpy(text, size, b.notice);
        return 1;
    }
    b.notice = NULL;
    return 0;
}
