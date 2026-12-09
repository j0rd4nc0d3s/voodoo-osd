/* voodoo-osd.exe - the window: the settings file, the tabs, Save / Defaults /
 * Close. Nothing stays running when it is closed; the proxies read only
 * glideovl.ini. Entry point without the C runtime. */
#include "app.h"
#include <commdlg.h>

HINSTANCE g_inst;

cfg_t app_cfg;
known_t g_known;
HWND g_pages[NPAGES];                   /* Overlay, Capture, Install, About */
static char g_tool[MAX_PATH];           /* the folder of this program, without the last backslash */
static int g_open;                      /* a settings file is loaded */
static int g_sel;                       /* the item of the profile list shown: 0 = the template */
static int g_first_tab;                 /* "/tab N": the page shown at the start */
static int g_guitest;                   /* "/guitest": drive the window and exit */

static void set_status(HWND dlg, const char *text)
{
    SetDlgItemTextA(dlg, IDC_STATUS, text);
}

/* "In this folder: glide2x 0.3.0, glide3x (not voodoo-osd)" */
static void folder_status(const char *ini, char *out, unsigned size)
{
    static const char *const names[] = { "glide2x", "glide3x" };
    char dir[MAX_PATH], path[MAX_PATH], ver[24], t[48];
    unsigned i, n, any = 0;

    vo_strlcpy(dir, sizeof dir, ini);
    for (n = vo_strlen(dir); n > 0 && dir[n - 1] != '\\'; n--)
        ;
    dir[n] = '\0';
    app_str(IDS_PROXIES, out, size);
    for (i = 0; i < 2; i++) {
        int kind;

        vo_strlcpy(path, sizeof path, dir);
        vo_strlcat(path, sizeof path, names[i]);
        vo_strlcat(path, sizeof path, ".dll");
        kind = app_dll_kind(path, ver, sizeof ver);
        if (kind == DLL_NONE)
            continue;
        if (any)
            vo_strlcat(out, size, ", ");
        any = 1;
        vo_strlcat(out, size, names[i]);
        if (kind == DLL_OURS) {
            vo_strlcat(out, size, " ");
            vo_strlcat(out, size, ver);
        } else {
            app_str(IDS_FOREIGN, t, sizeof t);
            vo_strlcat(out, size, t);
        }
    }
    if (!any) {
        app_str(IDS_NO_PROXY, t, sizeof t);
        vo_strlcat(out, size, t);
    }
}

static void update_status(HWND dlg, const char *message)
{
    char t[300], more[200];

    t[0] = '\0';
    if (message != NULL && message[0] != '\0')
        vo_strlcpy(t, sizeof t, message);
    else if (g_open && cfg_dirty(&app_cfg))
        app_str(IDS_UNSAVED, t, sizeof t);
    if (g_open) {
        folder_status(app_cfg.ini, more, sizeof more);
        vo_strlcat(t, sizeof t, "\r\n");
        vo_strlcat(t, sizeof t, more);
    }
    set_status(dlg, t);
}

static void refresh_pages(void)
{
    int i;

    for (i = 0; i < NPAGES; i++)
        (void)SendMessageA(g_pages[i], WM_APP_REFRESH, 0, 0);
}

/* ---- the profiles: the template and one entry per game ---- */

static int same_nocase(const char *a, const char *b)
{
    unsigned i;

    for (i = 0; a[i] != '\0'; i++) {
        char x = a[i], y = b[i];

        if (x >= 'A' && x <= 'Z')
            x = (char)(x + 32);
        if (y >= 'A' && y <= 'Z')
            y = (char)(y + 32);
        if (x != y)
            return 0;
    }
    return b[i] == '\0';
}

/* The folder of a path (everything before the last backslash). */
static void folder_of(const char *path, char *out, unsigned size)
{
    unsigned n = vo_strlen(path);

    while (n > 0 && path[n - 1] != '\\')
        n--;
    vo_strlcpy(out, size, path);
    out[n > 3 ? n - 1 : n] = '\0';
}

/* The glideovl.ini of profile i; "" if its folder cannot be used. A path of the list
 * is a hint, not a permission: it is checked again here. */
static int profile_ini(int i, char *ini, unsigned size)
{
    const char *dir = i == 0 ? g_tool : (i - 1 < g_known.n ? g_known.e[i - 1].path : "");

    ini[0] = '\0';
    if (dir[0] == '\0' || vo_strlen(dir) + 14 >= size || !inst_folder_ok(dir, NULL))
        return 0;
    vo_strlcpy(ini, size, dir);
    vo_strlcat(ini, size, "\\glideovl.ini");
    return 1;
}

