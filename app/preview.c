/* voodoo-osd.exe - the live preview. The text is the same lines (src/lines.c) and
 * the same rectangles (src/scene.c) the proxy draws, painted the way the Glide
 * renderer does: a half transparent black box, or a black shadow one pixel
 * down and right, then the names, then the values. The whole picture goes
 * through the gamma of the card (1.3 unless a game changes it), because the
 * orange of the names looks brighter on the monitor than its value says. */
#include "app.h"
#include "vo_image.h"

#define MAX_SCREEN (1600UL * 1200UL)
#define SAMPLE_GAMMA 1300UL

static unsigned long *g_full;           /* the sample screen, 0x00RRGGBB, framebuffer values */

static unsigned long mix(unsigned long a, unsigned long b, int k, int n)
{
    unsigned long r = (((a >> 16) & 255) * (unsigned long)(n - k) + ((b >> 16) & 255) * (unsigned long)k) / (unsigned long)n;
    unsigned long g = (((a >> 8) & 255) * (unsigned long)(n - k) + ((b >> 8) & 255) * (unsigned long)k) / (unsigned long)n;
    unsigned long bl = ((a & 255) * (unsigned long)(n - k) + (b & 255) * (unsigned long)k) / (unsigned long)n;

    return (r << 16) | (g << 8) | bl;
}

/* A dim game-like picture: sky, horizon, floor and two walls. */
static void backdrop(int w, int h)
{
    int x, y, horizon = h * 5 / 12;

    for (y = 0; y < h; y++) {
        unsigned long row = y < horizon ? mix(0x101C40UL, 0x3A5080UL, y, horizon)
                                         : mix(0x40342AUL, 0x120E0AUL, y - horizon, h - horizon);

        for (x = 0; x < w; x++) {
            unsigned long c = row;

            if (y >= horizon && y < horizon + h / 10 && ((x / (w / 16 + 1)) & 1) == 0)
                c = mix(c, 0x707070UL, 1, 3);   /* far wall */
            if (x < w / 6 && y > h / 8 && y < h * 3 / 4)
                c = mix(c, 0x806040UL, 2, 5);   /* near wall */
            g_full[(unsigned long)y * (unsigned long)w + (unsigned long)x] = c;
        }
    }
}

static void fill(int w, int h, int x0, int y0, int x1, int y1, unsigned long rgb)
{
    int x, y;

    if (x1 > w)
        x1 = w;
    if (y1 > h)
        y1 = h;
    for (y = y0 < 0 ? 0 : y0; y < y1; y++)
        for (x = x0 < 0 ? 0 : x0; x < x1; x++)
            g_full[(unsigned long)y * (unsigned long)w + (unsigned long)x] = rgb;
}

static void darken(int w, int h, const vo_rect *r)
{
    int x, y, x1 = r->x1 > w ? w : r->x1, y1 = r->y1 > h ? h : r->y1;

    for (y = r->y0; y < y1; y++) {
        for (x = r->x0; x < x1; x++) {
            unsigned long *p = &g_full[(unsigned long)y * (unsigned long)w + (unsigned long)x];
            unsigned long c = *p;
            /* black, alpha 128: what is behind keeps 127/255 */
            unsigned long r2 = (((c >> 16) & 255) * (255UL - VO_BG_ALPHA) + 127UL) / 255UL;
            unsigned long g2 = (((c >> 8) & 255) * (255UL - VO_BG_ALPHA) + 127UL) / 255UL;
            unsigned long b2 = ((c & 255) * (255UL - VO_BG_ALPHA) + 127UL) / 255UL;

            *p = (r2 << 16) | (g2 << 8) | b2;
        }
    }
}

/* The numbers a Voodoo2 SLI pair would show in a game. */
static void sample(const cfg_t *c, int w, int h, vo_lines_in *in)
{
    char *p = (char *)in;
    unsigned i;

    for (i = 0; i < sizeof *in; i++)
        p[i] = 0;
    in->status = "";
    in->visible = 1;
    in->show_fps = (int)cfg_num(c, VO_O_FPS);
    in->show_frame = (int)cfg_num(c, VO_O_FRAMETIME);
    in->show_stats = (int)cfg_num(c, VO_O_STATS_SHOW);
    in->hires = 1;
    in->show_res = (int)cfg_num(c, VO_O_RESOLUTION);
    in->show_mem = (int)cfg_num(c, VO_O_MEMORY);
    in->show_ram = (int)cfg_num(c, VO_O_RAM);
    in->show_info = (int)cfg_num(c, VO_O_INFO);
    in->fps10 = 874;
    in->frame100 = 1144;
    in->have_session = 1;
    in->low1_10 = 625;
    in->low01_10 = 483;
    in->width = (unsigned long)w;
    in->height = (unsigned long)h;
    in->refresh_hz = 75;
    in->card.kind = VO_CARD_VOODOO2;
    in->card.sli = 1;
    in->card.boards = 1;
    in->card.fb_mb = 4;
    in->card.tex_mb = 8;
    in->card.tmus = 2;
    in->fb_used = 3145728UL;
    in->tex_used[0] = 2726297UL;
    in->tex_used[1] = 2621440UL;
    in->ram_used_mb = 41;
    in->ram_total_mb = 96;
    in->version = "2.56.0.459";
}

