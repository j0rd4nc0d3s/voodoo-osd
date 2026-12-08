/* Host-side test of src/card.c. Run with: make test */
#include <stdio.h>
#include <string.h>
#include "vo_card.h"

static int failed;

static void expect(int line, const vo_card *c, const char *want)
{
    char got[40];

    vo_card_line(c, got, sizeof got);
    if (strcmp(got, want) != 0) {
        printf("FAIL line %d: got '%s', want '%s'\n", line, got, want);
        failed++;
    }
}
#define EXPECT(want) expect(__LINE__, &c, want)
#define CHECK(x) do { if (!(x)) { printf("FAIL line %d: %s\n", __LINE__, #x); failed++; } } while (0)

static void reset(vo_card *c, int kind)
{
    memset(c, 0, sizeof *c);
    c->kind = kind;
    c->boards = 1;
}

static void hw(vo_card *c, const char *s)
{
    reset(c, VO_CARD_NONE);
    vo_card_from_hardware(c, s);
}

int main(void)
{
    vo_card c;

    reset(&c, VO_CARD_NONE);            EXPECT("");
    reset(&c, VO_CARD_VOODOO); c.fb_mb = 2; c.tex_mb = 2;   EXPECT("VOODOO 4MB SLI OFF");
    reset(&c, VO_CARD_VOODOO2); c.fb_mb = 4; c.tex_mb = 8;  EXPECT("VOODOO2 12MB SLI OFF");
    c.sli = 1;                                              EXPECT("2X VOODOO2 12MB SLI");
    reset(&c, VO_CARD_VOODOO2); c.fb_mb = 4; c.tex_mb = 8; c.boards = 2; c.board = 1;
    EXPECT("VOODOO2 12MB SLI OFF BOARD 2/2");
    reset(&c, VO_CARD_RUSH); c.fb_mb = 2; c.tex_mb = 4;     EXPECT("VOODOO RUSH 6MB");
    reset(&c, VO_CARD_BANSHEE); c.uma_mb = 16;              EXPECT("BANSHEE 16MB UMA");
    reset(&c, VO_CARD_VOODOO3);                             EXPECT("VOODOO3 UMA");
    reset(&c, VO_CARD_VSA100); c.chips = 1; c.uma_mb = 32;  EXPECT("VOODOO4/5 1 CHIP 32MB UMA");
    c.chips = 2;                        EXPECT("VOODOO4/5 2 CHIPS 32MB/CHIP UMA");
    c.chips = 4;                        EXPECT("VOODOO4/5 4 CHIPS 32MB/CHIP UMA");
    reset(&c, VO_CARD_VSA100);                              EXPECT("VOODOO4/5 UMA");
    reset(&c, VO_CARD_UMA);                                 EXPECT("BANSHEE OR LATER UMA");

    hw(&c, "Voodoo Graphics");      CHECK(c.kind == VO_CARD_VOODOO);
    hw(&c, "Voodoo Rush");          CHECK(c.kind == VO_CARD_RUSH);
    hw(&c, "Voodoo2");              CHECK(c.kind == VO_CARD_VOODOO2);
    hw(&c, "Voodoo Banshee (tm)");  CHECK(c.kind == VO_CARD_BANSHEE);
    hw(&c, "Voodoo3 (tm)");         CHECK(c.kind == VO_CARD_VOODOO3);
    hw(&c, "Voodoo4 (tm)");         CHECK(c.kind == VO_CARD_VSA100 && c.chips == 1);
    hw(&c, "Voodoo5 5500 (tm)");    CHECK(c.kind == VO_CARD_VSA100 && c.chips == 2);
    hw(&c, "Voodoo5 6000 (tm)");    CHECK(c.kind == VO_CARD_VSA100 && c.chips == 4);
    hw(&c, "ERROR");                CHECK(c.kind == VO_CARD_NONE);
    hw(&c, "");                     CHECK(c.kind == VO_CARD_NONE);
    hw(&c, NULL);                   CHECK(c.kind == VO_CARD_NONE);
    hw(&c, "Some very long unknown board name");
    CHECK(c.kind == VO_CARD_OTHER && strcmp(c.name, "Some very long ") == 0);

    CHECK(vo_card_kind_from_pci(VO_PCI_BANSHEE) == VO_CARD_BANSHEE);
    CHECK(vo_card_kind_from_pci(VO_PCI_VOODOO3) == VO_CARD_VOODOO3);
    CHECK(vo_card_kind_from_pci(VO_PCI_VSA100) == VO_CARD_VSA100);
    CHECK(vo_card_kind_from_pci(0) == VO_CARD_UMA);
    CHECK(vo_card_kind_from_pci(VO_PCI_BANSHEE | VO_PCI_VSA100) == VO_CARD_UMA);

    /* the other PCI bits do not change the unified memory model */
    CHECK(vo_card_kind_from_pci(VO_PCI_VOODOO3 | VO_PCI_VOODOO2) == VO_CARD_VOODOO3);
    /* a Voodoo2 that Glide 2 calls a Voodoo */
    CHECK(vo_card_is_voodoo2(VO_PCI_VOODOO2, 56));
    CHECK(vo_card_is_voodoo2(VO_PCI_VOODOO2, 0));       /* version unknown */
    CHECK(!vo_card_is_voodoo2(VO_PCI_VOODOO, 48));
    CHECK(!vo_card_is_voodoo2(0, 56));
    /* both cards installed: the driver in use decides */
    CHECK(vo_card_is_voodoo2(VO_PCI_VOODOO | VO_PCI_VOODOO2, 56));
    CHECK(!vo_card_is_voodoo2(VO_PCI_VOODOO | VO_PCI_VOODOO2, 48));

    if (failed == 0)
        printf("all card tests passed\n");
    return failed != 0;
}