/* "Unreal Gold [glide2x] - C:\Games\Unreal Gold\System" */
static void profile_text(int i, char *out, unsigned size)
{
    char t[64], name[40];
    const char *dir = i == 0 ? g_tool : g_known.e[i - 1].path;

    out[0] = '\0';
    if (i == 0) {
        app_str(IDS_TEMPLATE, out, size);
    } else {
        unsigned k2;

        inst_game_name(dir, name, sizeof name);
        for (k2 = 0; name[k2] != '\0'; k2++)         /* the safe name, read as words again */
            if (name[k2] == '_')
                name[k2] = ' ';
        vo_strlcpy(out, size, name);
        if (g_known.e[i - 1].missing) {
            app_str(IDS_MISSING, t, sizeof t);
            vo_strlcat(out, size, t);
        } else {
            char v[24], p[MAX_PATH];
            int any = 0, k;

            vo_strlcat(out, size, " [");
            for (k = 0; k < 2; k++) {
                vo_strlcpy(p, sizeof p, dir);
                vo_strlcat(p, sizeof p, k == 0 ? "\\glide2x.dll" : "\\glide3x.dll");
                if (app_dll_kind(p, v, sizeof v) == DLL_OURS) {
                    if (any)
                        vo_strlcat(out, size, " ");
                    vo_strlcat(out, size, k == 0 ? "glide2x" : "glide3x");
                    any = 1;
                }
            }
            if (!any) {
                app_str(IDS_NO_PROXY, t, sizeof t);
                vo_strlcat(out, size, t);
            }
            vo_strlcat(out, size, "]");
        }
    }
    vo_strlcat(out, size, " - ");
    vo_strlcat(out, size, dir);
}

/* Fills the list; the item of 'folder' (or the template) is the one shown. */
static void fill_profiles(HWND dlg, const char *folder)
{
    char t[MAX_PATH + 100];
    int i;

    (void)SendDlgItemMessageA(dlg, IDC_PROFILE, CB_RESETCONTENT, 0, 0);
    g_sel = 0;
    for (i = 0; i <= g_known.n; i++) {
        profile_text(i, t, sizeof t);
        (void)SendDlgItemMessageA(dlg, IDC_PROFILE, CB_ADDSTRING, 0, (LPARAM)t);
        if (i > 0 && folder != NULL && same_nocase(g_known.e[i - 1].path, folder))
            g_sel = i;
    }
    (void)SendDlgItemMessageA(dlg, IDC_PROFILE, CB_SETCURSEL, (WPARAM)g_sel, 0);
}

/* Shows the item of the glideovl.ini 'ini' (its folder), when it is in the list. */
static void select_for(HWND dlg, const char *ini)
{
    char dir[MAX_PATH];

    folder_of(ini, dir, sizeof dir);
    g_sel = 0;
    if (!same_nocase(dir, g_tool)) {
        int i;

        for (i = 0; i < g_known.n; i++)
            if (same_nocase(g_known.e[i].path, dir))
                g_sel = i + 1;
    }
    (void)SendDlgItemMessageA(dlg, IDC_PROFILE, CB_SETCURSEL, (WPARAM)g_sel, 0);
}

static int open_ini(HWND dlg, const char *path)
{
    const char *w;
    DWORD attr;

    if (!cfg_ini_ok(path, &w)) {
        char msg[300];

        app_str(IDS_BAD_INI, msg, sizeof msg);
        vo_strlcat(msg, sizeof msg, w != NULL ? w : "");
        update_status(dlg, msg);
        return 0;
    }
    attr = GetFileAttributesA(path);
    if (attr == INVALID_FILE_ATTRIBUTES || (attr & FILE_ATTRIBUTE_DIRECTORY)) {
        char why[160];

        app_str(IDS_NOT_FOUND, why, sizeof why);
        update_status(dlg, why);
        return 0;
    }
    if (!cfg_load(&app_cfg, path))
        return 0;
    g_open = 1;
    select_for(dlg, path);
    refresh_pages();
    update_status(dlg, NULL);
    return 1;
}

