/* Host-side test of the benchmark recorder with fake files.
 * Build and run with:  make test */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "vo_bench.h"
#include "vo_out.h"

static int failures;
#define CHECK(c) do { if (!(c)) { printf("FAIL line %d: %s\n", __LINE__, #c); failures++; } } while (0)

static struct { char name[64]; char data[40000]; size_t len; int deleted; } file[8];
static int nfiles, existing, write_fails, no_memory;
static UINT ini_frames = 100000, ini_files = 100;
static char logbuf[4096];

UINT GetPrivateProfileIntA(const char *s, const char *k, int d, const char *f)
{
    (void)f; (void)d;
    CHECK(!strcmp(s, "benchmark"));
    return !strcmp(k, "max_frames") ? ini_frames : ini_files;
}
/* options.c is linked in; the benchmark code asks only for numbers */
DWORD GetPrivateProfileStringA(const char *s, const char *k, const char *d, char *o, DWORD n, const char *f)
{ (void)s; (void)k; (void)f; snprintf(o, n, "%s", d); return (DWORD)strlen(o); }
void *VirtualAlloc(void *a, size_t n, DWORD t, DWORD p)
{
    static void *room;
    (void)a; (void)t; (void)p;
    free(room);
    room = no_memory ? NULL : calloc(1, n);
    return room;
}
void GetLocalTime(SYSTEMTIME *t)
{ memset(t, 0, sizeof *t); t->wYear = 2026; t->wMonth = 3; t->wDay = 7; t->wHour = 9; t->wMinute = 5; t->wSecond = 2; }
BOOL GetVersionExA(OSVERSIONINFOA *v)
{ v->dwMajorVersion = 4; v->dwMinorVersion = 10; v->dwBuildNumber = 0x040A08AEU; v->dwPlatformId = VER_PLATFORM_WIN32_WINDOWS; return 1; }
const char *vo_out_dir(int kind) { (void)kind; return "C:\\B"; }
void vo_out_exe(char *out, unsigned size) { snprintf(out, size, "GLQuake"); }
unsigned vo_out_count(int kind, const char *pattern)
{ CHECK(kind == VO_OUT_BENCHMARKS && !strcmp(pattern, "*_frametimes*.csv")); return (unsigned)existing; }
HANDLE vo_out_create(int kind, const SYSTEMTIME *w, const char *tag, const char *ext,
                     unsigned long need, char *path, unsigned size)
{
    (void)kind; (void)need;
    CHECK(w->wSecond == 2);
    snprintf(file[nfiles].name, sizeof file[0].name, "%s.%s", tag, ext);
    file[nfiles].len = 0;
    file[nfiles].deleted = 0;
    snprintf(path, size, "%s", file[nfiles].name);
    return (HANDLE)&file[nfiles++];
}
BOOL WriteFile(HANDLE h, const void *p, DWORD n, DWORD *done, void *o)
{
    int i = (int)(((char *)h - (char *)file) / (long)sizeof file[0]);
    (void)o;
    if (write_fails || file[i].len + n >= sizeof file[0].data) return 0;
    memcpy(file[i].data + file[i].len, p, n);
    file[i].len += n;
    file[i].data[file[i].len] = '\0';
    *done = n;
    return 1;
}
BOOL CloseHandle(HANDLE h) { (void)h; return 1; }
BOOL DeleteFileA(const char *p)
{ int i; for (i = 0; i < nfiles; i++) if (!strcmp(file[i].name, p)) file[i].deleted = 1; return 1; }
static void logline(const char *a, const char *b)
{ size_t n = strlen(logbuf); snprintf(logbuf + n, sizeof logbuf - n, "%s%s\n", a, b); }
void vo_log(const char *m) { logline(m, ""); }
void vo_log_s(const char *m, const char *v) { logline(m, v); }
void vo_log_n(const char *m, unsigned long v) { char t[24]; snprintf(t, sizeof t, "%lu", v); logline(m, t); }

static const vo_bench_info info = { "2.56.0.459 (glide2x)", "VOODOO2 12MB SLI", "800X600 60HZ",
                                    "Pentium, about 200 MHz" };
static DWORD now = 10000;

static int frames(int n, unsigned long us)
{
    int i, wrote = 0;
    for (i = 0; i < n; i++) {
        now += (DWORD)(us / 1000);
        wrote |= vo_bench_frame(now, us);
    }
    return wrote;
}

static const char *status(void)
{
    static char t[24];
    return vo_bench_status(now, t, sizeof t) ? t : "";
}

static void reset(void) { nfiles = 0; existing = 0; write_fails = 0; logbuf[0] = '\0'; now += 60000; }

/* press the key and let the countdown run out (the frame that ends it is not kept) */
static void start(void)
{
    CHECK(vo_bench_key(now, &info) == 0);
    frames(200, 10000);
}

