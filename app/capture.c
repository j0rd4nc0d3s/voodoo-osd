/* voodoo-osd.exe - the Capture page: benchmark recording, the statistics left
 * out at the start, screenshots (key, format, gamma with a sample) and the
 * folders where files are saved. */
#include "app.h"
#include <objbase.h>
#include <shlobj.h>
#include "vo_image.h"

#ifndef TBM_GETPOS
#define TBM_GETPOS (WM_USER)
#define TBM_SETPOS (WM_USER + 5)
#define TBM_SETRANGE (WM_USER + 6)
#endif

#define SAMPLE_W 256
#define SAMPLE_H 16

static const bind_t binds[] = {
    { IDC_BENCH_ALT, VO_O_BENCH_ALT, B_ALT, 0, 0 },
    { IDC_BENCH_KEY, VO_O_BENCH_KEY, B_KEY, 0, 0 },
    { IDC_BENCH_FRAMES, VO_O_BENCH_MAX_FRAMES, B_NUM, 0, 0 },
    { IDC_BENCH_FILES, VO_O_BENCH_MAX_FILES, B_NUM, 0, IDC_BENCH_FILES_SPIN },
    { IDC_SKIP, VO_O_SKIP_SECONDS, B_NUM, 0, IDC_SKIP_SPIN },
    { IDC_SHOT_ALT, VO_O_SHOT_ALT, B_ALT, 0, 0 },
    { IDC_SHOT_KEY, VO_O_SHOT_KEY, B_KEY, 0, 0 },
    { IDC_SHOT_FORMAT, VO_O_SHOT_FORMAT, B_CHOICE, IDS_FORMAT, 0 },
    { IDC_SHOT_OVERLAY, VO_O_SHOT_OVERLAY, B_CHECK, 0, 0 }
};
#define NBINDS ((int)(sizeof binds / sizeof binds[0]))

static cfg_t *g_cfg;
static int g_busy;

/* ---- gamma ---- */

#define DEFAULT_GAMMA 1300UL

static int gamma_is_auto(void)
{
    return lstrcmpA(g_cfg->cur[VO_O_SHOT_GAMMA], "auto") == 0;
}

static unsigned long gamma_milli(void)
{
    unsigned long v = gamma_is_auto() ? 0 : vo_gamma_parse(g_cfg->cur[VO_O_SHOT_GAMMA]);

    return v != 0 ? v : DEFAULT_GAMMA;
}

static void gamma_show(HWND dlg)
{
    int on = !gamma_is_auto();
    unsigned long m = gamma_milli();

    CheckRadioButton(dlg, IDC_GAMMA_AUTO, IDC_GAMMA_FIXED, on ? IDC_GAMMA_FIXED : IDC_GAMMA_AUTO);
    (void)SendDlgItemMessageA(dlg, IDC_GAMMA_SLIDER, TBM_SETPOS, TRUE, (LPARAM)((m + 50UL) / 100UL));
    EnableWindow(GetDlgItem(dlg, IDC_GAMMA_SLIDER), on);
    SetDlgItemTextA(dlg, IDC_GAMMA_VALUE, on ? g_cfg->cur[VO_O_SHOT_GAMMA] : "");
    InvalidateRect(GetDlgItem(dlg, IDC_GAMMA_SAMPLE), NULL, FALSE);
}

static void gamma_from_slider(HWND dlg)
{
    LRESULT p = SendDlgItemMessageA(dlg, IDC_GAMMA_SLIDER, TBM_GETPOS, 0, 0);
    char t[8];

    t[0] = '\0';
    vo_cat_dec(t, sizeof t, (unsigned long)p * 100UL, 3);
    t[3] = '\0';                    /* "1.3": one decimal is all the slider has */
    (void)cfg_set(g_cfg, VO_O_SHOT_GAMMA, t);
}

/* The 256 shades of the frame buffer above, the same through the card's gamma below. */
static void draw_sample(const DRAWITEMSTRUCT *d)
{
    static unsigned long px[SAMPLE_W * SAMPLE_H];
    unsigned char table[256];
    BITMAPINFO bi;
    char *p = (char *)&bi;
    int x, y;
    unsigned i;

    vo_gamma_table(table, gamma_milli());
    for (y = 0; y < SAMPLE_H; y++) {
        for (x = 0; x < SAMPLE_W; x++) {
            unsigned long v = y < SAMPLE_H / 2 ? (unsigned long)x : table[x];

            px[y * SAMPLE_W + x] = (v << 16) | (v << 8) | v;
        }
    }
    for (i = 0; i < sizeof bi; i++)
        p[i] = 0;
    bi.bmiHeader.biSize = sizeof bi.bmiHeader;
    bi.bmiHeader.biWidth = SAMPLE_W;
    bi.bmiHeader.biHeight = -SAMPLE_H;
    bi.bmiHeader.biPlanes = 1;
    bi.bmiHeader.biBitCount = 32;
    bi.bmiHeader.biCompression = BI_RGB;
    (void)StretchDIBits(d->hDC, 0, 0, SAMPLE_W, SAMPLE_H, 0, 0, SAMPLE_W, SAMPLE_H, px, &bi,
                        DIB_RGB_COLORS, SRCCOPY);
}

