/* voodoo-osd.exe - the Install page: choose a game, see what Install will do to
 * each file before pressing it, install, uninstall, the games installed in, the
 * 3dfx hardware of the system and the advanced settings of the glideovl.ini. */
#include "app.h"
#include <commdlg.h>
#include <shellapi.h>

static cfg_t *g_cfg;
static int g_busy;
static char g_tool[MAX_PATH];           /* the folder of this program */
static char g_exe[MAX_PATH];            /* the game's program, or "" */
static char g_dir[MAX_PATH];            /* the game folder, or "" */
static inst_plan g_plan;
static HWND g_page;

static const bind_t binds[] = {
    { IDC_LOG, VO_O_LOG, B_CHECK, 0, 0 }
};

static void say(HWND dlg, int ctl, UINT id)
{
    char t[300];

    app_str(id, t, sizeof t);
    SetDlgItemTextA(dlg, ctl, t);
}

static void tool_folder(void)
{
    DWORD n = GetModuleFileNameA(NULL, g_tool, sizeof g_tool);

    if (n == 0 || n >= sizeof g_tool) {
        g_tool[0] = '\0';
        return;
    }
    while (n > 0 && g_tool[n - 1] != '\\')
        n--;
    g_tool[n > 3 ? n - 1 : n] = '\0';       /* without the last backslash */
}

/* ---- the list of files ---- */

static void add_row(HWND list, int row, const char *file, const char *action, const char *detail)
{
    LVITEMA it;
    char *z = (char *)&it;
    unsigned i;

    for (i = 0; i < sizeof it; i++)
        z[i] = 0;
    it.mask = LVIF_TEXT;
    it.iItem = row;
    it.pszText = (LPSTR)file;
    (void)SendMessageA(list, LVM_INSERTITEMA, 0, (LPARAM)&it);
    it.iSubItem = 1;
    it.pszText = (LPSTR)action;
    (void)SendMessageA(list, LVM_SETITEMTEXTA, (WPARAM)row, (LPARAM)&it);
    it.iSubItem = 2;
    it.pszText = (LPSTR)detail;
    (void)SendMessageA(list, LVM_SETITEMTEXTA, (WPARAM)row, (LPARAM)&it);
}

static void describe(const inst_item *it, char *action, unsigned asize, char *detail, unsigned dsize)
{
    int ini = lstrcmpA(it->name, "glideovl.ini") == 0;

    detail[0] = '\0';
    switch (it->action) {
    case ACT_COPY:
        app_str(IDS_ACT_COPY, action, asize);
        if (ini)
            app_str(IDS_DET_NEW_INI, detail, dsize);
        else
            vo_strlcpy(detail, dsize, it->src_version);
        break;
    case ACT_UPDATE:
        app_str(IDS_ACT_UPDATE, action, asize);
        app_str(IDS_DET_VERSIONS, detail, dsize);
        vo_strlcat(detail, dsize, it->dst_version);
        vo_strlcat(detail, dsize, " -> ");
        vo_strlcat(detail, dsize, it->src_version);
        break;
    case ACT_KEEP:
        app_str(IDS_ACT_KEEP, action, asize);
        app_str(ini ? IDS_DET_KEEP_INI : IDS_DET_SAME, detail, dsize);
        break;
    case ACT_BLOCKED:
        app_str(IDS_ACT_BLOCKED, action, asize);
        break;
    default:
        app_str(IDS_ACT_NOSRC, action, asize);
        break;
    }
}

static void show_plan(HWND dlg)
{
    HWND list = GetDlgItem(dlg, IDC_FILES);
    char action[40], detail[100], t[200];
    int i;

    (void)SendMessageA(list, LVM_DELETEALLITEMS, 0, 0);
    for (i = 0; i < g_plan.n; i++) {
        describe(&g_plan.item[i], action, sizeof action, detail, sizeof detail);
        add_row(list, i, g_plan.item[i].name, action, detail);
    }
    if (g_dir[0] == '\0')
        app_str(IDS_INFO_PICK, t, sizeof t);
    else if (g_plan.blocked)
        vo_strlcpy(t, sizeof t, g_plan.why);
    else if (!g_plan.will_change)
        app_str(IDS_NOTHING, t, sizeof t);
    else
        app_str(IDS_READY, t, sizeof t);
    SetDlgItemTextA(dlg, IDC_INST_STATUS, t);
    EnableWindow(GetDlgItem(dlg, IDC_DO_INSTALL), g_dir[0] != '\0' && !g_plan.blocked && g_plan.will_change);
    EnableWindow(GetDlgItem(dlg, IDC_DO_UNINSTALL), g_dir[0] != '\0' && inst_folder_ok(g_dir, NULL));
}

