/* voodoo-osd - processor model (CPUID), speed (time stamp counter against the
 * clock, between two samples) and load: the PerfStats of Windows 9x/ME, or
 * GetSystemTimes where it exists. */
#include "vo_cpu.h"

#define MIN_SPAN_US 250000UL    /* shorter gives a rough speed */
#define USAGE "KERNEL\\CPUUsage"

enum { LOAD_UNSTARTED, LOAD_9X, LOAD_NT, LOAD_NONE };

typedef BOOL (WINAPI *fn_systimes)(FILETIME *, FILETIME *, FILETIME *);

static struct {
    char model[52], shortened[32];
    int has_tsc, timing;
    unsigned long tsc[2], clock, mhz;
    int source, load;
    HKEY data;
    fn_systimes times;
    DWORD idle, kernel, user;
} c;

static int starts(const char *s, const char *what)
{
    unsigned i;

    for (i = 0; what[i] != '\0'; i++)
        if (s[i] != what[i])
            return 0;
    return 1;
}

/* "Intel(R) Pentium(R) 4 CPU 3.00GHz" -> "Intel Pentium 4" */
static void shorten(void)
{
    static const char *const drop[] = { "(R)", "(TM)", "(tm)", " CPU", " Processor" };
    const char *s = c.model;
    unsigned n = 0, i, word;

    while (*s != '\0' && *s != '@' && n + 1 < sizeof c.shortened) {
        for (i = 0; i < sizeof drop / sizeof drop[0] && !starts(s, drop[i]); i++)
            ;
        if (i < sizeof drop / sizeof drop[0]) {
            while (drop[i][0] != '\0' && starts(s, drop[i]))
                for (word = 0; drop[i][word] != '\0'; word++)
                    s++;
            continue;
        }
        if (*s == ' ' && (n == 0 || c.shortened[n - 1] == ' ')) {
            s++;
            continue;
        }
        c.shortened[n++] = *s++;
    }
    while (n > 0 && c.shortened[n - 1] == ' ')
        n--;
    /* a trailing "3.00GHz" repeats what is measured */
    if (n > 3 && c.shortened[n - 1] == 'z' && c.shortened[n - 2] == 'H') {
        while (n > 0 && c.shortened[n - 1] != ' ')
            n--;
        while (n > 0 && c.shortened[n - 1] == ' ')
            n--;
    }
    c.shortened[n] = '\0';
}

static void identify(void)
{
    unsigned long r[4];
    char vendor[13], brand[49];
    unsigned i, n = 0, family, model;

    c.has_tsc = 0;
    c.shortened[0] = '\0';
    if (!vo_has_cpuid()) {
        vo_strlcpy(c.model, sizeof c.model, "x86 without CPUID");
        return;
    }
    vo_cpuid(0UL, r);
    for (i = 0; i < 4; i++) {
        vendor[i] = (char)(r[1] >> (8 * i));
        vendor[i + 4] = (char)(r[3] >> (8 * i));
        vendor[i + 8] = (char)(r[2] >> (8 * i));
    }
    vendor[12] = '\0';
    vo_cpuid(1UL, r);
    c.has_tsc = (r[3] & 0x10UL) != 0;
    family = (unsigned)((r[0] >> 8) & 0xF);
    model = (unsigned)((r[0] >> 4) & 0xF);

    vo_cpuid(0x80000000UL, r);
    if (r[0] >= 0x80000004UL && r[0] < 0x80010000UL) {
        for (i = 0; i < 48; i++) {
            char ch;

            if (i % 16 == 0)
                vo_cpuid(0x80000002UL + i / 16, r);
            ch = (char)(r[i % 16 / 4] >> (8 * (i % 4)));
            if (ch == '\0')
                break;
            if (ch >= 0x20 && ch <= 0x7E && (ch != ' ' || n != 0))
                brand[n++] = ch;
        }
    }
    while (n != 0 && brand[n - 1] == ' ')
        n--;
    brand[n] = '\0';
    if (n != 0) {
        vo_strlcpy(c.model, sizeof c.model, brand);
        shorten();
        return;
    }
    vo_strlcpy(c.model, sizeof c.model, vendor);
    vo_strlcat(c.model, sizeof c.model, " family ");
    vo_cat_dec(c.model, sizeof c.model, family, 0);
    vo_strlcat(c.model, sizeof c.model, " model ");
    vo_cat_dec(c.model, sizeof c.model, model, 0);
    vo_strlcpy(c.shortened, sizeof c.shortened, vendor);
    vo_strlcat(c.shortened, sizeof c.shortened, " ");
    vo_cat_dec(c.shortened, sizeof c.shortened, family, 0);
    vo_strlcat(c.shortened, sizeof c.shortened, ".");
    vo_cat_dec(c.shortened, sizeof c.shortened, model, 0);
}

