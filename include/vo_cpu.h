/* voodoo-osd - which processor, how fast and how busy (src/cpu.c). */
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

/* Reads the model; no registry, safe at load time. */
void vo_cpu_init(void);
/* Call a couple of times per second: updates the clock speed and the load. */
void vo_cpu_sample(void);
/* Ends the load statistic of Windows 9x. */
void vo_cpu_stop(void);

const char *vo_cpu_model(void);     /* as the processor says, never empty */
const char *vo_cpu_short(void);     /* for the overlay; "" = unknown */
unsigned long vo_cpu_mhz(void);     /* approximate; 0 = unknown */
int vo_cpu_load(void);              /* 0..100 over the last sample; -1 = unknown */

#endif