static void make_plan(HWND dlg)
{
    int w2 = IsDlgButtonChecked(dlg, IDC_USE2) == BST_CHECKED;
    int w3 = IsDlgButtonChecked(dlg, IDC_USE3) == BST_CHECKED;

    if (g_dir[0] == '\0') {
        char *z = (char *)&g_plan;
        unsigned i;

        for (i = 0; i < sizeof g_plan; i++)
            z[i] = 0;
    } else {
        (void)inst_plan_make(&g_plan, g_tool, g_dir, w2, w3);
    }
    show_plan(dlg);
}

/* ---- the games installed in ---- */

static void show_known(HWND dlg)
{
    char t[MAX_PATH + 16], miss[24];
    int i;

    (void)SendDlgItemMessageA(dlg, IDC_KNOWN, LB_RESETCONTENT, 0, 0);
    app_str(IDS_MISSING, miss, sizeof miss);
    for (i = 0; i < g_known.n; i++) {
        vo_strlcpy(t, sizeof t, g_known.e[i].path);
        if (g_known.e[i].missing)
            vo_strlcat(t, sizeof t, miss);
        (void)SendDlgItemMessageA(dlg, IDC_KNOWN, LB_ADDSTRING, 0, (LPARAM)t);
    }
}

/* ---- choosing the game ---- */

static void game_info(HWND dlg, int r, const pe_glide *g, int *w2, int *w3)
{
    char t[300];

    *w2 = g->imports2;
    *w3 = g->imports3;
    if (r != PE_OK) {
        *w2 = *w3 = 1;
        app_str(IDS_INFO_NOTEXE, t, sizeof t);
    } else if (g->imports2 && g->imports3) {
        app_str(IDS_INFO_BOTH, t, sizeof t);
    } else if (g->imports2) {
        app_str(IDS_INFO_G2, t, sizeof t);
    } else if (g->imports3) {
        app_str(IDS_INFO_G3, t, sizeof t);
    } else if (g->text2 || g->text3) {
        *w2 = g->text2;
        *w3 = g->text3;
        app_str(IDS_INFO_NAME, t, sizeof t);
        vo_strlcat(t, sizeof t, g->text2 ? "glide2x" : "");
        vo_strlcat(t, sizeof t, g->text2 && g->text3 ? ", " : "");
        vo_strlcat(t, sizeof t, g->text3 ? "glide3x" : "");
    } else {
        *w2 = *w3 = 1;
        app_str(IDS_INFO_NONE, t, sizeof t);
    }
    SetDlgItemTextA(dlg, IDC_GAME_INFO, t);
}

static void choose_game(HWND dlg)
{
    OPENFILENAMEA ofn;
    char file[MAX_PATH], filter[80], title[64], name[40];
    char *z = (char *)&ofn;
    unsigned i, n;
    pe_glide g;
    int r, w2, w3;

    for (i = 0; i < sizeof ofn; i++)
        z[i] = 0;
    file[0] = '\0';
    app_str(IDS_EXE_FILTER, name, sizeof name);
    n = vo_strlcpy(filter, sizeof filter - 16, name);
    filter[n++] = '\0';
    n += vo_strlcpy(filter + n, sizeof filter - n - 2, "*.exe");
    filter[n++] = '\0';
    filter[n] = '\0';
    app_str(IDS_EXE_TITLE, title, sizeof title);
#ifdef OPENFILENAME_SIZE_VERSION_400
    ofn.lStructSize = OPENFILENAME_SIZE_VERSION_400;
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
    n = vo_strlen(file);
    for (i = n; i > 0 && file[i - 1] != '\\'; i--)
        ;
    vo_strlcpy(g_exe, sizeof g_exe, file);
    vo_strlcpy(g_dir, sizeof g_dir, file);
    g_dir[i > 3 ? i - 1 : i] = '\0';
    SetDlgItemTextA(dlg, IDC_GAME_EXE, g_exe);
    r = inst_scan_exe(file, &g);
    game_info(dlg, r, &g, &w2, &w3);
    g_busy = 1;
    CheckDlgButton(dlg, IDC_USE2, w2 ? BST_CHECKED : BST_UNCHECKED);
    CheckDlgButton(dlg, IDC_USE3, w3 ? BST_CHECKED : BST_UNCHECKED);
    g_busy = 0;
    make_plan(dlg);
}

/* ---- Install, Uninstall ---- */

