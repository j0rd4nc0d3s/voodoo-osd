/* Host-side test of src/gamma.c and src/image.c. Writes pictures of a known
 * pattern into the folder given as argument; tests/image_check.py decodes them
 * with Python's own zlib and compares every pixel. Run with: make test */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "vo_image.h"

static int failures;
#define CHECK(c) do { if (!(c)) { printf("FAIL line %d: %s\n", __LINE__, #c); failures++; } } while (0)

static int put_file(void *to, const void *p, unsigned long n)
{ return fwrite(p, 1, n, (FILE *)to) == n; }
static int put_fails(void *to, const void *p, unsigned long n)
{ (void)to; (void)p; (void)n; return 0; }

static unsigned long float_bits(float f)
{ unsigned int v; memcpy(&v, &f, sizeof v); return v; }

static void save(const char *dir, const char *name, const vo_picture *p, int format)
{
    char path[512];
    FILE *f;

    snprintf(path, sizeof path, "%s/%s", dir, name);
    f = fopen(path, "wb");
    CHECK(f != NULL);
    if (f == NULL)
        return;
    CHECK(vo_image_write(p, format, put_file, f));
    CHECK(ftell(f) == (long)vo_image_size(p, format));
    fclose(f);
}

int main(int argc, char **argv)
{
    static const unsigned long gammas[] = { 100, 700, 1000, 1300, 1700, 2200, 3000, 10000 };
    static unsigned char px16[301 * 2 * 120], px32[301 * 4 * 120], lut[768];
    unsigned char table[256];
    const char *dir = argc > 1 ? argv[1] : ".";
    vo_picture p;
    unsigned i, x, y;
    int worst = 0;

    /* the integer table against the math library */
    for (i = 0; i < sizeof gammas / sizeof gammas[0]; i++) {
        int v;

        vo_gamma_table(table, gammas[i]);
        for (v = 0; v < 256; v++) {
            int want = (int)floor(pow(v / 255.0, 1000.0 / gammas[i]) * 255.0 + 0.5);
            int off = abs(want - table[v]);

            if (off > worst)
                worst = off;
        }
        CHECK(table[0] == 0 && table[255] == 255);
    }
    CHECK(worst == 0);
    vo_gamma_table(table, 1000);
    for (i = 0; i < 256; i++)
        CHECK(table[i] == i);

    CHECK(vo_gamma_parse("1.3") == 1300 && vo_gamma_parse(" 1.70 ") == 1700);
    CHECK(vo_gamma_parse("2") == 2000 && vo_gamma_parse("1.0f") == 1000);
    CHECK(vo_gamma_parse("") == 0 && vo_gamma_parse("auto") == 0 && vo_gamma_parse("-1") == 0);
    CHECK(vo_gamma_parse("0.05") == 0 && vo_gamma_parse("11") == 0 && vo_gamma_parse("1.3x") == 0);
    CHECK(vo_gamma_from_float(float_bits(1.0f)) == 1000);
    CHECK(vo_gamma_from_float(float_bits(1.3f)) == 1300);
    CHECK(vo_gamma_from_float(float_bits(1.7f)) == 1700);
    CHECK(vo_gamma_from_float(float_bits(0.5f)) == 500);
    CHECK(vo_gamma_from_float(float_bits(10.0f)) == 10000);
    CHECK(vo_gamma_from_float(float_bits(0.0f)) == 0 && vo_gamma_from_float(float_bits(-1.3f)) == 0);
    CHECK(vo_gamma_from_float(float_bits(100.0f)) == 0 && vo_gamma_from_float(0x7FC00000UL) == 0);

    /* an odd width (BMP padding), a stride wider than the row, and more than
     * one 64 KB deflate block */
    for (y = 0; y < 120; y++) {
        for (x = 0; x < 297; x++) {
            unsigned v = (x * 223U + y * 1021U) & 0xFFFFU;

            px16[y * 602 + x * 2] = (unsigned char)(v & 0xFF);
            px16[y * 602 + x * 2 + 1] = (unsigned char)(v >> 8);
            px32[y * 1204 + x * 4] = (unsigned char)(x + y);
            px32[y * 1204 + x * 4 + 1] = (unsigned char)(x * 3);
            px32[y * 1204 + x * 4 + 2] = (unsigned char)(y * 5);
            px32[y * 1204 + x * 4 + 3] = 0x7F;
        }
    }
    vo_gamma_table(lut, 1300);
    vo_gamma_table(lut + 256, 1700);
    vo_gamma_table(lut + 512, 2200);
    p.width = 297;
    p.height = 120;
    p.lut = lut;
    p.pixels = px16;
    p.stride = 602;
    p.bytes = 2;
    save(dir, "p16.bmp", &p, VO_BMP);
    save(dir, "p16.png", &p, VO_PNG);
    CHECK(!vo_image_write(&p, VO_PNG, put_fails, NULL));
    p.pixels = px32;
    p.stride = 1204;
    p.bytes = 4;
    save(dir, "p32.bmp", &p, VO_BMP);
    save(dir, "p32.png", &p, VO_PNG);

    p.width = VO_IMAGE_SIDE + 1;
    CHECK(vo_image_size(&p, VO_BMP) == 0 && !vo_image_write(&p, VO_BMP, put_fails, NULL));
    p.width = 297;
    p.stride = 4;
    CHECK(vo_image_size(&p, VO_PNG) == 0);

    if (failures != 0) {
        printf("%d image test(s) failed\n", failures);
        return 1;
    }
    puts("all image tests passed");
    return 0;
}