static void size_to_pixels(HWND dlg, int ctl, int w, int h)
{
    HWND c = GetDlgItem(dlg, ctl);
    RECT r;
    POINT pt;

    GetWindowRect(c, &r);
    pt.x = r.left;
    pt.y = r.top;
    ScreenToClient(dlg, &pt);
    (void)MoveWindow(c, pt.x, pt.y, w + 2, h + 2, TRUE);
}

/* ---- folders ---- */

static const char *g_start;

static int CALLBACK browse_cb(HWND h, UINT msg, LPARAM lp, LPARAM data)
{
    (void)lp;
    (void)data;
    if (msg == BFFM_INITIALIZED && g_start != NULL && g_start[0] != '\0')
        (void)SendMessageA(h, BFFM_SETSELECTIONA, TRUE, (LPARAM)g_start);
    return 0;
}

/* The folder the person picks, or 0. */
static int pick_folder(HWND dlg, const char *start, char *out)
{
    BROWSEINFOA bi;
    char *p = (char *)&bi, title[64], name[MAX_PATH];
    LPITEMIDLIST id;
    unsigned i;
    int ok;

    for (i = 0; i < sizeof bi; i++)
        p[i] = 0;
    app_str(IDS_BROWSE_FOLDER, title, sizeof title);
    g_start = start;
    bi.hwndOwner = dlg;
    bi.pszDisplayName = name;
    bi.lpszTitle = title;
    bi.ulFlags = BIF_RETURNONLYFSDIRS;
    bi.lpfn = browse_cb;
    id = SHBrowseForFolderA(&bi);
    if (id == NULL)
        return 0;
    ok = SHGetPathFromIDListA(id, out) != 0;
    CoTaskMemFree(id);
    return ok;
}

static void choose_folder(HWND dlg, int opt, int edit)
{
    char path[MAX_PATH], msg[200], t[48];
    const char *why;

    if (!pick_folder(dlg, g_cfg->cur[opt], path))
        return;
    if (cfg_set(g_cfg, opt, path)) {
        SetDlgItemTextA(dlg, edit, g_cfg->cur[opt]);
        (void)SendMessageA(GetParent(dlg), WM_APP_CHANGED, 0, 0);
        return;
    }
    why = vo_out_check(path);
    app_str(IDS_FOLDER_REFUSED, msg, sizeof msg);
    vo_strlcat(msg, sizeof msg, why != NULL ? why : "?");
    app_str(IDS_TITLE, t, sizeof t);
    (void)MessageBoxA(dlg, msg, t, MB_OK | MB_ICONWARNING);
}

static void default_folder(HWND dlg, int opt, int edit)
{
    (void)cfg_set(g_cfg, opt, "");
    SetDlgItemTextA(dlg, edit, "");
    (void)SendMessageA(GetParent(dlg), WM_APP_CHANGED, 0, 0);
}

/* ---- keys that clash ---- */

static int key_alt(int key_opt, int alt_opt, int *alt)
{
    const char *k = g_cfg->cur[key_opt];
    int vk = lstrcmpA(k, "none") == 0 ? 0 : vo_opt_key_parse(k);

    *alt = (int)cfg_num(g_cfg, alt_opt);
    return vk;
}

