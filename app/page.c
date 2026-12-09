/* voodoo-osd.exe - the Overlay page of the window. */
#include "app.h"

static const bind_t binds[] = {
    { IDC_ENABLED, VO_O_ENABLED, B_CHECK, 0, 0 },
    { IDC_VISIBLE, VO_O_START_VISIBLE, B_CHECK, 0, 0 },
    { IDC_RENDERER, VO_O_RENDERER, B_CHOICE, IDS_RENDERER, 0 },
    { IDC_OVL_SIZE, VO_O_SIZE, B_SIZE, 0, 0 },
    { IDC_CORNER, VO_O_CORNER, B_CHOICE, IDS_CORNER, 0 },
    { IDC_MARGIN, VO_O_MARGIN, B_NUM, 0, IDC_MARGIN_SPIN },
    { IDC_COLOR, VO_O_COLOR, B_CHOICE, IDS_COLOR, 0 },
    { IDC_LABEL, VO_O_LABEL_COLOR, B_CHOICE, IDS_LABEL, 0 },
    { IDC_BACKGROUND, VO_O_BACKGROUND, B_CHECK, 0, 0 },
    { IDC_HOT_ALT, VO_O_HOTKEY_ALT, B_ALT, 0, 0 },
    { IDC_HOT_KEY, VO_O_HOTKEY_KEY, B_KEY, 0, 0 },
    { IDC_AB_ALT, VO_O_AB_ALT, B_ALT, 0, 0 },
    { IDC_AB_KEY, VO_O_AB_KEY, B_KEY, 0, 0 },
    { IDC_AB_SHIFT, VO_O_AB_SHIFT, B_CHECK, 0, 0 },
    { IDC_L_FPS, VO_O_FPS, B_CHECK, 0, 0 },
    { IDC_L_FRAME, VO_O_FRAMETIME, B_CHECK, 0, 0 },
    { IDC_L_INFO, VO_O_INFO, B_CHECK, 0, 0 },
    { IDC_L_RES, VO_O_RESOLUTION, B_CHECK, 0, 0 },
    { IDC_L_MEM, VO_O_MEMORY, B_CHECK, 0, 0 },
    { IDC_L_RAM, VO_O_RAM, B_CHECK, 0, 0 },
    { IDC_L_STATS, VO_O_STATS_SHOW, B_CHECK, 0, 0 }
};
#define NBINDS ((int)(sizeof binds / sizeof binds[0]))

static const struct { int w, h; const char *name; } screens[] = {
    { 640, 480, "640x480" }, { 800, 600, "800x600" }, { 1024, 768, "1024x768" },
    { 1280, 1024, "1280x1024" }, { 1600, 1200, "1600x1200" }
};
#define NSCREENS ((int)(sizeof screens / sizeof screens[0]))

static cfg_t *g_cfg;
static int g_busy;                      /* the controls are being set by the program */
static int g_screen = 1;                /* index in screens[] */
static int g_zoom = 1;                  /* the overlay at a readable size, not the whole screen */
static unsigned long g_panel[PV_W * PV_H];
static int g_panel_ok;

void app_str(UINT id, char *out, unsigned size)
{
    out[0] = '\0';
    if (LoadStringA(g_inst, id, out, (int)size) == 0)
        out[0] = '\0';
}

static void paint_preview(HWND dlg)
{
    InvalidateRect(GetDlgItem(dlg, IDC_PREVIEW), NULL, FALSE);
    g_panel_ok = 0;
}

static void refresh(HWND dlg)
{
    g_busy = 1;
    bind_load(dlg, g_cfg, binds, NBINDS);
    (void)SendDlgItemMessageA(dlg, IDC_RESOLUTION, CB_SETCURSEL, (WPARAM)g_screen, 0);
    CheckRadioButton(dlg, IDC_ZOOM_FIT, IDC_ZOOM_REAL, g_zoom ? IDC_ZOOM_REAL : IDC_ZOOM_FIT);
    g_busy = 0;
    paint_preview(dlg);
}

static void draw_preview(const DRAWITEMSTRUCT *d)
{
    BITMAPINFO bi;
    unsigned i;
    char *p = (char *)&bi;

    if (!g_panel_ok) {
        pv_render(g_cfg, screens[g_screen].w, screens[g_screen].h, g_zoom, g_panel);
        g_panel_ok = 1;
    }
    for (i = 0; i < sizeof bi; i++)
        p[i] = 0;
    bi.bmiHeader.biSize = sizeof bi.bmiHeader;
    bi.bmiHeader.biWidth = PV_W;
    bi.bmiHeader.biHeight = -PV_H;          /* top down */
    bi.bmiHeader.biPlanes = 1;
    bi.bmiHeader.biBitCount = 32;
    bi.bmiHeader.biCompression = BI_RGB;
    (void)StretchDIBits(d->hDC, 0, 0, PV_W, PV_H, 0, 0, PV_W, PV_H, g_panel, &bi,
                        DIB_RGB_COLORS, SRCCOPY);
}

static void size_preview(HWND dlg)
{
    HWND c = GetDlgItem(dlg, IDC_PREVIEW);
    RECT r;
    POINT pt;

    GetWindowRect(c, &r);
    pt.x = r.left;
    pt.y = r.top;
    ScreenToClient(dlg, &pt);
    (void)MoveWindow(c, pt.x, pt.y, PV_W + 2, PV_H + 2, TRUE);   /* exact pixels, plus the border */
}

BOOL CALLBACK page_proc(HWND dlg, UINT msg, WPARAM wp, LPARAM lp)
{
    int i, ctl, code, r;

    switch (msg) {
    case WM_INITDIALOG:
        g_cfg = (cfg_t *)lp;
        bind_fill(dlg, binds, NBINDS);
        for (i = 0; i < NSCREENS; i++)
            bind_combo_add(dlg, IDC_RESOLUTION, screens[i].name);
        size_preview(dlg);
        refresh(dlg);
        return TRUE;
    case WM_APP_REFRESH:
        refresh(dlg);
        return TRUE;
    case WM_DRAWITEM:
        if (wp == IDC_PREVIEW) {
            draw_preview((const DRAWITEMSTRUCT *)lp);
            return TRUE;
        }
        return FALSE;
    case WM_COMMAND:
        ctl = LOWORD(wp);
        code = HIWORD(wp);
        if (g_busy)
            return FALSE;
        if (ctl == IDC_RESOLUTION && code == CBN_SELCHANGE) {
            i = (int)SendDlgItemMessageA(dlg, ctl, CB_GETCURSEL, 0, 0);
            if (i >= 0 && i < NSCREENS)
                g_screen = i;
            paint_preview(dlg);
            return TRUE;
        }
        if (ctl == IDC_ZOOM_FIT || ctl == IDC_ZOOM_REAL) {
            g_zoom = ctl == IDC_ZOOM_REAL;
            paint_preview(dlg);
            return TRUE;
        }
        g_busy = 1;                     /* the controls reloaded here are not user changes */
        r = bind_command(dlg, g_cfg, binds, NBINDS, ctl, code);
        g_busy = 0;
        if (r == 2) {
            paint_preview(dlg);
            (void)SendMessageA(GetParent(dlg), WM_APP_CHANGED, 0, 0);
        }
        return r != 0;
    default:
        return FALSE;
    }
}
