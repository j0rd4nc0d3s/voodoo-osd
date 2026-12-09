/* Host-side test of app/pe.c on synthetic executables, including damaged ones:
 * every read it asks for must be inside the file, and it must always finish.
 * Build and run with:  make test (under ASan) */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../app/pe.h"

static int failures;
#define CHECK(c) do { if (!(c)) { printf("FAIL line %d: %s\n", __LINE__, #c); failures++; } } while (0)

static unsigned char *g_buf;
static unsigned long g_size;
static int g_outside;

static int rd(void *ctx, unsigned long off, void *buf, unsigned n)
{
    (void)ctx;
    if (off > g_size || n > g_size - off) {
        g_outside++;                /* the code asked for bytes the file does not have */
        return 0;
    }
    memcpy(buf, g_buf + off, n);
    return 1;
}

static void put16(unsigned char *p, unsigned v) { p[0] = (unsigned char)v; p[1] = (unsigned char)(v >> 8); }
static void put32(unsigned char *p, unsigned long v)
{ p[0] = (unsigned char)v; p[1] = (unsigned char)(v >> 8); p[2] = (unsigned char)(v >> 16); p[3] = (unsigned char)(v >> 24); }

/* A small executable: .text at 0x1000 (file 0x400), .idata at 0x2000 (file 0x600) with
 * an import descriptor for each name given, and the name strings after them. */
static unsigned long build(unsigned char *img, unsigned long room, const char *const *dlls, int n,
                           int delay)
{
    unsigned char *nt = img + 0x80, *sec;
    unsigned long idata = 0x600, names, d;
    int i;

    memset(img, 0, room);
    img[0] = 'M'; img[1] = 'Z';
    put32(img + 0x3C, 0x80);
    memcpy(nt, "PE\0\0", 4);
    put16(nt + 4, 0x14C);
    put16(nt + 6, 2);
    put16(nt + 20, 224);
    put16(nt + 24, 0x10B);
    put32(nt + 24 + 92, 16);
    sec = nt + 24 + 224;
    memcpy(sec, ".text", 5);
    put32(sec + 8, 0x200); put32(sec + 12, 0x1000); put32(sec + 16, 0x200); put32(sec + 20, 0x400);
    memcpy(sec + 40, ".idata", 6);
    put32(sec + 40 + 8, 0x400); put32(sec + 40 + 12, 0x2000);
    put32(sec + 40 + 16, 0x400); put32(sec + 40 + 20, idata);
    d = idata;
    names = idata + (unsigned long)(n + 1) * (delay ? 32 : 20);
    for (i = 0; i < n; i++) {
        unsigned long nm = names + (unsigned long)i * 24;

        strcpy((char *)img + nm, dlls[i]);
        if (delay) {
            put32(img + d + 0, 1);
            put32(img + d + 4, 0x2000 + (nm - idata));
            d += 32;
        } else {
            put32(img + d + 12, 0x2000 + (nm - idata));
            put32(img + d + 16, 0x2100);
            d += 20;
        }
    }
    put32(nt + 24 + 96 + (delay ? 13 : 1) * 8, 0x2000);
    put32(nt + 24 + 96 + (delay ? 13 : 1) * 8 + 4, (unsigned long)(n + 1) * (delay ? 32 : 20));
    return 0x600 + 0x400;
}

static int scan(unsigned char *img, unsigned long size, pe_glide *g)
{
    g_buf = img;
    g_size = size;
    return pe_glide_scan(rd, NULL, size, g);
}

static void test_valid(void)
{
    static unsigned char img[4096];
    static const char *const a[] = { "KERNEL32.dll", "glide2x.dll", "USER32.dll" };
    static const char *const b[] = { "GLIDE3X.DLL" };
    static const char *const c[] = { "glide2x.dll", "Glide3x.dll" };
    static const char *const e[] = { "glide2x.dll.x", "glide2.dll", "glide3xdll", "myglide2x.dll" };
    pe_glide g;
    unsigned long size;

    size = build(img, sizeof img, a, 3, 0);
    CHECK(scan(img, size, &g) == PE_OK && g.imports2 && !g.imports3 && g.text2 && !g.text3);
    size = build(img, sizeof img, b, 1, 0);
    CHECK(scan(img, size, &g) == PE_OK && !g.imports2 && g.imports3);
    size = build(img, sizeof img, c, 2, 0);
    CHECK(scan(img, size, &g) == PE_OK && g.imports2 && g.imports3);
    size = build(img, sizeof img, c, 2, 1);                 /* delay-load table */
    CHECK(scan(img, size, &g) == PE_OK && g.imports2 && g.imports3);
    size = build(img, sizeof img, e, 4, 0);                 /* names that are not ours */
    CHECK(scan(img, size, &g) == PE_OK && !g.imports2 && !g.imports3);
    size = build(img, sizeof img, a, 0, 0);
    CHECK(scan(img, size, &g) == PE_OK && !g.imports2 && !g.imports3 && !g.text2);
    /* loaded by name: the text is there, the import is not */
    strcpy((char *)img + 0x500, "Glide2x.dll");
    size = build(img + 0, sizeof img, a + 0, 0, 0);
    strcpy((char *)img + 0x3F0, "glide3x");
    CHECK(scan(img, size, &g) == PE_OK && !g.imports3 && g.text3);
    CHECK(g_outside == 0);
}