static void warn(HWND dlg)
{
    vo_keys k;
    unsigned clash;
    char t[300], more[120];

    k.hot_vk = key_alt(VO_O_HOTKEY_KEY, VO_O_HOTKEY_ALT, &k.hot_alt);
    k.ab_vk = key_alt(VO_O_AB_KEY, VO_O_AB_ALT, &k.ab_alt);
    k.ab_shift = (int)cfg_num(g_cfg, VO_O_AB_SHIFT);
    k.bench_vk = key_alt(VO_O_BENCH_KEY, VO_O_BENCH_ALT, &k.bench_alt);
    k.shot_vk = key_alt(VO_O_SHOT_KEY, VO_O_SHOT_ALT, &k.shot_alt);
    clash = vo_opt_conflicts(&k);
    t[0] = '\0';
    if (clash & VO_CONFLICT_AB) {
        app_str(IDS_CONFLICT_AB, more, sizeof more);
        vo_strlcat(t, sizeof t, more);
    }
    if (clash & VO_CONFLICT_BENCH) {
        app_str(IDS_CONFLICT_BENCH, more, sizeof more);
        vo_strlcat(t, sizeof t, more);
    }
    if (clash & VO_CONFLICT_SHOT) {
        app_str(IDS_CONFLICT_SHOT, more, sizeof more);
        vo_strlcat(t, sizeof t, more);
    }
    if (t[0] == '\0')
        app_str(IDS_FOLDER_HINT, t, sizeof t);
    SetDlgItemTextA(dlg, IDC_CAP_WARN, t);
}

static void refresh(HWND dlg)
{
    g_busy = 1;
    bind_load(dlg, g_cfg, binds, NBINDS);
    SetDlgItemTextA(dlg, IDC_BENCH_DIR, g_cfg->cur[VO_O_BENCHMARKS_DIR]);
    SetDlgItemTextA(dlg, IDC_SHOT_DIR, g_cfg->cur[VO_O_SCREENSHOTS_DIR]);
    gamma_show(dlg);
    warn(dlg);
    g_busy = 0;
}

BOOL CALLBACK capture_proc(HWND dlg, UINT msg, WPARAM wp, LPARAM lp)
{
    int ctl, code, r;

    switch (msg) {
    case WM_INITDIALOG:
        g_cfg = (cfg_t *)lp;
        bind_fill(dlg, binds, NBINDS);
        (void)SendDlgItemMessageA(dlg, IDC_GAMMA_SLIDER, TBM_SETRANGE, TRUE, MAKELONG(10, 30));
        size_to_pixels(dlg, IDC_GAMMA_SAMPLE, SAMPLE_W, SAMPLE_H);
        refresh(dlg);
        return TRUE;
    case WM_APP_REFRESH:
        refresh(dlg);
        return TRUE;
    case WM_APP_VALIDATE:
        warn(dlg);
        return TRUE;
    case WM_DRAWITEM:
        if (wp == IDC_GAMMA_SAMPLE) {
            draw_sample((const DRAWITEMSTRUCT *)lp);
            return TRUE;
        }
        return FALSE;
    case WM_HSCROLL:
        if (!g_busy && (HWND)lp == GetDlgItem(dlg, IDC_GAMMA_SLIDER)) {
            gamma_from_slider(dlg);
            g_busy = 1;
            gamma_show(dlg);
            g_busy = 0;
            (void)SendMessageA(GetParent(dlg), WM_APP_CHANGED, 0, 0);
        }
        return TRUE;
    case WM_COMMAND:
        ctl = LOWORD(wp);
        code = HIWORD(wp);
        if (g_busy)
            return FALSE;
        if (ctl == IDC_GAMMA_AUTO || ctl == IDC_GAMMA_FIXED) {
            if (code != BN_CLICKED)
                return TRUE;
            if (ctl == IDC_GAMMA_AUTO)
                (void)cfg_set(g_cfg, VO_O_SHOT_GAMMA, "auto");
            else
                gamma_from_slider(dlg);
            g_busy = 1;
            gamma_show(dlg);
            g_busy = 0;
            (void)SendMessageA(GetParent(dlg), WM_APP_CHANGED, 0, 0);
            return TRUE;
        }
        if (code == BN_CLICKED) {
            switch (ctl) {
            case IDC_BENCH_BROWSE:
                choose_folder(dlg, VO_O_BENCHMARKS_DIR, IDC_BENCH_DIR);
                return TRUE;
            case IDC_SHOT_BROWSE:
                choose_folder(dlg, VO_O_SCREENSHOTS_DIR, IDC_SHOT_DIR);
                return TRUE;
            case IDC_BENCH_DEFAULT:
                default_folder(dlg, VO_O_BENCHMARKS_DIR, IDC_BENCH_DIR);
                return TRUE;
            case IDC_SHOT_DEFAULT:
                default_folder(dlg, VO_O_SCREENSHOTS_DIR, IDC_SHOT_DIR);
                return TRUE;
            default:
                break;
            }
        }
        g_busy = 1;
        r = bind_command(dlg, g_cfg, binds, NBINDS, ctl, code);
        g_busy = 0;
        if (r == 2) {
            warn(dlg);
            (void)SendMessageA(GetParent(dlg), WM_APP_CHANGED, 0, 0);
        }
        return r != 0;
    default:
        return FALSE;
    }
}
