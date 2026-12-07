#include "vo.h"

unsigned vo_strlcpy(char *dst, unsigned dstsz, const char *src)
{
    unsigned i = 0;

    if (dst == NULL || dstsz == 0)
        return 0;
    if (src != NULL) {
        while (src[i] != '\0' && i + 1 < dstsz) {
            dst[i] = src[i];
            i++;
        }
    }
    dst[i] = '\0';
    return i;
}

unsigned vo_strlcat(char *dst, unsigned dstsz, const char *src)
{
    unsigned n = 0;

    if (dst == NULL || dstsz == 0)
        return 0;
    while (n < dstsz && dst[n] != '\0')
        n++;
    if (n == dstsz) { /* dst was not terminated: terminate defensively */
        dst[dstsz - 1] = '\0';
        return dstsz - 1;
    }
    return n + vo_strlcpy(dst + n, dstsz - n, src);
}

static char lower(char c)
{
    return (c >= 'A' && c <= 'Z') ? (char)(c + ('a' - 'A')) : c;
}

int vo_ends_with_nocase(const char *s, const char *suffix)
{
    unsigned ls = 0, lx = 0, i;

    if (s == NULL || suffix == NULL)
        return 0;
    while (s[ls] != '\0')
        ls++;
    while (suffix[lx] != '\0')
        lx++;
    if (lx > ls)
        return 0;
    for (i = 0; i < lx; i++) {
        if (lower(s[ls - lx + i]) != lower(suffix[i]))
            return 0;
    }
    return 1;
}
