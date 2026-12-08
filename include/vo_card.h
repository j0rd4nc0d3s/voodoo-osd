/* voodoo-osd - which card is it (src/card.c). Plain C, no Glide and no Win32. */
#ifndef VO_CARD_H
#define VO_CARD_H

enum {
    VO_CARD_NONE,       /* nothing known */
    VO_CARD_VOODOO,
    VO_CARD_RUSH,
    VO_CARD_AT3D,
    VO_CARD_VOODOO2,
    VO_CARD_BANSHEE,
    VO_CARD_VOODOO3,
    VO_CARD_VSA100,     /* Voodoo4 / Voodoo5 */
    VO_CARD_UMA,        /* Banshee or later, model unknown */
    VO_CARD_OTHER       /* 'name' as the driver gave it */
};

/* PCI devices of vendor 121Ah found in the system (src/pci.c), as bits. */
#define VO_PCI_BANSHEE 1u
#define VO_PCI_VOODOO3 2u
#define VO_PCI_VSA100  4u
#define VO_PCI_VOODOO  8u
#define VO_PCI_VOODOO2 16u

typedef struct {
    int kind;
    int sli;            /* two boards acting as one (Voodoo, Voodoo2) */
    int boards;         /* boards Glide sees; 0 = unknown */
    int board;          /* the one in use, from 0 */
    int chips;          /* VSA-100 chips; 0 = unknown */
    int fb_mb, tex_mb;  /* separate frame buffer and texture memory; 0 = unknown */
    int tmus;           /* texture units sharing tex_mb equally; 0 = unknown */
    int uma_mb;         /* unified memory per chip; 0 = unknown */
    char name[16];      /* VO_CARD_OTHER */
} vo_card;

/* Banshee and later: one memory for frame buffer and textures. */
int vo_card_is_uma(const vo_card *c);

/* The Voodoo2 driver tells Glide 2 games it drives a first generation Voodoo.
 * 1 = it is a Voodoo2, going by the PCI bus; with both generations installed,
 * by the minor version of the Glide DLL (2.5x drives the Voodoo2). */
int vo_card_is_voodoo2(unsigned pci_bits, unsigned driver_minor);

/* Card kind of a unified memory device from the PCI bits; VO_CARD_UMA if the
 * bits name none or more than one. */
int vo_card_kind_from_pci(unsigned bits);

/* Kind, chips from the Glide 3 GR_HARDWARE string. */
void vo_card_from_hardware(vo_card *c, const char *hardware);

/* The overlay line, e.g. "2X VOODOO2 12MB SLI". Empty if nothing is known. */
void vo_card_line(const vo_card *c, char *out, unsigned size);

#endif