void vo_cpu_init(void)
{
    identify();
    c.timing = 0;
    c.mhz = 0;
    c.source = LOAD_UNSTARTED;
    c.load = -1;
}

static void sample_speed(void)
{
    unsigned long t[2], now, us, lo, hi;

    if (!c.has_tsc || c.mhz != 0)
        return;
    vo_rdtsc(t);
    now = vo_clock_now();
    if (!c.timing) {
        c.timing = 1;
        c.tsc[0] = t[0];
        c.tsc[1] = t[1];
        c.clock = now;
        return;
    }
    us = vo_clock_us(now - c.clock);
    if (us < MIN_SPAN_US)
        return;
    lo = (t[0] - c.tsc[0]) & 0xFFFFFFFFUL;
    hi = (t[1] - c.tsc[1] - ((t[0] & 0xFFFFFFFFUL) < (c.tsc[0] & 0xFFFFFFFFUL))) & 0xFFFFFFFFUL;
    /* (hi * 2^32 + lo) / us, with hi small: 2^32 / us, hi times, plus lo / us */
    if (hi < 1000UL)
        c.mhz = hi * (0xFFFFFFFFUL / us) + (lo / us) +
                (hi * (0xFFFFFFFFUL % us + 1UL) + lo % us) / us;
    c.timing = 0;
}

/* One read of a PerfStats value: this is how a statistic starts and stops. */
static int stat_read(const char *key, DWORD *value)
{
    HKEY k;
    DWORD size = sizeof *value, type = 0;
    int ok;

    if (RegOpenKeyExA(HKEY_DYN_DATA, key, 0, KEY_READ, &k) != ERROR_SUCCESS)
        return 0;
    ok = RegQueryValueExA(k, USAGE, NULL, &type, (LPBYTE)value, &size) == ERROR_SUCCESS;
    RegCloseKey(k);
    return ok;
}

static void start_load(void)
{
    DWORD ignored = 0;
    HMODULE kernel;
    FILETIME i, k, u;

    c.source = LOAD_NONE;
    if (stat_read("PerfStats\\StartStat", &ignored) &&
        RegOpenKeyExA(HKEY_DYN_DATA, "PerfStats\\StatData", 0, KEY_READ, &c.data) ==
            ERROR_SUCCESS) {
        c.source = LOAD_9X;
        return;
    }
    kernel = GetModuleHandleA("kernel32.dll");
    c.times = kernel != NULL ? (fn_systimes)GetProcAddress(kernel, "GetSystemTimes") : NULL;
    if (c.times != NULL && c.times(&i, &k, &u)) {
        c.idle = i.dwLowDateTime;
        c.kernel = k.dwLowDateTime;
        c.user = u.dwLowDateTime;
        c.source = LOAD_NT;
    }
}

static void sample_load(void)
{
    if (c.source == LOAD_UNSTARTED) {
        start_load();
    } else if (c.source == LOAD_9X) {
        DWORD v = 0, size = sizeof v, type = 0;

        if (RegQueryValueExA(c.data, USAGE, NULL, &type, (LPBYTE)&v, &size) == ERROR_SUCCESS)
            /* the registry fills v: cppcheck cannot know */
            /* cppcheck-suppress knownConditionTrueFalse */
            c.load = v > 100 ? 100 : (int)v;
    } else if (c.source == LOAD_NT) {
        FILETIME i, k, u;
        DWORD idle, total;

        if (!c.times(&i, &k, &u))
            return;
        /* 100 ns units: the low halves last seven minutes */
        idle = (DWORD)(i.dwLowDateTime - c.idle);
        total = (DWORD)(k.dwLowDateTime - c.kernel) + (DWORD)(u.dwLowDateTime - c.user);
        if (total == 0)
            return;
        c.idle = i.dwLowDateTime;
        c.kernel = k.dwLowDateTime;
        c.user = u.dwLowDateTime;
        c.load = idle < total ? (int)vo_muldiv(total - idle, 100UL, total) : 0;
    }
}

void vo_cpu_sample(void)
{
    sample_speed();
    sample_load();
}

void vo_cpu_stop(void)
{
    if (c.source == LOAD_9X) {
        DWORD ignored = 0;

        RegCloseKey(c.data);
        if (!stat_read("PerfStats\\StopStat", &ignored))
            vo_log("cpu: could not stop the usage statistic");
    }
    c.source = LOAD_UNSTARTED;
    c.load = -1;
}

const char *vo_cpu_model(void) { return c.model; }
const char *vo_cpu_short(void) { return c.shortened; }
unsigned long vo_cpu_mhz(void) { return c.mhz; }
int vo_cpu_load(void) { return c.load; }