int main(void)
{
    const char *p;
    int i, lines;

    CHECK(vo_bench_init("x.ini"));
    CHECK(!strcmp(status(), ""));
    frames(10, 10000);                          /* idle: nothing happens */
    CHECK(vo_bench_stop(now) == 0 && nfiles == 0);

    reset();
    CHECK(vo_bench_key(now, &info) == 0);
    CHECK(!strcmp(status(), "REC IN 2"));
    frames(99, 10000);
    CHECK(!strcmp(status(), "REC IN 2"));
    frames(2, 10000);
    CHECK(!strcmp(status(), "REC IN 1"));
    frames(99, 10000);                          /* 2000 ms: recording from here */
    CHECK(!strcmp(status(), "REC 0:00"));
    frames(1, 16683);
    frames(1, 16700);
    frames(1, 1000005);                         /* a pause stays in the CSV */
    frames(1, 7);
    CHECK(nfiles == 0);                         /* nothing on disk while recording */
    CHECK(vo_bench_key(now, &info) == 1);
    CHECK(nfiles == 2 && !strcmp(file[0].name, "_frametimes.csv") &&
          !strcmp(file[1].name, "_summary.txt"));
    CHECK(!strcmp(file[0].data,
                  "Frame, Time (ms)\r\n"
                  "1, 0.000\r\n"
                  "2, 16.683\r\n"
                  "3, 33.383\r\n"
                  "4, 1033.388\r\n"
                  "5, 1033.395\r\n"));
    p = file[1].data;
    CHECK(strstr(p, "Game: GLQuake\r\n"));
    CHECK(strstr(p, "Date: 2026-03-07 09:05:02\r\n"));
    CHECK(strstr(p, "Glide: 2.56.0.459 (glide2x)\r\n"));
    CHECK(strstr(p, "Card: VOODOO2 12MB SLI\r\n"));
    CHECK(strstr(p, "Resolution: 800X600 60HZ\r\n"));
    CHECK(strstr(p, "OS: Windows 4.10.2222\r\n"));
    CHECK(strstr(p, "Duration (s): 1.033\r\n"));
    CHECK(strstr(p, "Frames: 4\r\n"));
    CHECK(strstr(p, "CPU: Pentium, about 200 MHz\r\n"));
    CHECK(strstr(p, "Pauses of 1 s or more, left out of the figures above: 1\r\n"));
    CHECK(!strcmp(status(), "BENCH SAVED"));
    now += 4000;
    CHECK(!strcmp(status(), ""));

    /* known figures: 990 x 10.01 ms + 10 x 50.05 ms */
    reset();
    start();
    frames(990, 10010);
    frames(10, 50050);
    CHECK(vo_bench_stop(now) == 1);
    p = file[1].data;
    CHECK(strstr(p, "Duration (s): 10.410\r\n"));
    CHECK(strstr(p, "AVG FPS: 96.0\r\n"));
    CHECK(strstr(p, "FRAME ms average: 10.41\r\n"));
    CHECK(strstr(p, "1% LOW FPS: 19.9\r\n"));
    CHECK(strstr(p, "0.1% LOW FPS: 19.9\r\n"));
    CHECK(strstr(p, "Worst frame ms: 50.0\r\n"));
    for (lines = 0, p = file[0].data; (p = strchr(p, '\n')) != NULL; p++)
        lines++;
    CHECK(lines == 1002);                       /* header, time 0 and 1000 frames */
    CHECK(strstr(file[0].data, "\r\n1001, 10410.400\r\n"));

    reset();                                    /* cancelled during the countdown */
    vo_bench_key(now, &info);
    frames(10, 10000);
    CHECK(vo_bench_key(now, &info) == 0 && nfiles == 0 && !strcmp(status(), ""));
    frames(500, 10000);
    CHECK(vo_bench_stop(now) == 0 && nfiles == 0);

    reset();                                    /* stopped before any frame */
    start();
    CHECK(vo_bench_stop(now) == 0 && nfiles == 0);

    reset();                                    /* the folder is full */
    existing = 100;
    start();
    frames(5, 10000);
    CHECK(vo_bench_stop(now) == 1 && nfiles == 0);
    CHECK(!strcmp(status(), "BENCH NOT SAVED") && strstr(logbuf, "max_files"));

    reset();                                    /* the disk fails: no half files */
    start();
    frames(5, 10000);
    write_fails = 1;
    vo_bench_stop(now);
    CHECK(nfiles == 1 && file[0].deleted && !strcmp(status(), "BENCH NOT SAVED"));

    ini_frames = 1000;                          /* the smallest buffer: stops itself */
    CHECK(vo_bench_init("x.ini"));
    reset();
    start();
    CHECK(frames(999, 1000) == 0 && nfiles == 0);
    CHECK(frames(1, 1000) == 1 && nfiles == 2);
    CHECK(strstr(file[1].data, "Frames: 1000\r\n") && strstr(file[1].data, "buffer was full"));
    CHECK(frames(100, 1000) == 0 && nfiles == 2);

    for (i = 0; i < 3; i++) {                   /* out of range: the default */
        static const UINT bad[] = { 999, 500001, 0xFFFFFFFFU };
        logbuf[0] = '\0';
        ini_frames = bad[i];
        CHECK(vo_bench_init("x.ini") && strstr(logbuf, "max_frames out of range"));
    }
    ini_frames = 100000;
    ini_files = 0;
    logbuf[0] = '\0';
    CHECK(vo_bench_init("x.ini") && strstr(logbuf, "max_files out of range"));

    no_memory = 1;
    CHECK(!vo_bench_init("x.ini"));
    CHECK(vo_bench_key(now, &info) == 0 && !strcmp(status(), ""));

    if (failures != 0) {
        printf("%d bench test(s) failed\n", failures);
        return 1;
    }
    puts("all bench tests passed");
    return 0;
}