static void message(HWND dlg, const char *text, UINT flags)
{
    char title[32];

    app_str(IDS_TITLE, title, sizeof title);
    (void)MessageBoxA(dlg, text, title, flags);
}

static int ask(HWND dlg, UINT id)
{
    char t[200], title[32];

    app_str(id, t, sizeof t);
    app_str(IDS_TITLE, title, sizeof title);
    return MessageBoxA(dlg, t, title, MB_YESNO | MB_ICONQUESTION) == IDYES;
}

static void do_install(HWND dlg)
{
    char err[200], ini[MAX_PATH], t[200];

    make_plan(dlg);                     /* what is there now, not what was there a minute ago */
    if (g_plan.blocked || !g_plan.will_change)
        return;
    if (!inst_apply(&g_plan, err, sizeof err)) {
        message(dlg, err, MB_OK | MB_ICONWARNING);
        make_plan(dlg);
        return;
    }
    (void)known_add(&g_known, g_dir);
    known_set_last(&g_known, g_dir);
    if (!known_save(&g_known))
        message(dlg, "voodoo-osd.ini could not be written; the list of games is not kept.",
                MB_OK | MB_ICONWARNING);
    show_known(dlg);
    make_plan(dlg);
    app_str(IDS_INSTALLED, t, sizeof t);
    SetDlgItemTextA(dlg, IDC_INST_STATUS, t);
    vo_strlcpy(ini, sizeof ini, g_dir);
    vo_strlcat(ini, sizeof ini, "\\glideovl.ini");
    (void)SendMessageA(GetParent(dlg), WM_APP_OPEN, 0, (LPARAM)ini);
}

static int file_in(const char *dir, const char *name)
{
    char p[MAX_PATH];
    DWORD a;

    vo_strlcpy(p, sizeof p, dir);
    vo_strlcat(p, sizeof p, "\\");
    vo_strlcat(p, sizeof p, name);
    a = GetFileAttributesA(p);
    return a != INVALID_FILE_ATTRIBUTES && !(a & FILE_ATTRIBUTE_DIRECTORY);
}

static void do_uninstall(HWND dlg)
{
    uninst_opts o;
    uninst_result r;
    char err[200];
    int i;

    if (g_dir[0] == '\0' || !ask(dlg, IDS_ASK_UNINSTALL))
        return;
    o.del_ini = file_in(g_dir, "glideovl.ini") && ask(dlg, IDS_ASK_DEL_INI);
    o.del_log = file_in(g_dir, "glideovl.log") && ask(dlg, IDS_ASK_DEL_LOG);
    if (!inst_uninstall(g_dir, &o, &r, err, sizeof err)) {
        message(dlg, err, MB_OK | MB_ICONWARNING);
    } else {
        char t[200], more[100];

        app_str(IDS_UNINSTALLED, t, sizeof t);
        if (r.kept_foreign) {
            app_str(IDS_FOREIGN_KEPT, more, sizeof more);
            vo_strlcat(t, sizeof t, more);
        }
        message(dlg, t, MB_OK | MB_ICONINFORMATION);
    }
    i = known_find(&g_known, g_dir);
    if (i >= 0 && !file_in(g_dir, "glide2x.dll") && !file_in(g_dir, "glide3x.dll")) {
        known_remove(&g_known, i);
        (void)known_save(&g_known);
        show_known(dlg);
        (void)SendMessageA(GetParent(dlg), WM_APP_KNOWN, 0, 0);
    }
    make_plan(dlg);
}

static void use_known(HWND dlg)
{
    int i = (int)SendDlgItemMessageA(dlg, IDC_KNOWN, LB_GETCURSEL, 0, 0);
    const char *why = NULL;

    if (i < 0 || i >= g_known.n)
        return;
    /* a path of the list is a hint: it is checked again before it is used */
    if (!inst_folder_ok(g_known.e[i].path, &why)) {
        message(dlg, why != NULL ? why : "?", MB_OK | MB_ICONWARNING);
        return;
    }
    vo_strlcpy(g_dir, sizeof g_dir, g_known.e[i].path);
    g_exe[0] = '\0';
    SetDlgItemTextA(dlg, IDC_GAME_EXE, "");
    SetDlgItemTextA(dlg, IDC_GAME_INFO, "");
    make_plan(dlg);
    {
        char ini[MAX_PATH];

        vo_strlcpy(ini, sizeof ini, g_dir);
        vo_strlcat(ini, sizeof ini, "\\glideovl.ini");
        if (file_in(g_dir, "glideovl.ini"))
            (void)SendMessageA(GetParent(dlg), WM_APP_OPEN, 0, (LPARAM)ini);
    }
}