static int confirm_discard(HWND dlg)
{
    char t[120], title[32];

    if (!g_open || !cfg_dirty(&app_cfg))
        return 1;
    app_str(IDS_ASK_DISCARD, t, sizeof t);
    app_str(IDS_TITLE, title, sizeof title);
    return MessageBoxA(dlg, t, title, MB_YESNO | MB_ICONQUESTION) == IDYES;
}

/* The profile 'i' of the list was chosen. */
static void choose_profile(HWND dlg, int i)
{
    char ini[MAX_PATH];

    if (i == g_sel || i < 0 || i > g_known.n)
        return;
    if (!confirm_discard(dlg)) {
        (void)SendDlgItemMessageA(dlg, IDC_PROFILE, CB_SETCURSEL, (WPARAM)g_sel, 0);
        return;
    }
    if (!profile_ini(i, ini, sizeof ini) || GetFileAttributesA(ini) == INVALID_FILE_ATTRIBUTES) {
        char t[300];

        app_str(IDS_NO_INI_THERE, t, sizeof t);
        (void)SendDlgItemMessageA(dlg, IDC_PROFILE, CB_SETCURSEL, (WPARAM)g_sel, 0);
        update_status(dlg, t);
        return;
    }
    if (open_ini(dlg, ini)) {
        char dir[MAX_PATH];

        folder_of(ini, dir, sizeof dir);
        known_set_last(&g_known, i == 0 ? "" : dir);
        (void)known_save(&g_known);
    }
}

/* Add game...: the person picks the glideovl.ini of a game; its folder joins the list. */
static void add_game(HWND dlg)
{
    OPENFILENAMEA ofn;
    char file[MAX_PATH], filter[64], title[64], name[32], dir[MAX_PATH];
    char *p = (char *)&ofn;
    unsigned i, n;

    if (!confirm_discard(dlg))
        return;
    for (i = 0; i < sizeof ofn; i++)
        p[i] = 0;
    file[0] = '\0';
    /* "glideovl.ini" shown, "glideovl.ini" matched, then the final empty string */
    app_str(IDS_FILTER, name, sizeof name);
    n = vo_strlcpy(filter, sizeof filter - 16, name);
    filter[n++] = '\0';
    n += vo_strlcpy(filter + n, sizeof filter - n - 2, "glideovl.ini");
    filter[n++] = '\0';
    filter[n] = '\0';
    app_str(IDS_BROWSE_TITLE, title, sizeof title);
#ifdef OPENFILENAME_SIZE_VERSION_400
    ofn.lStructSize = OPENFILENAME_SIZE_VERSION_400;    /* what Windows 95 and NT 4 know */
#else
    ofn.lStructSize = sizeof ofn;
#endif
    ofn.hwndOwner = dlg;
    ofn.lpstrFilter = filter;
    ofn.lpstrFile = file;
    ofn.nMaxFile = sizeof file;
    ofn.lpstrTitle = title;
    ofn.Flags = OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST | OFN_HIDEREADONLY | OFN_NOCHANGEDIR;
    if (!GetOpenFileNameA(&ofn))
        return;
    folder_of(file, dir, sizeof dir);
    if (!cfg_ini_ok(file, NULL) || !known_add(&g_known, dir)) {
        char msg[300];
        const char *w = NULL;

        (void)cfg_ini_ok(file, &w);
        app_str(IDS_BAD_INI, msg, sizeof msg);
        vo_strlcat(msg, sizeof msg, w != NULL ? w : "");
        update_status(dlg, msg);
        return;
    }
    (void)known_save(&g_known);
    fill_profiles(dlg, dir);
    if (open_ini(dlg, file)) {
        known_set_last(&g_known, dir);
        (void)known_save(&g_known);
    }
}

static void save(HWND dlg)
{
    char err[200], msg[260];
    DWORD attr;

    if (!g_open)
        return;
    attr = GetFileAttributesA(app_cfg.ini);
    if (attr != INVALID_FILE_ATTRIBUTES && (attr & FILE_ATTRIBUTE_READONLY)) {
        app_str(IDS_READ_ONLY, msg, sizeof msg);
        update_status(dlg, msg);
        return;
    }
    if (cfg_save(&app_cfg, err, sizeof err)) {
        app_str(IDS_SAVED, msg, sizeof msg);
    } else {
        app_str(IDS_SAVE_FAILED, msg, sizeof msg);
        vo_strlcat(msg, sizeof msg, err);
    }
    update_status(dlg, msg);
}