static void test_refused(void)
{
    static unsigned char img[4096];
    static const char *const a[] = { "glide2x.dll" };
    pe_glide g;
    unsigned long size = build(img, sizeof img, a, 1, 0), i;

    CHECK(scan(img, 10, &g) == PE_NOT_PE);
    CHECK(scan(img, 0, &g) == PE_NOT_PE);
    img[0] = 'Z';
    CHECK(scan(img, size, &g) == PE_NOT_PE);
    img[0] = 'M';
    put32(img + 0x3C, 0x40000000UL);
    CHECK(scan(img, size, &g) == PE_UNSUPPORTED);
    put32(img + 0x3C, 0x80);
    memcpy(img + 0x80, "NE", 2);                           /* a 16-bit program */
    CHECK(scan(img, size, &g) == PE_UNSUPPORTED);
    memcpy(img + 0x80, "PE", 2);
    put16(img + 0x84, 0x8664);                              /* 64 bit */
    CHECK(scan(img, size, &g) == PE_UNSUPPORTED);
    put16(img + 0x84, 0x14C);
    put16(img + 0x80 + 24, 0x20B);
    CHECK(scan(img, size, &g) == PE_UNSUPPORTED);
    put16(img + 0x80 + 24, 0x10B);
    put16(img + 0x80 + 6, 0);
    CHECK(scan(img, size, &g) == PE_BAD);
    put16(img + 0x80 + 6, 5000);
    CHECK(scan(img, size, &g) == PE_BAD);
    put16(img + 0x80 + 6, 2);
    put16(img + 0x80 + 20, 60000);
    CHECK(scan(img, size, &g) == PE_BAD);
    put16(img + 0x80 + 20, 224);
    CHECK(scan(img, size, &g) == PE_OK && g.imports2);      /* the repaired one works again */
    /* a header that runs past the end */
    for (i = 0; i < 0x400; i += 7)
        scan(img, i, &g);
    CHECK(g_outside == 0);
}

static void test_hostile(void)
{
    static unsigned char img[4096];
    static const char *const a[] = { "glide2x.dll" };
    pe_glide g;
    unsigned long size = build(img, sizeof img, a, 1, 0);

    /* an import table with no end, and one that points outside the sections */
    memset(img + 0x600, 0xFF, 0x400);
    CHECK(scan(img, size, &g) == PE_OK);
    build(img, sizeof img, a, 1, 0);
    put32(img + 0x80 + 24 + 96 + 8, 0xFFFFFFF0UL);
    CHECK(scan(img, size, &g) == PE_OK && !g.imports2);
    build(img, sizeof img, a, 1, 0);
    put32(img + 0x600 + 12, 0x2000 + 0x3F8);                /* a name that runs off the file */
    memset(img + 0x600 + 0x3F8, 'x', 8);
    CHECK(scan(img, 0x600 + 0x400, &g) == PE_OK && !g.imports2);
    /* sections that claim more than the file has */
    build(img, sizeof img, a, 1, 0);
    put32(img + 0x80 + 24 + 224 + 40 + 16, 0x7FFFFFF0UL);
    put32(img + 0x80 + 24 + 224 + 40 + 8, 0x7FFFFFF0UL);
    CHECK(scan(img, size, &g) == PE_OK);
    build(img, sizeof img, a, 1, 0);
    put32(img + 0x80 + 24 + 224 + 40 + 20, 0xFFFFFFF0UL);   /* raw pointer past the end */
    CHECK(scan(img, size, &g) == PE_OK && !g.imports2);
    CHECK(g_outside == 0);
}

static void test_fuzz(void)
{
    static unsigned char orig[4096], img[4096];
    static const char *const a[] = { "KERNEL32.dll", "glide2x.dll", "glide3x.dll" };
    unsigned long size = build(orig, sizeof orig, a, 3, 0), seed = 12345UL, i;
    pe_glide g;
    int k;

    for (i = 0; i < 40000UL; i++) {
        memcpy(img, orig, sizeof img);
        for (k = 0; k < 1 + (int)(i % 6); k++) {
            seed = seed * 1103515245UL + 12345UL;
            img[(seed >> 8) % (size ? size : 1)] = (unsigned char)(seed >> 3);
        }
        seed = seed * 1103515245UL + 12345UL;
        scan(img, i % 5 == 0 ? (seed >> 4) % (size + 1) : size, &g);
    }
    CHECK(g_outside == 0);
}

int main(void)
{
    test_valid();
    test_refused();
    test_hostile();
    test_fuzz();
    if (failures) {
        printf("%d pe test(s) failed\n", failures);
        return 1;
    }
    printf("all pe tests passed\n");
    return 0;
}
