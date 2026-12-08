#include "vo.h"

unsigned vo_strlen(const char *s)
{
    unsigned n = 0;

    while (s[n] != '\0')
        n++;
    return n;
}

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
    unsigned ls, lx, i;

    if (s == NULL || suffix == NULL)
        return 0;
    ls = vo_strlen(s);
    lx = vo_strlen(suffix);
    if (lx > ls)
        return 0;
    for (i = 0; i < lx; i++) {
        if (lower(s[ls - lx + i]) != lower(suffix[i]))
            return 0;
    }
    return 1;
}

void vo_cat_dec(char *dst, unsigned dstsz, unsigned long v, int decimals)
{
    char num[24];
    unsigned i = sizeof num - 1;
    int d = 0;

    num[i] = '\0';
    do {
        if (decimals > 0 && d == decimals)
            num[--i] = '.';
        num[--i] = (char)('0' + v % 10UL);
        v /= 10UL;
        d++;
    } while ((v != 0 || d <= decimals) && i > 1);
    vo_strlcat(dst, dstsz, num + i);
}
