/* Host-side test of src/cpu.c with a fake processor and registry.
 * Build and run with:  make test */
#include <stdio.h>
#include <string.h>
#include "vo_cpu.h"

static int failures;
#define CHECK(c) do { if (!(c)) { printf("FAIL line %d: %s\n", __LINE__, #c); failures++; } } while (0)

/* ---- fake processor ---- */
static int cpuid = 1, tsc = 1;
static const char *brand = "";
static unsigned long long cycles, micros;
unsigned long vo_has_cpuid(void) { return cpuid ? 0x200000UL : 0; }
void vo_cpuid(unsigned long leaf, unsigned long *r)
{
    char b[48];
    int i;

    r[0] = r[1] = r[2] = r[3] = 0;
    if (leaf == 0) {
        r[0] = 1; memcpy(&r[1], "Genu", 4); memcpy(&r[3], "ineI", 4); memcpy(&r[2], "ntel", 4);
    } else if (leaf == 1) {
        r[0] = 0x0543;                  /* family 5, model 4 */
        r[3] = tsc ? 0x10 : 0;
    } else if (leaf == 0x80000000UL) {
        r[0] = brand[0] ? 0x80000004UL : 0;
    } else if (leaf >= 0x80000002UL && leaf <= 0x80000004UL) {
        memset(b, 0, sizeof b);
        strncpy(b, brand, sizeof b - 1);
        for (i = 0; i < 4; i++) {
            unsigned int v;
            memcpy(&v, b + (leaf - 0x80000002UL) * 16 + i * 4, 4);
            r[i] = v;
        }
    }
}
void vo_rdtsc(unsigned long *t)
{ t[0] = (unsigned long)(cycles & 0xFFFFFFFFULL); t[1] = (unsigned long)(cycles >> 32); }
unsigned long vo_clock_now(void) { return (unsigned long)(micros & 0xFFFFFFFFULL); }
unsigned long vo_clock_us(unsigned long d) { return d; }
static void run(unsigned long us, unsigned long mhz) { micros += us; cycles += (unsigned long long)us * mhz; }

/* ---- fake Windows ---- */
static int win9x, systimes;
static DWORD usage_value, started, stopped;
static unsigned long long idle_t, kernel_t, user_t;
LONG RegOpenKeyExA(HKEY r, const char *s, DWORD o, DWORD a, HKEY *k)
{
    (void)o; (void)a;
    if (!win9x || r != HKEY_DYN_DATA) return 2;
    *k = (HKEY)(size_t)(strstr(s, "StartStat") ? 1 : strstr(s, "StopStat") ? 2 : 3);
    return ERROR_SUCCESS;
}
LONG RegQueryValueExA(HKEY k, const char *n, DWORD *r, DWORD *t, LPBYTE d, DWORD *size)
{
    (void)r; (void)t;
    CHECK(!strcmp(n, "KERNEL\\CPUUsage") && *size >= 4);
    if (k == (HKEY)(size_t)1) started++;
    if (k == (HKEY)(size_t)2) stopped++;
    memcpy(d, &usage_value, 4);
    *size = 4;
    return ERROR_SUCCESS;
}
LONG RegCloseKey(HKEY k) { (void)k; return ERROR_SUCCESS; }
static BOOL fake_times(FILETIME *i, FILETIME *k, FILETIME *u)
{
    i->dwLowDateTime = (DWORD)idle_t; k->dwLowDateTime = (DWORD)kernel_t; u->dwLowDateTime = (DWORD)user_t;
    return 1;
}
HMODULE GetModuleHandleA(const char *n) { (void)n; return (HMODULE)1; }
FARPROC GetProcAddress(HMODULE m, const char *n)
{ (void)m; (void)n; return systimes ? (FARPROC)fake_times : NULL; }
void vo_log(const char *m) { (void)m; }

