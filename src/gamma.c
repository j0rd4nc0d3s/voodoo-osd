/* voodoo-osd - gamma correction without the FPU. The power is computed with
 * base 2 logarithms in fixed point: the proxy must not touch the game's FPU. */
#include "vo_image.h"

#define ONE_Q31 0x80000000UL
#define FRAC_BITS 24

/* log2 of v (1..255) in Q24: the integer part, then one bit per squaring. */
static unsigned long log2_q24(unsigned long v)
{
    unsigned long e = 0, m, result;
    int i;

    while ((v >> (e + 1)) != 0)
        e++;
    m = v << (30 - e);                  /* 1.0 <= m < 2.0 in Q30 */
    result = e << FRAC_BITS;
    for (i = FRAC_BITS - 1; i >= 0; i--) {
        m = vo_muldiv(m, m, 1UL << 30);
        if (m >= ONE_Q31) {
            m >>= 1;
            result |= 1UL << i;
        }
    }
    return result;
}

/* 2 ^ -(x / 2^24) in Q31 */
static unsigned long exp2_neg(unsigned long x)
{
    static const unsigned long root[FRAC_BITS] = {      /* 2 ^ -(2 ^ -(k+1)) */
        0x5A82799AUL, 0x6BA27E65UL, 0x75606374UL, 0x7A92BE8BUL,
        0x7D41D96EUL, 0x7E9F0606UL, 0x7F4F08AEUL, 0x7FA765ADUL,
        0x7FD3AB29UL, 0x7FE9D3A9UL, 0x7FF4E959UL, 0x7FFA748EUL,
        0x7FFD3A3FUL, 0x7FFE9D1EUL, 0x7FFF4E8EUL, 0x7FFFA747UL,
        0x7FFFD3A4UL, 0x7FFFE9D2UL, 0x7FFFF4E9UL, 0x7FFFFA74UL,
        0x7FFFFD3AUL, 0x7FFFFE9DUL, 0x7FFFFF4FUL, 0x7FFFFFA7UL
    };
    unsigned long whole = x >> FRAC_BITS, r = ONE_Q31;
    int k;

    if (whole > 30)
        return 0;
    for (k = 0; k < FRAC_BITS; k++)
        if (x & (1UL << (FRAC_BITS - 1 - k)))
            r = vo_muldiv(r, root[k], ONE_Q31);
    return r >> whole;
}

void vo_gamma_table(unsigned char *table, unsigned long milli)
{
    unsigned long top = log2_q24(255UL);
    int i;

    if (milli < VO_GAMMA_MIN || milli > VO_GAMMA_MAX)
        milli = 1000UL;
    table[0] = 0;
    for (i = 1; i < 256; i++) {
        unsigned long below = vo_muldiv(top - log2_q24((unsigned long)i), 1000UL, milli);

        table[i] = (unsigned char)((vo_muldiv(exp2_neg(below), 510UL, ONE_Q31) + 1UL) / 2UL);
    }
}

static unsigned long in_range(unsigned long milli)
{
    return milli >= VO_GAMMA_MIN && milli <= VO_GAMMA_MAX ? milli : 0;
}

unsigned long vo_gamma_parse(const char *text)
{
    unsigned long milli = 0, place = 100;
    int digits = 0;

    while (*text == ' ')
        text++;
    for (; *text >= '0' && *text <= '9' && digits < 3; text++, digits++)
        milli = milli * 10UL + (unsigned long)(*text - '0') * 1000UL;
    if (*text == '.') {
        for (text++; *text >= '0' && *text <= '9'; text++, digits++) {
            milli += (unsigned long)(*text - '0') * place;
            place /= 10UL;
        }
    }
    while (*text == ' ' || *text == 'f')
        text++;
    return digits != 0 && *text == '\0' ? in_range(milli) : 0;
}

unsigned long vo_gamma_from_float(unsigned long bits)
{
    long e = (long)((bits >> 23) & 0xFFUL) - 127L;
    unsigned long mantissa = (bits & 0x7FFFFFUL) | 0x800000UL;

    if ((bits & 0x80000000UL) != 0 || e < -4 || e > 3)
        return 0;                       /* negative, or far outside 0.1 .. 10 */
    /* value = mantissa * 2 ^ (e - 23) */
    return in_range((vo_muldiv(mantissa, 1000UL, 1UL << (23 - e - 1)) + 1UL) / 2UL);
}
