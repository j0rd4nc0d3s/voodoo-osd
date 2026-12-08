/* voodoo-osd - writes a frame buffer as a 24 bit BMP or as a PNG. The PNG uses
 * stored deflate blocks: no compression, no zlib, and its size is known before
 * the first byte. Our own CRC-32 and Adler-32. */
#include "vo_image.h"

#define BLOCK_MAX 65535UL
#define ADLER 65521UL

static struct {
    vo_put_fn put;
    void *to;
    int ok;
    unsigned len;
    unsigned char buf[4096];
    unsigned long crc_table[256], crc;
    unsigned long a, b;             /* Adler-32 */
    unsigned long left, block;      /* raw bytes of the PNG, and of this block */
    unsigned char row[1 + VO_IMAGE_SIDE * 3 + 3];
} o;

static void flush(void)
{
    if (o.ok && o.len != 0 && !o.put(o.to, o.buf, o.len))
        o.ok = 0;
    o.len = 0;
}

static void out_byte(unsigned v)
{
    if (o.len == sizeof o.buf)
        flush();
    o.buf[o.len++] = (unsigned char)v;
    o.crc = o.crc_table[(o.crc ^ v) & 0xFF] ^ (o.crc >> 8);
}

static void bytes(const unsigned char *p, unsigned long n)
{
    while (n-- != 0)
        out_byte(*p++);
}

static void le(unsigned long v, int n)
{
    for (; n > 0; n--, v >>= 8)
        out_byte((unsigned)(v & 0xFF));
}

static void be32(unsigned long v)
{
    out_byte((unsigned)((v >> 24) & 0xFF));
    out_byte((unsigned)((v >> 16) & 0xFF));
    out_byte((unsigned)((v >> 8) & 0xFF));
    out_byte((unsigned)(v & 0xFF));
}

/* Row y as 8 bit triples, gamma applied; blue first for a BMP. */
static void convert(const vo_picture *p, int y, unsigned char *out, int bgr)
{
    const unsigned char *src = p->pixels + (unsigned long)y * p->stride;
    int x;

    for (x = 0; x < p->width; x++, out += 3) {
        unsigned r, g, b;

        if (p->bytes == 2) {
            unsigned v = (unsigned)src[0] | ((unsigned)src[1] << 8);

            /* 5 and 6 bits to 8: repeat the high bits, so white stays white */
            r = (v >> 11) & 31;
            g = (v >> 5) & 63;
            b = v & 31;
            r = (r << 3) | (r >> 2);
            g = (g << 2) | (g >> 4);
            b = (b << 3) | (b >> 2);
        } else {
            b = src[0];
            g = src[1];
            r = src[2];
        }
        src += p->bytes;
        out[bgr ? 2 : 0] = p->lut[r];
        out[1] = p->lut[256 + g];
        out[bgr ? 0 : 2] = p->lut[512 + b];
    }
}

static unsigned long bmp_row(const vo_picture *p)
{
    return ((unsigned long)p->width * 3UL + 3UL) & ~3UL;
}

static unsigned long png_raw(const vo_picture *p)
{
    return (unsigned long)p->height * ((unsigned long)p->width * 3UL + 1UL);
}

static unsigned long png_idat(unsigned long raw)
{
    return 2UL + raw + 5UL * ((raw + BLOCK_MAX - 1UL) / BLOCK_MAX) + 4UL;
}

unsigned long vo_image_size(const vo_picture *p, int format)
{
    if (p->pixels == 0 || p->lut == 0 || p->width <= 0 || p->width > VO_IMAGE_SIDE ||
        p->height <= 0 || p->height > VO_IMAGE_SIDE || (p->bytes != 2 && p->bytes != 4) ||
        p->stride < (unsigned long)p->width * (unsigned long)p->bytes)
        return 0;
    if (format == VO_BMP)
        return 54UL + bmp_row(p) * (unsigned long)p->height;
    /* signature, IHDR, IDAT, IEND */
    return 8UL + 25UL + 12UL + png_idat(png_raw(p)) + 12UL;
}

