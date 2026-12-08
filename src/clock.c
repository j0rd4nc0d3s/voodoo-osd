/* voodoo-osd - QueryPerformanceCounter, or GetTickCount if there is none. Only
 * the low half of the counter is used: it wraps after an hour at the 1.19 MHz
 * of the PC timer, far longer than anything measured here. */
#include "vo_clock.h"

static unsigned long g_freq;    /* counts per second; 0 = use GetTickCount */

int vo_clock_init(void)
{
    LARGE_INTEGER f;

    g_freq = 0;
    if (QueryPerformanceFrequency(&f) && f.HighPart == 0 && f.LowPart >= 10000UL)
        g_freq = f.LowPart;
    return g_freq != 0;
}

unsigned long vo_clock_now(void)
{
    static unsigned long last;
    LARGE_INTEGER c;

    if (g_freq == 0)
        return GetTickCount();
    if (QueryPerformanceCounter(&c))
        last = c.LowPart;
    return last;
}

unsigned long vo_clock_us(unsigned long delta)
{
    return g_freq != 0 ? vo_muldiv(delta, 1000000UL, g_freq) : vo_muldiv(delta, 1000UL, 1UL);
}
