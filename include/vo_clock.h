/* voodoo-osd - time in microseconds, with integer code only (src/clock.c). */
#ifndef VO_CLOCK_H
#define VO_CLOCK_H

#include "vo.h"

/* a * b / c with a 64-bit product; 0xFFFFFFFF if the result does not fit (or
 * c is 0). Done by hand: 64-bit C would need the runtime we do not link. */
#ifdef __WATCOMC__
extern unsigned long vo_muldiv(unsigned long a, unsigned long b, unsigned long c);
#pragma aux vo_muldiv =         \
    "mul edx"                   \
    "cmp edx, ecx"              \
    "jb fits"                   \
    "mov eax, -1"               \
    "jmp done"                  \
    "fits: div ecx"             \
    "done:"                     \
    parm [eax] [edx] [ecx] value [eax] modify [edx];
#else
static inline unsigned long vo_muldiv(unsigned long a, unsigned long b, unsigned long c)
{
    unsigned long long r = c != 0 ? (unsigned long long)a * b / c : ~0ULL;

    return r > 0xFFFFFFFFULL ? 0xFFFFFFFFUL : (unsigned long)r;
}
#endif

/* 1 = microsecond resolution; 0 = only GetTickCount is available. */
int vo_clock_init(void);
/* Raw counter; only differences between two values mean something. */
unsigned long vo_clock_now(void);
/* A difference of vo_clock_now values in microseconds (saturates). */
unsigned long vo_clock_us(unsigned long delta);

#endif