static void remove_known(HWND dlg)
{
    int i = (int)SendDlgItemMessageA(dlg, IDC_KNOWN, LB_GETCURSEL, 0, 0);

    if (i < 0 || i >= g_known.n)
        return;
    known_remove(&g_known, i);
    (void)known_save(&g_known);
    show_known(dlg);
    (void)SendMessageA(GetParent(dlg), WM_APP_KNOWN, 0, 0);
}

/* ---- advanced ---- */

static void show_real(HWND dlg)
{
    SetDlgItemTextA(dlg, IDC_REAL2, g_cfg->cur[VO_O_REAL_DLL]);
    SetDlgItemTextA(dlg, IDC_REAL3, g_cfg->cur[VO_O_REAL_DLL3]);
}

static void browse_dll(HWND dlg, int opt)
{
    OPENFILENAMEA ofn;
    char file[MAX_PATH], filter[80], title[64], name[40];
    char *z = (char *)&ofn;
    unsigned i, n;

    for (i = 0; i < sizeof ofn; i++)
        z[i] = 0;
    vo_strlcpy(file, sizeof file, g_cfg->cur[opt]);
    app_str(IDS_DLL_FILTER, name, sizeof name);
    n = vo_strlcpy(filter, sizeof filter - 16, name);
    filter[n++] = '\0';
    n += vo_strlcpy(filter + n, sizeof filter - n - 2, "*.dll");
    filter[n++] = '\0';
    filter[n] = '\0';
    app_str(IDS_DLL_TITLE, title, sizeof title);
#ifdef OPENFILENAME_SIZE_VERSION_400
    ofn.lStructSize = OPENFILENAME_SIZE_VERSION_400;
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
    if (!cfg_set(g_cfg, opt, file)) {
        char t[120];

        app_str(IDS_BAD_DLL, t, sizeof t);
        vo_strlcat(t, sizeof t, "X:\\...\\*.dll");
        message(dlg, t, MB_OK | MB_ICONWARNING);
        return;
    }
    show_real(dlg);
    (void)SendMessageA(GetParent(dlg), WM_APP_CHANGED, 0, 0);
}

static void clear_dll(HWND dlg, int opt)
{
    (void)cfg_set(g_cfg, opt, "");
    show_real(dlg);
    (void)SendMessageA(GetParent(dlg), WM_APP_CHANGED, 0, 0);
}

/* ---- opening our own files and folders ---- */

static void open_path(HWND dlg, const char *path, int folder)
{
    DWORD a = GetFileAttributesA(path);

    if (a == INVALID_FILE_ATTRIBUTES || (folder != ((a & FILE_ATTRIBUTE_DIRECTORY) != 0))) {
        char t[120];

        app_str(folder ? IDS_NO_FOLDER : IDS_NO_LOG, t, sizeof t);
        message(dlg, t, MB_OK | MB_ICONINFORMATION);
        return;
    }
    (void)ShellExecuteA(dlg, "open", path, NULL, NULL, SW_SHOWNORMAL);
}

/* The folder of the glideovl.ini being edited, without the last backslash. */
static void ini_folder(char *out, unsigned size)
{
    unsigned n;

    vo_strlcpy(out, size, g_cfg->ini);
    for (n = vo_strlen(out); n > 0 && out[n - 1] != '\\'; n--)
        ;
    out[n > 0 ? n - 1 : 0] = '\0';
}

static void open_log(HWND dlg)
{
    char p[MAX_PATH];

    if (g_cfg->ini[0] == '\0')
        return;
    ini_folder(p, sizeof p);
    vo_strlcat(p, sizeof p, "\\glideovl.log");
    open_path(dlg, p, 0);
}

static void open_folder(HWND dlg, int opt, const char *leaf)
{
    char p[MAX_PATH];

    if (g_cfg->ini[0] == '\0')
        return;
    if (g_cfg->cur[opt][0] != '\0') {
        vo_strlcpy(p, sizeof p, g_cfg->cur[opt]);
    } else {
        ini_folder(p, sizeof p);
        vo_strlcat(p, sizeof p, "\\voodoo-osd\\");
        vo_strlcat(p, sizeof p, leaf);
    }
    if (vo_out_check(p) != NULL)        /* only the folders the proxy itself would use */
        return;
    open_path(dlg, p, 1);
}

/* ---- the hardware ---- */

