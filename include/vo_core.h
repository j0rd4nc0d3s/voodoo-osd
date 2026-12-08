/* voodoo-osd - what the API layers (src/api2.c, src/api3.c) share with the
 * common overlay (src/overlay.c): metrics, text, hotkeys, A/B and drawing. */
#ifndef VO_CORE_H
#define VO_CORE_H

#include "vo_draw.h"
#include "vo_card.h"
#include "vo_texmem.h"

#define VO_BOARDS 4     /* windows tracked: one per board or Glide 3 context */
#define VO_TMUS 3

/* Provided by the API layer: size of the current window. */
void vo_api_size(FxU32 *w, FxU32 *h);

/* PCI devices of vendor 121Ah present (src/pci.c): VO_PCI_* bits. */
unsigned vo_pci_scan(void);

/* 1 = the environment forces multisampling (Voodoo4/5 FSAA). */
int vo_aa_forced(void);

int vo_core_config(const char *ini);        /* 0 = overlay disabled in the INI */
int vo_core_renderer(const char *ini);      /* 1 = a renderer is ready */
/* "a.b.c.d" of the real DLL into the info line; the two numbers are 0 if unknown. */
void vo_core_version(const char *path, unsigned *major, unsigned *minor);

void vo_core_select(int slot);              /* the board in use */
/* A window opened in the current slot. lfb_ok = 0: the frame buffer is not
 * RGB565 (or is multisampled), so the LFB renderer must not write to it. */
void vo_core_open(FxU32 w, FxU32 h, int buffers, int bytes_per_pixel,
                  int refresh, int lfb_ok);
void vo_core_close(void);                   /* the current slot */
void vo_core_reset(void);                   /* Glide shut down: every slot */
void vo_core_card(int slot, const vo_card *c);
void vo_core_tex(int tmu, FxU32 from, FxU32 to);   /* texture memory written */
/* The game sets the gamma: the bit patterns of three floats. */
void vo_core_gamma(FxU32 red, FxU32 green, FxU32 blue);
void vo_core_swap(int interval);            /* call just before the real swap */

#endif
