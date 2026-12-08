/* Host-side test of src/texmem.c. Run with: make test */
#include <stdio.h>
#include "vo_texmem.h"

static int failures;
#define CHECK(c) do { if (!(c)) { printf("FAIL line %d: %s\n", __LINE__, #c); failures++; } } while (0)

static vo_texmem t;

/* 8 bit square textures: Glide 2 numbers 256x256 as 0, Glide 3 as 8 */
static int log2_is_lod;
static FxU32 FX_CALL calc(FxI32 small, FxI32 large, FxI32 aspect, FxI32 fmt)
{
    FxI32 side = log2_is_lod ? small : 8 - small;

    (void)aspect; (void)fmt;
    CHECK(small == large);
    return 1UL << (2 * side);
}

int main(void)
{
    unsigned long from = 0, to = 0;
    int i, api;

    vo_tex_reset(&t);
    CHECK(vo_tex_used(&t) == 0);
    vo_tex_add(&t, 100, 200);
    vo_tex_add(&t, 100, 200);               /* the same texture again */
    CHECK(t.n == 1 && vo_tex_used(&t) == 100);
    vo_tex_add(&t, 400, 500);               /* a hole is not used */
    CHECK(t.n == 2 && vo_tex_used(&t) == 200);
    vo_tex_add(&t, 0, 50);
    CHECK(t.n == 3 && t.from[0] == 0 && t.from[1] == 100 && vo_tex_used(&t) == 250);
    vo_tex_add(&t, 200, 250);               /* touching: joined */
    CHECK(t.n == 3 && vo_tex_used(&t) == 300);
    vo_tex_add(&t, 150, 420);               /* bridges two */
    CHECK(t.n == 2 && vo_tex_used(&t) == 450);
    vo_tex_add(&t, 0, 1000);                /* covers everything */
    CHECK(t.n == 1 && vo_tex_used(&t) == 1000);
    vo_tex_add(&t, 50, 50);                 /* empty and backwards are ignored */
    vo_tex_add(&t, 2000, 1500);
    CHECK(t.n == 1 && vo_tex_used(&t) == 1000);

    /* full: the two closest are joined, the table never overflows */
    vo_tex_reset(&t);
    for (i = 0; i < VO_TEX_RANGES; i++)
        vo_tex_add(&t, (unsigned long)i * 100, (unsigned long)i * 100 + 10);
    CHECK(t.n == VO_TEX_RANGES);
    vo_tex_add(&t, 1000000, 1000010);
    CHECK(t.n == VO_TEX_RANGES && t.to[t.n - 1] == 1000010);
    CHECK(vo_tex_used(&t) == (VO_TEX_RANGES + 1) * 10 + 90);
    vo_tex_add(&t, 501, 502);               /* inside an existing one: no slot needed */
    CHECK(t.n == VO_TEX_RANGES && vo_tex_used(&t) == (VO_TEX_RANGES + 1) * 10 + 90);

    /* one level of a mipmap, both ways of numbering them */
    for (api = 0; api < 2; api++) {
        FxI32 l256 = api ? 8 : 0, l128 = api ? 7 : 1, l64 = api ? 6 : 2;

        log2_is_lod = api;
        CHECK(vo_tex_level(calc, l256, l256, 0, 0, 3, 1000, &from, &to));
        CHECK(from == 1000 && to == 1000 + 65536);
        CHECK(vo_tex_level(calc, l64, l256, 0, 0, 3, 1000, &from, &to));
        CHECK(from == 1000 + 65536 + 16384 && to == from + 4096);
        /* split between two TMUs: only the levels of this one take room */
        CHECK(vo_tex_level(calc, l64, l256, 0, 0, 1, 0, &from, &to));
        CHECK(from == 65536 && to == 65536 + 4096);
        CHECK(!vo_tex_level(calc, l128, l256, 0, 0, 1, 0, &from, &to));
        CHECK(vo_tex_level(calc, l128, l256, 0, 0, 2, 0, &from, &to) && from == 0);
    }
    CHECK(!vo_tex_level(calc, 1000, 0, 0, 0, 3, 0, &from, &to));    /* nonsense */

    if (failures != 0) {
        printf("%d texmem test(s) failed\n", failures);
        return 1;
    }
    puts("all texmem tests passed");
    return 0;
}
