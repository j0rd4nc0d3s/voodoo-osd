/* voodoo-osd - which processor and how fast, for the log and the benchmark
 * summary (src/cpu.c). */
#ifndef VO_CPU_H
#define VO_CPU_H

#include "vo_clock.h"

/* The primitives of src/cpu.c that need machine instructions. */
#ifdef __WATCOMC__
/* 1 = the ID bit of EFLAGS can be changed, so CPUID exists. */
extern unsigned long vo_has_cpuid(void);
#pragma aux vo_has_cpuid =      \
    "pushfd"                    \
    "pop eax"                   \
    "mov ecx, eax"              \
    "xor eax, 200000h"          \
    "push eax"                  \
    "popfd"                     \
    "pushfd"                    \
    "pop eax"                   \
    "push ecx"                  \
    "popfd"                     \
    "xor eax, ecx"              \
    "and eax, 200000h"          \
    value [eax] modify [ecx];
/* r = EAX, EBX, ECX, EDX of CPUID 'leaf'. */
extern void vo_cpuid(unsigned long leaf, unsigned long *r);
#pragma aux vo_cpuid =          \
    0x0f 0xa2                   \
    "mov [esi], eax"            \
    "mov [esi+4], ebx"          \
    "mov [esi+8], ecx"          \
    "mov [esi+12], edx"         \
    parm [eax] [esi] modify [eax ebx ecx edx];
/* t = low and high half of the time stamp counter. */
extern void vo_rdtsc(unsigned long *t);
#pragma aux vo_rdtsc =          \
    0x0f 0x31                   \
    "mov [esi], eax"            \
    "mov [esi+4], edx"          \
    parm [esi] modify [eax edx];
#else
unsigned long vo_has_cpuid(void);
void vo_cpuid(unsigned long leaf, unsigned long *r);
void vo_rdtsc(unsigned long *t);
#endif

/* Reads the model; safe at load time. */
void vo_cpu_init(void);
/* Call now and then until the speed is known. */
void vo_cpu_sample(void);

const char *vo_cpu_model(void);     /* as the processor says, never empty */
unsigned long vo_cpu_mhz(void);     /* approximate; 0 = unknown */

#endif