/* Puts every page in the display area of the tab and shows the selected one. A
 * page that is not shown is also disabled, so its mnemonics and Tab stops are
 * not reachable. */
static void show_pages(HWND dlg)
{
    HWND tab = GetDlgItem(dlg, IDC_TAB);
    int sel = (int)SendMessageA(tab, TCM_GETCURSEL, 0, 0), i;
    RECT r;
    POINT pt;

    GetWindowRect(tab, &r);
    TabCtrl_AdjustRect(tab, FALSE, &r);
    pt.x = r.left;
    pt.y = r.top;
    ScreenToClient(dlg, &pt);
    for (i = 0; i < NPAGES; i++) {
        (void)SetWindowPos(g_pages[i], HWND_TOP, pt.x, pt.y, r.right - r.left, r.bottom - r.top,
                           i == sel ? SWP_SHOWWINDOW : SWP_HIDEWINDOW);
        (void)EnableWindow(g_pages[i], i == sel);
    }
}

static void add_tab(HWND dlg, int index, UINT title)
{
    TCITEMA item;
    char t[32];

    app_str(title, t, sizeof t);
    item.mask = TCIF_TEXT;
    item.pszText = t;
    (void)SendDlgItemMessageA(dlg, IDC_TAB, TCM_INSERTITEMA, (WPARAM)index, (LPARAM)&item);
}

static BOOL CALLBACK main_proc(HWND dlg, UINT msg, WPARAM wp, LPARAM lp)
{
    char exe[MAX_PATH];
    unsigned n;

    switch (msg) {
    case WM_INITDIALOG:
        InitCommonControls();
        SetWindowTextA(dlg, "voodoo-osd " VO_VERSION);
        /* where this program is, and the games it knows (the pages read the list) */
        n = GetModuleFileNameA(NULL, exe, sizeof exe);
        if (n != 0 && n < sizeof exe - 16) {
            folder_of(exe, g_tool, sizeof g_tool);
            known_load(&g_known, g_tool);
        }
        add_tab(dlg, 0, IDS_TAB_OVERLAY);
        add_tab(dlg, 1, IDS_TAB_CAPTURE);
        add_tab(dlg, 2, IDS_TAB_INSTALL);
        add_tab(dlg, 3, IDS_TAB_ABOUT);
        g_pages[0] = CreateDialogParamA(g_inst, MAKEINTRESOURCEA(IDD_OVERLAY), dlg, page_proc,
                                        (LPARAM)&app_cfg);
        g_pages[1] = CreateDialogParamA(g_inst, MAKEINTRESOURCEA(IDD_CAPTURE), dlg, capture_proc,
                                        (LPARAM)&app_cfg);
        g_pages[2] = CreateDialogParamA(g_inst, MAKEINTRESOURCEA(IDD_INSTALL), dlg, install_proc,
                                        (LPARAM)&app_cfg);
        g_pages[3] = CreateDialogParamA(g_inst, MAKEINTRESOURCEA(IDD_ABOUT), dlg, about_proc, 0);
        (void)SendMessageA(dlg, WM_SETICON, ICON_BIG,
                           (LPARAM)LoadIconA(g_inst, MAKEINTRESOURCEA(IDI_APP)));
        (void)SendMessageA(dlg, WM_SETICON, ICON_SMALL,
                           (LPARAM)LoadIconA(g_inst, MAKEINTRESOURCEA(IDI_APP)));
        if (g_first_tab > 0 && g_first_tab < NPAGES)
            (void)SendDlgItemMessageA(dlg, IDC_TAB, TCM_SETCURSEL, (WPARAM)g_first_tab, 0);
        show_pages(dlg);
        if (g_guitest)
            (void)SetTimer(dlg, 7, 800, NULL);
        /* the game it was editing last time, or the template */
        fill_profiles(dlg, g_known.last);
        n = 0;
        if (g_sel > 0) {
            char first[MAX_PATH];

            n = (unsigned)(profile_ini(g_sel, first, sizeof first) &&
                           GetFileAttributesA(first) != INVALID_FILE_ATTRIBUTES && open_ini(dlg, first));
        }
        if (!n && profile_ini(0, exe, sizeof exe))
            (void)open_ini(dlg, exe);
        if (!g_open) {                  /* no file to edit yet: the controls show the defaults */
            cfg_defaults(&app_cfg);
            refresh_pages();
        }
        return TRUE;
    case WM_TIMER:                      /* /guitest: everything is up; run the test */
        if (wp == 7) {
            (void)KillTimer(dlg, 7);
            EndDialog(dlg, app_guitest(dlg));
        }
        return TRUE;
    case WM_APP_CHANGED:                /* a control of a page changed a value */
        update_status(dlg, NULL);
        for (n = 0; n < NPAGES; n++)
            (void)SendMessageA(g_pages[n], WM_APP_VALIDATE, 0, 0);
        return TRUE;
    case WM_APP_OPEN:                   /* a page asks to edit another glideovl.ini */
        if (confirm_discard(dlg)) {
            char dir[MAX_PATH];

            folder_of((const char *)lp, dir, sizeof dir);
            fill_profiles(dlg, dir);
            if (open_ini(dlg, (const char *)lp)) {
                known_set_last(&g_known, dir);
                (void)known_save(&g_known);
            }
        }
        return TRUE;
    case WM_APP_KNOWN:                  /* the list of games changed (Install, Remove) */
        {
            char dir[MAX_PATH];

            folder_of(app_cfg.ini, dir, sizeof dir);
            fill_profiles(dlg, g_open ? dir : NULL);
        }
        return TRUE;
    case WM_NOTIFY:
        if (wp == IDC_TAB && ((NMHDR *)lp)->code == TCN_SELCHANGE)
            show_pages(dlg);
        return TRUE;
    case WM_COMMAND:
        switch (LOWORD(wp)) {
        case IDC_BROWSE:
            add_game(dlg);
            return TRUE;
        case IDC_PROFILE:
            if (HIWORD(wp) == CBN_SELCHANGE)
                choose_profile(dlg, (int)SendDlgItemMessageA(dlg, IDC_PROFILE, CB_GETCURSEL, 0, 0));
            return TRUE;
        case IDC_SAVE:
            save(dlg);
            return TRUE;
        case IDC_DEFAULTS:              /* the controls only; Save writes them */
            cfg_defaults(&app_cfg);
            refresh_pages();
            update_status(dlg, NULL);
            return TRUE;
        case IDC_CLOSE:
        case IDCANCEL:
            if (confirm_discard(dlg))
                EndDialog(dlg, 0);
            return TRUE;
        default:
            return FALSE;
        }
    default:
        return FALSE;
    }
}

