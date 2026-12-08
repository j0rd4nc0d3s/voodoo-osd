/* voodoo-osd - processor model (CPUID) and speed (time stamp counter against
 * the clock, between two samples). */
#include "vo_cpu.h"

#define MIN_SPAN_US 250000UL    /* shorter gives a rough speed */
static struct {
    char model[52];
    int has_tsc, timing;
    unsigned long tsc[2], clock, mhz;
} c;

static void identify(void)
{
    unsigned long r[4];
    char vendor[13], brand[49];
    unsigned i, n = 0, family, model;

    c.has_tsc = 0;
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
        return;
    }
    vo_strlcpy(c.model, sizeof c.model, vendor);
    vo_strlcat(c.model, sizeof c.model, " family ");
    vo_cat_dec(c.model, sizeof c.model, family, 0);
    vo_strlcat(c.model, sizeof c.model, " model ");
    vo_cat_dec(c.model, sizeof c.model, model, 0);
}

void vo_cpu_init(void)
{
    identify();
    c.timing = 0;
    c.mhz = 0;
}

void vo_cpu_sample(void)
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

const char *vo_cpu_model(void) { return c.model; }
unsigned long vo_cpu_mhz(void) { return c.mhz; }
