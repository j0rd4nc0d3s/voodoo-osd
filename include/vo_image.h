/* voodoo-osd - gamma tables (src/gamma.c) and image files (src/image.c) for
 * screenshots. Integer code only, no Windows or Glide calls. */
#ifndef VO_IMAGE_H
#define VO_IMAGE_H

#include "vo_clock.h"

#define VO_GAMMA_MIN 100UL      /* thousandths: 0.1 */
#define VO_GAMMA_MAX 10000UL    /* 10.0 */
#define VO_IMAGE_SIDE 2048      /* widest and tallest picture */

/* table[i] = 255 * (i / 255) ^ (1000 / milli), rounded: what the card's video
 * output does with a gamma of milli / 1000. */
void vo_gamma_table(unsigned char *table, unsigned long milli);
/* "1.3" -> 1300; 0 = not a gamma value in range. */
unsigned long vo_gamma_parse(const char *text);
/* The same from the bit pattern of an IEEE 754 float; 0 = out of range. */
unsigned long vo_gamma_from_float(unsigned long bits);

enum { VO_BMP, VO_PNG };

typedef struct {
    const unsigned char *pixels;    /* top row first */
    unsigned long stride;           /* bytes from a row to the next */
    int width, height;
    int bytes;                      /* per pixel: 2 = RGB565, 4 = xRGB8888 */
    const unsigned char *lut;       /* 3 x 256: red, green, blue */
} vo_picture;

/* Receives the file a piece at a time; 0 = stop, it failed. */
typedef int (*vo_put_fn)(void *to, const void *data, unsigned long length);

/* Size of the file that vo_image_write produces; 0 = the picture is invalid. */
unsigned long vo_image_size(const vo_picture *p, int format);
/* 24 bit BMP, or PNG with stored (uncompressed) deflate blocks. 1 = ok. Not
 * reentrant: one picture at a time. */
int vo_image_write(const vo_picture *p, int format, vo_put_fn put, void *to);

#endif
