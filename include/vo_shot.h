/* voodoo-osd - screenshots (src/shot.c). The game pays for reading the frame
 * buffer into a buffer allocated beforehand; a worker thread converts and
 * writes it. */
#ifndef VO_SHOT_H
#define VO_SHOT_H

#include "vo.h"
#include "vo_card.h"
#include "vo_draw.h"      /* the grLfbLock types, and glide.h */

/* Reads [screenshot] and finds the read functions of the real DLL.
 * 0 = screenshots are not possible. */
int vo_shot_init(const char *ini);
/* 1 = take the picture after the overlay is drawn, not before. */
int vo_shot_with_overlay(void);

/* A window opened: reserve the buffer and forget the game's gamma. */
void vo_shot_window(FxU32 width, FxU32 height, int bytes_per_pixel);

/* The game sets the gamma: three values in thousandths (0 = ignore), or the
 * ramp it loads. */
void vo_shot_game_gamma(unsigned long red, unsigned long green, unsigned long blue);
void vo_shot_game_table(FxU32 entries, const FxU32 *red, const FxU32 *green, const FxU32 *blue);

/* The screenshot key: 1 = a picture will be wanted at the next swap. */
int vo_shot_request(void);
/* Reads the back buffer now and hands it to the worker. 'card' tells which
 * driver settings apply. */
void vo_shot_take(DWORD now, const vo_card *card);
/* Call every swap: notices the end of the worker. */
void vo_shot_poll(DWORD now);
/* The window or Glide is closing: wait for the worker. */
void vo_shot_finish(void);

/* "SHOT SAVED" / "SHOT NOT SAVED" for a while, 0 = nothing to say. */
int vo_shot_status(DWORD now, char *out, unsigned size);

#endif
