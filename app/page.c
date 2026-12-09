/* voodoo-osd.exe - the page of the window with the Overlay options, and the
 * code that binds controls to options of the table. */
#include "app.h"

enum { B_CHECK, B_CHOICE, B_KEY, B_ALT, B_SIZE, B_NUM };

typedef struct {
    int ctl, opt, kind, strbase;
} bind_t;

static const bind_t binds[] = {
    { IDC_ENABLED, VO_O_ENABLED, B_CHECK, 0 },
    { IDC_VISIBLE, VO_O_START_VISIBLE, B_CHECK, 0 },
    { IDC_RENDERER, VO_O_RENDERER, B_CHOICE, IDS_RENDERER },
    { IDC_OVL_SIZE, VO_O_SIZE, B_SIZE, 0 },
    { IDC_CORNER, VO_O_CORNER, B_CHOICE, IDS_CORNER },
    { IDC_MARGIN, VO_O_MARGIN, B_NUM, 0 },
    { IDC_COLOR, VO_O_COLOR, B_CHOICE, IDS_COLOR },
    { IDC_LABEL, VO_O_LABEL_COLOR, B_CHOICE, IDS_LABEL },
    { IDC_BACKGROUND, VO_O_BACKGROUND, B_CHECK, 0 },
    { IDC_HOT_ALT, VO_O_HOTKEY_ALT, B_ALT, 0 },
    { IDC_HOT_KEY, VO_O_HOTKEY_KEY, B_KEY, 0 },
    { IDC_AB_ALT, VO_O_AB_ALT, B_ALT, 0 },
    { IDC_AB_KEY, VO_O_AB_KEY, B_KEY, 0 },
    { IDC_AB_SHIFT, VO_O_AB_SHIFT, B_CHECK, 0 },
    { IDC_L_FPS, VO_O_FPS, B_CHECK, 0 },
    { IDC_L_FRAME, VO_O_FRAMETIME, B_CHECK, 0 },
    { IDC_L_INFO, VO_O_INFO, B_CHECK, 0 },
    { IDC_L_RES, VO_O_RESOLUTION, B_CHECK, 0 },
    { IDC_L_MEM, VO_O_MEMORY, B_CHECK, 0 },
    { IDC_L_RAM, VO_O_RAM, B_CHECK, 0 },
    { IDC_L_STATS, VO_O_STATS_SHOW, B_CHECK, 0 }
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
static int g_zoom;
static unsigned long g_panel[PV_W * PV_H];
static int g_panel_ok;

void app_str(UINT id, char *out, unsigned size)
{
    out[0] = '\0';
    if (LoadStringA(g_inst, id, out, (int)size) == 0)
        out[0] = '\0';
}

static void combo_add(HWND dlg, int ctl, const char *text)
{
    (void)SendDlgItemMessageA(dlg, ctl, CB_ADDSTRING, 0, (LPARAM)text);
}

static void fill_keys(HWND dlg, int ctl)
{
    char t[16], none[24];
    int i;

    app_str(IDS_KEY_NONE, none, sizeof none);
    combo_add(dlg, ctl, none);
    for (i = 0; i < 26; i++) {
        t[0] = (char)('A' + i);
        t[1] = '\0';
        combo_add(dlg, ctl, t);
    }
    for (i = 0; i < 10; i++) {
        t[0] = (char)('0' + i);
        t[1] = '\0';
        combo_add(dlg, ctl, t);
    }
    for (i = 1; i <= 12; i++) {
        t[0] = '\0';
        vo_strlcpy(t, sizeof t, "F");
        vo_cat_dec(t, sizeof t, (unsigned long)i, 0);
        combo_add(dlg, ctl, t);
    }
}

static void fill_controls(HWND dlg)
{
    char t[48];
    int i, k;

    for (i = 0; i < NBINDS; i++) {
        const bind_t *b = &binds[i];

        switch (b->kind) {
        case B_CHOICE:
            for (k = 0; k <= (int)vo_opts[b->opt].max; k++) {
                app_str((UINT)(b->strbase + k), t, sizeof t);
                combo_add(dlg, b->ctl, t);
            }
            break;
        case B_KEY:
            fill_keys(dlg, b->ctl);
            break;
        case B_ALT:
            app_str(IDS_NO_ALT, t, sizeof t);
            combo_add(dlg, b->ctl, t);
            app_str(IDS_ALT_ANY, t, sizeof t);
            combo_add(dlg, b->ctl, t);
            app_str(IDS_ALT_LEFT, t, sizeof t);
            combo_add(dlg, b->ctl, t);
            break;
        case B_SIZE:
            app_str(IDS_AUTO, t, sizeof t);
            combo_add(dlg, b->ctl, t);
            for (k = 1; k <= 4; k++) {
                t[0] = '\0';
                vo_cat_dec(t, sizeof t, (unsigned long)k * 100UL, 0);
                vo_strlcat(t, sizeof t, "%");
                combo_add(dlg, b->ctl, t);
            }
            break;
        default:
            break;
        }
    }
    for (i = 0; i < NSCREENS; i++)
        combo_add(dlg, IDC_RESOLUTION, screens[i].name);
    (void)SendDlgItemMessageA(dlg, IDC_MARGIN_SPIN, UDM_SETRANGE, 0,
                              MAKELONG((short)vo_opts[VO_O_MARGIN].max, (short)vo_opts[VO_O_MARGIN].min));
    (void)SendDlgItemMessageA(dlg, IDC_MARGIN_SPIN, UDM_SETBUDDY, (WPARAM)GetDlgItem(dlg, IDC_MARGIN), 0);
}

static void load_one(HWND dlg, const bind_t *b)
{
    const char *cur = g_cfg->cur[b->opt];
    long n = cfg_num(g_cfg, b->opt);
    char t[32];
    int idx;

    switch (b->kind) {
    case B_CHECK:
        CheckDlgButton(dlg, b->ctl, n != 0 ? BST_CHECKED : BST_UNCHECKED);
        break;
    case B_CHOICE:
    case B_ALT:
        (void)SendDlgItemMessageA(dlg, b->ctl, CB_SETCURSEL, (WPARAM)(n < 0 ? 0 : n), 0);
        break;
    case B_KEY:
        if (lstrcmpA(cur, "none") == 0) {
            idx = 0;
        } else {
            idx = (int)SendDlgItemMessageA(dlg, b->ctl, CB_FINDSTRINGEXACT, (WPARAM)-1, (LPARAM)cur);
            if (idx == CB_ERR)
                idx = 0;
        }
        (void)SendDlgItemMessageA(dlg, b->ctl, CB_SETCURSEL, (WPARAM)idx, 0);
        break;
    case B_SIZE:
        t[0] = '\0';
        vo_cat_dec(t, sizeof t, (unsigned long)n, 0);
        vo_strlcat(t, sizeof t, "%");
        idx = n == 0 ? 0 : (int)SendDlgItemMessageA(dlg, b->ctl, CB_FINDSTRINGEXACT, (WPARAM)-1, (LPARAM)t);
        if (idx == CB_ERR)      /* a size written by hand in the file: keep it */
            idx = (int)SendDlgItemMessageA(dlg, b->ctl, CB_ADDSTRING, 0, (LPARAM)t);
        (void)SendDlgItemMessageA(dlg, b->ctl, CB_SETCURSEL, (WPARAM)idx, 0);
        break;
    case B_NUM:
        SetDlgItemInt(dlg, b->ctl, (UINT)n, FALSE);
        break;
    default:
        break;
    }
}

static void paint_preview(HWND dlg)
{
    InvalidateRect(GetDlgItem(dlg, IDC_PREVIEW), NULL, FALSE);
    g_panel_ok = 0;
}

void page_refresh(HWND dlg)
{
    int i;

    g_busy = 1;
    for (i = 0; i < NBINDS; i++)
        load_one(dlg, &binds[i]);
    (void)SendDlgItemMessageA(dlg, IDC_RESOLUTION, CB_SETCURSEL, (WPARAM)g_screen, 0);
    CheckRadioButton(dlg, IDC_ZOOM_FIT, IDC_ZOOM_REAL, g_zoom ? IDC_ZOOM_REAL : IDC_ZOOM_FIT);
    g_busy = 0;
    paint_preview(dlg);
}

/* The control 'ctl' changed: copy it into the settings. */
static void store(HWND dlg, const bind_t *b)
{
    char t[32];
    int idx;
    BOOL ok;
    UINT v;

    switch (b->kind) {
    case B_CHECK:
        (void)cfg_set(g_cfg, b->opt, IsDlgButtonChecked(dlg, b->ctl) == BST_CHECKED ? "1" : "0");
        break;
    case B_CHOICE:
        idx = (int)SendDlgItemMessageA(dlg, b->ctl, CB_GETCURSEL, 0, 0);
        if (idx >= 0)
            (void)cfg_set(g_cfg, b->opt, vo_opts[b->opt].names[idx]);
        break;
    case B_ALT:
        idx = (int)SendDlgItemMessageA(dlg, b->ctl, CB_GETCURSEL, 0, 0);
        t[0] = '\0';
        vo_cat_dec(t, sizeof t, (unsigned long)(idx < 0 ? 0 : idx), 0);
        (void)cfg_set(g_cfg, b->opt, t);
        break;
    case B_KEY:
        idx = (int)SendDlgItemMessageA(dlg, b->ctl, CB_GETCURSEL, 0, 0);
        if (idx == 0)
            (void)cfg_set(g_cfg, b->opt, "none");
        else if (idx > 0 && SendDlgItemMessageA(dlg, b->ctl, CB_GETLBTEXT, (WPARAM)idx, (LPARAM)t) > 0)
            (void)cfg_set(g_cfg, b->opt, t);
        break;
    case B_SIZE:
        idx = (int)SendDlgItemMessageA(dlg, b->ctl, CB_GETCURSEL, 0, 0);
        if (idx == 0) {
            (void)cfg_set(g_cfg, b->opt, "0");
        } else if (idx > 0 && SendDlgItemMessageA(dlg, b->ctl, CB_GETLBTEXT, (WPARAM)idx, (LPARAM)t) > 0) {
            unsigned i;

            for (i = 0; t[i] >= '0' && t[i] <= '9'; i++)
                ;
            t[i] = '\0';
            (void)cfg_set(g_cfg, b->opt, t);
        }
        break;
    case B_NUM:
        v = GetDlgItemInt(dlg, b->ctl, &ok, FALSE);
        if (ok) {
            t[0] = '\0';
            vo_cat_dec(t, sizeof t, (unsigned long)v, 0);
            (void)cfg_set(g_cfg, b->opt, t);
        }
        break;
    default:
        break;
    }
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
    int i, ctl, code;

    switch (msg) {
    case WM_INITDIALOG:
        g_cfg = (cfg_t *)lp;
        fill_controls(dlg);
        size_preview(dlg);
        page_refresh(dlg);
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
        for (i = 0; i < NBINDS; i++) {
            if (binds[i].ctl != ctl)
                continue;
            if (code == EN_KILLFOCUS) {         /* a number typed out of range goes back */
                g_busy = 1;
                load_one(dlg, &binds[i]);
                g_busy = 0;
                return TRUE;
            }
            if (code == BN_CLICKED || code == CBN_SELCHANGE || code == EN_CHANGE) {
                store(dlg, &binds[i]);
                paint_preview(dlg);
                (void)SendMessageA(GetParent(dlg), WM_APP, 0, 0);
            }
            return TRUE;
        }
        return FALSE;
    default:
        return FALSE;
    }
}