int main(void)
{
    /* a Pentium 4 as it names itself, with the leading spaces */
    brand = "              Intel(R) Pentium(R) 4 CPU 3.00GHz";
    vo_cpu_init();
    CHECK(!strcmp(vo_cpu_model(), "Intel(R) Pentium(R) 4 CPU 3.00GHz"));
    CHECK(!strcmp(vo_cpu_short(), "Intel Pentium 4"));
    CHECK(vo_cpu_mhz() == 0 && vo_cpu_load() == -1);
    vo_cpu_sample();
    run(50000, 3000);                       /* too short to trust */
    vo_cpu_sample();
    CHECK(vo_cpu_mhz() == 0);
    run(500000, 3000);
    vo_cpu_sample();
    CHECK(vo_cpu_mhz() == 3000);
    run(2000000, 100);                      /* measured once */
    vo_cpu_sample();
    CHECK(vo_cpu_mhz() == 3000);

    brand = "AMD Athlon(tm) XP 2000+      ";
    vo_cpu_init();
    CHECK(!strcmp(vo_cpu_model(), "AMD Athlon(tm) XP 2000+"));
    vo_cpu_init();
    CHECK(!strcmp(vo_cpu_short(), "AMD Athlon XP 2000+"));
    brand = "Intel(R) Core(TM)2 Duo CPU     E8400  @ 3.00GHz";
    vo_cpu_init();
    CHECK(!strcmp(vo_cpu_short(), "Intel Core2 Duo E8400"));
    vo_cpu_sample();
    cycles += 0xFFFFFFFFULL;                /* the low half wraps: 6 s at 3 GHz */
    run(6000000, 3000);
    cycles -= 0xFFFFFFFFULL;
    vo_cpu_sample();
    CHECK(vo_cpu_mhz() == 3000);

    brand = "";                             /* a Pentium: no brand string */
    vo_cpu_init();
    CHECK(!strcmp(vo_cpu_model(), "GenuineIntel family 5 model 4"));
    CHECK(!strcmp(vo_cpu_short(), "GenuineIntel 5.4"));
    tsc = 0;                                /* no cycle counter: no MHz */
    vo_cpu_init();
    vo_cpu_sample();
    run(500000, 100);
    vo_cpu_sample();
    CHECK(vo_cpu_mhz() == 0);
    cpuid = 0;                              /* a 486 */
    vo_cpu_init();
    CHECK(!strcmp(vo_cpu_model(), "x86 without CPUID") && !strcmp(vo_cpu_short(), ""));

    /* Windows 9x: PerfStats */
    win9x = 1;
    vo_cpu_init();
    usage_value = 87;
    vo_cpu_sample();                        /* starts the statistic */
    CHECK(started == 1 && vo_cpu_load() == -1);
    vo_cpu_sample();
    CHECK(vo_cpu_load() == 87);
    usage_value = 250;
    vo_cpu_sample();
    CHECK(vo_cpu_load() == 100);
    vo_cpu_stop();
    CHECK(stopped == 1 && vo_cpu_load() == -1);
    vo_cpu_stop();
    CHECK(stopped == 1);

    /* NT: GetSystemTimes; kernel time includes the idle time */
    win9x = 0;
    systimes = 1;
    vo_cpu_init();
    idle_t = 0xFFFFFF00ULL; kernel_t = 0xFFFFFF00ULL; user_t = 0;
    vo_cpu_sample();
    CHECK(vo_cpu_load() == -1);
    idle_t += 1000; kernel_t += 1500; user_t += 2500;
    vo_cpu_sample();
    CHECK(vo_cpu_load() == 75);
    vo_cpu_sample();                        /* no time passed: keeps the value */
    CHECK(vo_cpu_load() == 75);
    vo_cpu_stop();

    systimes = 0;                           /* neither: unknown */
    vo_cpu_init();
    vo_cpu_sample();
    vo_cpu_sample();
    CHECK(vo_cpu_load() == -1);

    if (failures != 0) {
        printf("%d cpu test(s) failed\n", failures);
        return 1;
    }
    puts("all cpu tests passed");
    return 0;
}
