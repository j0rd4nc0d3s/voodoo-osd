/* voodoo-osd - names the card and writes its overlay line. Plain C. */
#include "vo.h"
#include "vo_card.h"

int vo_card_is_uma(const vo_card *c)
{
    return c->kind >= VO_CARD_BANSHEE && c->kind <= VO_CARD_UMA;
}

int vo_card_is_voodoo2(unsigned pci_bits, unsigned driver_minor)
{
    return (pci_bits & VO_PCI_VOODOO2) != 0 &&
           ((pci_bits & VO_PCI_VOODOO) == 0 || driver_minor >= 50);
}

int vo_card_kind_from_pci(unsigned bits)
{
    switch (bits & (VO_PCI_BANSHEE | VO_PCI_VOODOO3 | VO_PCI_VSA100)) {
    case VO_PCI_BANSHEE: return VO_CARD_BANSHEE;
    case VO_PCI_VOODOO3: return VO_CARD_VOODOO3;
    case VO_PCI_VSA100:  return VO_CARD_VSA100;
    default:             return VO_CARD_UMA;
    }
}

static int has(const char *s, const char *part)
{
    unsigned i;

    for (; *s != '\0'; s++) {
        for (i = 0; part[i] != '\0' && s[i] == part[i]; i++)
            ;
        if (part[i] == '\0')
            return 1;
    }
    return 0;
}

void vo_card_from_hardware(vo_card *c, const char *hardware)
{
    if (hardware == NULL || hardware[0] == '\0' || has(hardware, "ERROR"))
        return;
    if (has(hardware, "Voodoo5") || has(hardware, "Voodoo4")) {
        c->kind = VO_CARD_VSA100;
        if (has(hardware, "6000"))
            c->chips = 4;
        else if (has(hardware, "5500"))
            c->chips = 2;
        else if (has(hardware, "Voodoo4"))
            c->chips = 1;
    } else if (has(hardware, "Voodoo3")) {
        c->kind = VO_CARD_VOODOO3;
    } else if (has(hardware, "Banshee")) {
        c->kind = VO_CARD_BANSHEE;
    } else if (has(hardware, "Voodoo2")) {
        c->kind = VO_CARD_VOODOO2;
    } else if (has(hardware, "Rush")) {
        c->kind = VO_CARD_RUSH;
    } else if (has(hardware, "Voodoo")) {
        c->kind = VO_CARD_VOODOO;
    } else {
        c->kind = VO_CARD_OTHER;
        vo_strlcpy(c->name, sizeof c->name, hardware);
    }
}

static void cat_num(char *d, unsigned size, int v)
{
    char num[12];
    unsigned i = sizeof num - 1;
    unsigned long u = v > 0 ? (unsigned long)v : 0;

    num[i] = '\0';
    do {
        num[--i] = (char)('0' + u % 10UL);
        u /= 10UL;
    } while (u != 0 && i > 0);
    vo_strlcat(d, size, num + i);
}

static const char *kind_name(const vo_card *c)
{
    switch (c->kind) {
    case VO_CARD_VOODOO:  return "VOODOO";
    case VO_CARD_RUSH:    return "VOODOO RUSH";
    case VO_CARD_AT3D:    return "AT3D";
    case VO_CARD_VOODOO2: return "VOODOO2";
    case VO_CARD_BANSHEE: return "BANSHEE";
    case VO_CARD_VOODOO3: return "VOODOO3";
    case VO_CARD_VSA100:  return "VOODOO4/5";
    case VO_CARD_UMA:     return "BANSHEE OR LATER";
    case VO_CARD_OTHER:   return c->name;
    default:              return "";
    }
}

void vo_card_line(const vo_card *c, char *out, unsigned size)
{
    int voodoo = c->kind == VO_CARD_VOODOO || c->kind == VO_CARD_VOODOO2;

    vo_strlcpy(out, size, "");
    if (c->kind == VO_CARD_NONE)
        return;
    /* SLI = two boards acting as one: "2X VOODOO2 12MB SLI" (memory is per board) */
    if (voodoo && c->sli)
        vo_strlcpy(out, size, "2X ");
    vo_strlcat(out, size, kind_name(c));
    if (vo_card_is_uma(c)) {
        if (c->chips > 0) {
            vo_strlcat(out, size, " ");
            cat_num(out, size, c->chips);
            vo_strlcat(out, size, c->chips == 1 ? " CHIP" : " CHIPS");
        }
        if (c->uma_mb > 0) {
            vo_strlcat(out, size, " ");
            cat_num(out, size, c->uma_mb);
            vo_strlcat(out, size, c->chips > 1 ? "MB/CHIP" : "MB");
        }
        vo_strlcat(out, size, " UMA");
    } else if (c->fb_mb + c->tex_mb > 0) {   /* total: tells 8 MB from 12 MB cards */
        vo_strlcat(out, size, " ");
        cat_num(out, size, c->fb_mb + c->tex_mb);
        vo_strlcat(out, size, "MB");
    }
    if (voodoo)
        vo_strlcat(out, size, c->sli ? " SLI" : " SLI OFF");
    if (c->boards > 1) {
        vo_strlcat(out, size, " BOARD ");
        cat_num(out, size, c->board + 1);
        vo_strlcat(out, size, "/");
        cat_num(out, size, c->boards);
    }
}