static void style_of(const cfg_t *c, vo_style *st)
{
    st->size = (int)cfg_num(c, VO_O_SIZE);
    st->corner = (int)cfg_num(c, VO_O_CORNER);
    st->margin = (int)cfg_num(c, VO_O_MARGIN);
    st->background = (int)cfg_num(c, VO_O_BACKGROUND);
    st->rgb = vo_opt_color_rgb((int)cfg_num(c, VO_O_COLOR));
    st->key_rgb = vo_opt_label_rgb((int)cfg_num(c, VO_O_LABEL_COLOR));
}

static void paint(const vo_scene *s, int w, int h)
{
    int i;

    if (s->background) {
        darken(w, h, &s->box);
    } else {
        for (i = 0; i < s->n; i++)      /* the shadow first */
            fill(w, h, s->r[i].x0 + 1, s->r[i].y0 + 1, s->r[i].x1 + 1, s->r[i].y1 + 1, 0);
    }
    for (i = 0; i < s->n; i++)
        fill(w, h, s->r[i].x0, s->r[i].y0, s->r[i].x1, s->r[i].y1,
             i < s->nkey ? s->key_rgb : s->rgb);
}

static void through_gamma(int w, int h)
{
    unsigned char t[256];
    unsigned long i, n = (unsigned long)w * (unsigned long)h;

    vo_gamma_table(t, SAMPLE_GAMMA);
    for (i = 0; i < n; i++) {
        unsigned long c = g_full[i];

        g_full[i] = ((unsigned long)t[(c >> 16) & 255] << 16) |
                    ((unsigned long)t[(c >> 8) & 255] << 8) | t[c & 255];
    }
}

/* Mean color of the source rectangle. */
static unsigned long average(int w, int x0, int y0, int x1, int y1)
{
    unsigned long r = 0, g = 0, b = 0, n = 0;
    int x, y;

    for (y = y0; y < y1; y++) {
        for (x = x0; x < x1; x++) {
            unsigned long c = g_full[(unsigned long)y * (unsigned long)w + (unsigned long)x];

            r += (c >> 16) & 255;
            g += (c >> 8) & 255;
            b += c & 255;
            n++;
        }
    }
    if (n == 0)
        return 0;
    return ((r / n) << 16) | ((g / n) << 8) | (b / n);
}

void pv_render(const cfg_t *c, int w, int h, int zoom, unsigned long *panel)
{
    static vo_scene scene;
    static char lines[VO_LINES_MAX][VO_LINES_CHARS];
    unsigned long keys[VO_LINES_MAX];
    vo_lines_in in;
    vo_style st;
    int n;
    unsigned long i;

    for (i = 0; i < (unsigned long)PV_W * PV_H; i++)
        panel[i] = 0x808080UL;
    if (w < 320 || h < 200 || (unsigned long)w * (unsigned long)h > MAX_SCREEN)
        return;
    if (g_full == NULL)
        g_full = (unsigned long *)VirtualAlloc(NULL, MAX_SCREEN * sizeof *g_full,
                                               MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE);
    if (g_full == NULL)
        return;
    backdrop(w, h);
    sample(c, w, h, &in);
    n = vo_lines_build(lines, keys, VO_LINES_MAX, &in);
    style_of(c, &st);
    vo_scene_build(&scene, lines, keys, n, &st, w, h);
    paint(&scene, w, h);
    through_gamma(w, h);
    {
        int rx = 0, ry = 0, rw = w, rh = h, dw, dh, left, top, x, y;

        if (zoom) {                 /* the overlay and a margin around it, as large as fits */
            rx = scene.box.x0 - 6;
            ry = scene.box.y0 - 6;
            rw = scene.box.x1 - scene.box.x0 + 12;
            rh = scene.box.y1 - scene.box.y0 + 12;
            if (rx < 0) {
                rw += rx;
                rx = 0;
            }
            if (ry < 0) {
                rh += ry;
                ry = 0;
            }
            if (rx + rw > w)
                rw = w - rx;
            if (ry + rh > h)
                rh = h - ry;
            if (rw < 1 || rh < 1) {
                rx = ry = 0;
                rw = w;
                rh = h;
            }
        }
        if (rw <= PV_W && rh <= PV_H) {     /* whole pixels, enlarged by a whole number */
            int k = PV_W / rw < PV_H / rh ? PV_W / rw : PV_H / rh;

            k = k > 4 ? 4 : k;
            dw = rw * k;
            dh = rh * k;
        } else if (rw * PV_H > rh * PV_W) {
            dw = PV_W;
            dh = rh * PV_W / rw;
        } else {
            dh = PV_H;
            dw = rw * PV_H / rh;
        }
        left = (PV_W - dw) / 2;
        top = (PV_H - dh) / 2;
        for (y = 0; y < dh; y++) {
            for (x = 0; x < dw; x++) {
                int x0 = rx + x * rw / dw, x1 = rx + (x + 1) * rw / dw;
                int y0 = ry + y * rh / dh, y1 = ry + (y + 1) * rh / dh;

                panel[(unsigned long)(top + y) * PV_W + (unsigned long)(left + x)] =
                    average(w, x0, y0, x1 > x0 ? x1 : x0 + 1, y1 > y0 ? y1 : y0 + 1);
            }
        }
    }
}