static void show_cards(HWND dlg)
{
    static const struct { unsigned bit; const char *name; } cards[] = {
        { VO_PCI_VOODOO, "Voodoo Graphics" }, { VO_PCI_VOODOO2, "Voodoo2" },
        { VO_PCI_BANSHEE, "Banshee" }, { VO_PCI_VOODOO3, "Voodoo3" }, { VO_PCI_VSA100, "Voodoo4/5" }
    };
    unsigned bits = vo_pci_scan(), i, any = 0;
    char t[160];

    if (bits == 0) {
        say(dlg, IDC_CARDS, IDS_NO_CARDS);
        return;
    }
    app_str(IDS_CARDS, t, sizeof t);
    for (i = 0; i < sizeof cards / sizeof cards[0]; i++) {
        if (!(bits & cards[i].bit))
            continue;
        if (any)
            vo_strlcat(t, sizeof t, ", ");
        vo_strlcat(t, sizeof t, cards[i].name);
        any = 1;
    }
    SetDlgItemTextA(dlg, IDC_CARDS, t);
}

static void make_columns(HWND list)
{
    static const struct { UINT id; int width; } cols[] = {
        { IDS_COL_FILE, 80 }, { IDS_COL_ACTION, 100 }, { IDS_COL_DETAIL, 168 }
    };
    LVCOLUMNA c;
    char t[48];
    int i;

    for (i = 0; i < 3; i++) {
        char *z = (char *)&c;
        unsigned k;

        for (k = 0; k < sizeof c; k++)
            z[k] = 0;
        app_str(cols[i].id, t, sizeof t);
        c.mask = LVCF_TEXT | LVCF_WIDTH | LVCF_SUBITEM;
        c.pszText = t;
        c.cx = cols[i].width;
        c.iSubItem = i;
        (void)SendMessageA(list, LVM_INSERTCOLUMNA, (WPARAM)i, (LPARAM)&c);
    }
}

static void refresh(HWND dlg)
{
    g_busy = 1;
    bind_load(dlg, g_cfg, binds, 1);
    show_real(dlg);
    g_busy = 0;
}

BOOL CALLBACK install_proc(HWND dlg, UINT msg, WPARAM wp, LPARAM lp)
{
    int ctl, code, r;

    switch (msg) {
    case WM_INITDIALOG:
        g_cfg = (cfg_t *)lp;
        g_page = dlg;
        tool_folder();
        make_columns(GetDlgItem(dlg, IDC_FILES));
        show_known(dlg);
        show_cards(dlg);
        CheckDlgButton(dlg, IDC_USE2, BST_CHECKED);
        make_plan(dlg);
        refresh(dlg);
        return TRUE;
    case WM_APP_REFRESH:
        refresh(dlg);
        return TRUE;
    case WM_COMMAND:
        ctl = LOWORD(wp);
        code = HIWORD(wp);
        if (g_busy)
            return FALSE;
        if (code == LBN_DBLCLK && ctl == IDC_KNOWN) {
            use_known(dlg);
            return TRUE;
        }
        if (code == BN_CLICKED || code == BN_DOUBLECLICKED) {
            switch (ctl) {
            case IDC_GAME_CHOOSE: choose_game(dlg); return TRUE;
            case IDC_USE2:
            case IDC_USE3: make_plan(dlg); return TRUE;
            case IDC_DO_INSTALL: do_install(dlg); return TRUE;
            case IDC_DO_UNINSTALL: do_uninstall(dlg); return TRUE;
            case IDC_KNOWN_USE: use_known(dlg); return TRUE;
            case IDC_KNOWN_REMOVE: remove_known(dlg); return TRUE;
            case IDC_REAL2_BROWSE: browse_dll(dlg, VO_O_REAL_DLL); return TRUE;
            case IDC_REAL3_BROWSE: browse_dll(dlg, VO_O_REAL_DLL3); return TRUE;
            case IDC_REAL2_CLEAR: clear_dll(dlg, VO_O_REAL_DLL); return TRUE;
            case IDC_REAL3_CLEAR: clear_dll(dlg, VO_O_REAL_DLL3); return TRUE;
            case IDC_OPEN_LOG: open_log(dlg); return TRUE;
            case IDC_OPEN_BENCH: open_folder(dlg, VO_O_BENCHMARKS_DIR, "Benchmarks"); return TRUE;
            case IDC_OPEN_SHOTS: open_folder(dlg, VO_O_SCREENSHOTS_DIR, "Screenshots"); return TRUE;
            default: break;
            }
        }
        g_busy = 1;
        r = bind_command(dlg, g_cfg, binds, 1, ctl, code);
        g_busy = 0;
        if (r == 2)
            (void)SendMessageA(GetParent(dlg), WM_APP_CHANGED, 0, 0);
        return r != 0;
    default:
        return FALSE;
    }
}
