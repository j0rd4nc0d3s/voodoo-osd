/* voodoo-osd.exe - the window: the settings file, the tabs, Save / Defaults /
 * Close. Nothing stays running when it is closed; the proxies read only
 * glideovl.ini. Entry point without the C runtime. */
#include "app.h"
#include <commdlg.h>

HINSTANCE g_inst;

static cfg_t g_cfg;
#define NPAGES 4
static HWND g_pages[NPAGES];            /* Overlay, Capture, Install, About */
static int g_open;                      /* a settings file is loaded */
static int g_first_tab;                 /* "/tab N": the page shown at the start */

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
    else if (g_open && cfg_dirty(&g_cfg))
        app_str(IDS_UNSAVED, t, sizeof t);
    if (g_open) {
        folder_status(g_cfg.ini, more, sizeof more);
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
    if (!cfg_load(&g_cfg, path))
        return 0;
    g_open = 1;
    SetDlgItemTextA(dlg, IDC_INI_PATH, path);
    refresh_pages();
    update_status(dlg, NULL);
    return 1;
}

static int confirm_discard(HWND dlg)
{
    char t[120], title[32];

    if (!g_open || !cfg_dirty(&g_cfg))
        return 1;
    app_str(IDS_ASK_DISCARD, t, sizeof t);
    app_str(IDS_TITLE, title, sizeof title);
    return MessageBoxA(dlg, t, title, MB_YESNO | MB_ICONQUESTION) == IDYES;
}

static void browse(HWND dlg)
{
    OPENFILENAMEA ofn;
    char file[MAX_PATH], filter[64], title[64], name[32];
    char *p = (char *)&ofn;
    unsigned i, n;

    if (!confirm_discard(dlg))
        return;
    for (i = 0; i < sizeof ofn; i++)
        p[i] = 0;
    GetDlgItemTextA(dlg, IDC_INI_PATH, file, sizeof file);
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
    if (GetOpenFileNameA(&ofn))
        (void)open_ini(dlg, file);
}

static void save(HWND dlg)
{
    char err[200], msg[260];
    DWORD attr;

    if (!g_open)
        return;
    attr = GetFileAttributesA(g_cfg.ini);
    if (attr != INVALID_FILE_ATTRIBUTES && (attr & FILE_ATTRIBUTE_READONLY)) {
        app_str(IDS_READ_ONLY, msg, sizeof msg);
        update_status(dlg, msg);
        return;
    }
    if (cfg_save(&g_cfg, err, sizeof err)) {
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
        add_tab(dlg, 0, IDS_TAB_OVERLAY);
        add_tab(dlg, 1, IDS_TAB_CAPTURE);
        add_tab(dlg, 2, IDS_TAB_INSTALL);
        add_tab(dlg, 3, IDS_TAB_ABOUT);
        g_pages[0] = CreateDialogParamA(g_inst, MAKEINTRESOURCEA(IDD_OVERLAY), dlg, page_proc,
                                        (LPARAM)&g_cfg);
        g_pages[1] = CreateDialogParamA(g_inst, MAKEINTRESOURCEA(IDD_CAPTURE), dlg, capture_proc,
                                        (LPARAM)&g_cfg);
        g_pages[2] = CreateDialogParamA(g_inst, MAKEINTRESOURCEA(IDD_INSTALL), dlg, install_proc,
                                        (LPARAM)&g_cfg);
        g_pages[3] = CreateDialogParamA(g_inst, MAKEINTRESOURCEA(IDD_ABOUT), dlg, about_proc, 0);
        (void)SendMessageA(dlg, WM_SETICON, ICON_BIG,
                           (LPARAM)LoadIconA(g_inst, MAKEINTRESOURCEA(IDI_APP)));
        (void)SendMessageA(dlg, WM_SETICON, ICON_SMALL,
                           (LPARAM)LoadIconA(g_inst, MAKEINTRESOURCEA(IDI_APP)));
        if (g_first_tab > 0 && g_first_tab < NPAGES)
            (void)SendDlgItemMessageA(dlg, IDC_TAB, TCM_SETCURSEL, (WPARAM)g_first_tab, 0);
        show_pages(dlg);
        /* the glideovl.ini next to this program is the template for new games */
        n = GetModuleFileNameA(NULL, exe, sizeof exe);
        if (n != 0 && n < sizeof exe - 16) {
            while (n > 0 && exe[n - 1] != '\\')
                n--;
            exe[n] = '\0';
            vo_strlcat(exe, sizeof exe, "glideovl.ini");
            (void)open_ini(dlg, exe);
        }
        return TRUE;
    case WM_APP_CHANGED:                /* a control of a page changed a value */
        update_status(dlg, NULL);
        for (n = 0; n < NPAGES; n++)
            (void)SendMessageA(g_pages[n], WM_APP_VALIDATE, 0, 0);
        return TRUE;
    case WM_APP_OPEN:                   /* a page asks to edit another glideovl.ini */
        if (confirm_discard(dlg))
            (void)open_ini(dlg, (const char *)lp);
        return TRUE;
    case WM_NOTIFY:
        if (wp == IDC_TAB && ((NMHDR *)lp)->code == TCN_SELCHANGE)
            show_pages(dlg);
        return TRUE;
    case WM_COMMAND:
        switch (LOWORD(wp)) {
        case IDC_BROWSE:
            browse(dlg);
            return TRUE;
        case IDC_SAVE:
            save(dlg);
            return TRUE;
        case IDC_DEFAULTS:
            if (g_open) {
                cfg_defaults(&g_cfg);
                refresh_pages();
                update_status(dlg, NULL);
            }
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

    g_inst = GetModuleHandleA(NULL);
    if (is_selftest(args, folder, sizeof folder))
        return app_selftest(folder);
    if (args[0] == '/' && args[1] == 't' && args[2] == 'a' && args[3] == 'b' && args[4] == ' ' &&
        args[5] >= '0' && args[5] <= '9')
        g_first_tab = args[5] - '0';
    (void)DialogBoxParamA(g_inst, MAKEINTRESOURCEA(IDD_MAIN), NULL, main_proc, 0);
    return 0;
}

void __stdcall start(void)
{
    ExitProcess((UINT)run());
}
