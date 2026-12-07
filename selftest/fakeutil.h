/* voodoo-osd self-test - helpers shared by the fake Glide and the test game.
 * No C runtime, like the DLL under test. */
#ifndef FAKEUTIL_H
#define FAKEUTIL_H

#include <windows.h>

/* Unsigned number from an environment variable, 'def' if unset or not a number. */
static unsigned long env_num(const char *name, unsigned long def)
{
    char t[16];
    DWORD n = GetEnvironmentVariableA(name, t, sizeof t);
    unsigned long v = 0;
    DWORD i;

    if (n == 0 || n >= sizeof t)
        return def;
    for (i = 0; i < n; i++) {
        if (t[i] < '0' || t[i] > '9')
            return def;
        v = v * 10UL + (unsigned long)(t[i] - '0');
    }
    return v;
}

#endif