static void write_bmp(const vo_picture *p)
{
    unsigned long row = bmp_row(p), i;
    int y;

    out_byte('B');
    out_byte('M');
    le(54UL + row * (unsigned long)p->height, 4);
    le(0, 4);
    le(54, 4);
    le(40, 4);                          /* BITMAPINFOHEADER */
    le((unsigned long)p->width, 4);
    le((unsigned long)p->height, 4);    /* positive: bottom row first */
    le(1, 2);
    le(24, 2);
    le(0, 4);
    le(row * (unsigned long)p->height, 4);
    le(2835, 4);                        /* 72 dpi */
    le(2835, 4);
    le(0, 4);
    le(0, 4);
    for (y = p->height - 1; y >= 0 && o.ok; y--) {
        convert(p, y, o.row, 1);
        for (i = (unsigned long)p->width * 3UL; i < row; i++)
            o.row[i] = 0;
        bytes(o.row, row);
    }
}

static void chunk_start(const char *type, unsigned long length)
{
    be32(length);
    o.crc = 0xFFFFFFFFUL;               /* the CRC covers type and data */
    bytes((const unsigned char *)type, 4);
}

static void chunk_end(void)
{
    be32(o.crc ^ 0xFFFFFFFFUL);
}

/* Raw bytes into the zlib stream, opening stored blocks as needed. */
static void raw(const unsigned char *p, unsigned long n)
{
    unsigned long since = 0;

    while (n-- != 0) {
        if (o.block == 0) {
            o.block = o.left < BLOCK_MAX ? o.left : BLOCK_MAX;
            out_byte(o.left <= BLOCK_MAX);  /* the last block says so */
            le(o.block, 2);
            le(~o.block & 0xFFFFUL, 2);
        }
        out_byte(*p);
        o.a += *p++;
        o.b += o.a;
        if (++since == 3800UL) {        /* before the sums can wrap */
            o.a %= ADLER;
            o.b %= ADLER;
            since = 0;
        }
        o.block--;
        o.left--;
    }
    o.a %= ADLER;
    o.b %= ADLER;
}

static void write_png(const vo_picture *p)
{
    static const unsigned char signature[8] = { 137, 'P', 'N', 'G', 13, 10, 26, 10 };
    int y;

    bytes(signature, sizeof signature);
    chunk_start("IHDR", 13);
    be32((unsigned long)p->width);
    be32((unsigned long)p->height);
    out_byte(8);                            /* bits per channel */
    out_byte(2);                            /* truecolor */
    out_byte(0);
    out_byte(0);
    out_byte(0);
    chunk_end();
    o.left = png_raw(p);
    o.block = 0;
    o.a = 1;
    o.b = 0;
    chunk_start("IDAT", png_idat(o.left));
    out_byte(0x78);                         /* zlib header */
    out_byte(0x01);
    for (y = 0; y < p->height && o.ok; y++) {
        o.row[0] = 0;                   /* filter: none */
        convert(p, y, o.row + 1, 0);
        raw(o.row, 1UL + (unsigned long)p->width * 3UL);
    }
    be32((o.b << 16) | o.a);
    chunk_end();
    chunk_start("IEND", 0);
    chunk_end();
}

int vo_image_write(const vo_picture *p, int format, vo_put_fn put, void *to)
{
    int i, k;

    if (vo_image_size(p, format) == 0)
        return 0;
    for (i = 0; i < 256; i++) {
        unsigned long c = (unsigned long)i;

        for (k = 0; k < 8; k++)
            c = (c & 1UL) ? 0xEDB88320UL ^ (c >> 1) : c >> 1;
        o.crc_table[i] = c;
    }
    o.put = put;
    o.to = to;
    o.ok = 1;
    o.len = 0;
    if (format == VO_BMP)
        write_bmp(p);
    else
        write_png(p);
    flush();
    return o.ok;
}