/* The command line after the program name. */
static const char *arguments(const char *cmd)
{
    if (*cmd == '"') {
        for (cmd++; *cmd != '\0' && *cmd != '"'; cmd++)
            ;
        if (*cmd == '"')
            cmd++;
    } else {
        while (*cmd != '\0' && *cmd != ' ')
            cmd++;
    }
    while (*cmd == ' ')
        cmd++;
    return cmd;
}

static int is_selftest(const char *args, char *folder, unsigned size)
{
    static const char flag[] = "/selftest";
    unsigned i;

    for (i = 0; flag[i] != '\0'; i++)
        if (args[i] != flag[i])
            return 0;
    args += i;
    if (*args != ' ' && *args != '\0')
        return 0;
    while (*args == ' ')
        args++;
    if (*args == '"') {
        args++;
        for (i = 0; args[i] != '\0' && args[i] != '"' && i + 1 < size; i++)
            folder[i] = args[i];
    } else {
        for (i = 0; args[i] != '\0' && args[i] != ' ' && i + 1 < size; i++)
            folder[i] = args[i];
    }
    folder[i] = '\0';
    return 1;
}

static int run(void)
{
    char folder[MAX_PATH];
    const char *args = arguments(GetCommandLineA());
    int r;

    g_inst = GetModuleHandleA(NULL);
    if (is_selftest(args, folder, sizeof folder))
        return app_selftest(folder);
    if (lstrcmpA(args, "/guitest") == 0)
        g_guitest = 1;
    else if (args[0] == '/' && args[1] == 't' && args[2] == 'a' && args[3] == 'b' && args[4] == ' ' &&
        args[5] >= '0' && args[5] <= '9')
        g_first_tab = args[5] - '0';
    r = (int)DialogBoxParamA(g_inst, MAKEINTRESOURCEA(IDD_MAIN), NULL, main_proc, 0);
    return g_guitest ? (r == -1 ? 102 : r) : 0;     /* only /guitest has an exit code to give */
}

void __stdcall start(void)
{
    ExitProcess((UINT)run());
}
