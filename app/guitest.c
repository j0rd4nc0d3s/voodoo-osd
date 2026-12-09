/* voodoo-osd.exe /guitest - drives the open window by sending it the messages
 * the mouse and keyboard would: the buttons, the combo boxes and the profile
 * list. tools/selftest.sh prepares the folder the program runs from (a template
 * glideovl.ini, a voodoo-osd.ini that lists one game, and that game's folder with
 * its own glideovl.ini) and runs it under Wine. Result: selftest.txt next to the
 * program; the exit code is the number of failures. */
#include "app.h"

/* A control of a page changed, as the dialog manager would tell the page. */
static void notify(HWND page, int ctl, int code)
{
    (void)SendMessageA(page, WM_COMMAND, MAKEWPARAM(ctl, code), (LPARAM)GetDlgItem(page, ctl));
}

static void pick(HWND page, int ctl, int index)
{
    (void)SendDlgItemMessageA(page, ctl, CB_SETCURSEL, (WPARAM)index, 0);
    notify(page, ctl, CBN_SELCHANGE);
}

static int shown(HWND page, int ctl)
{
    return (int)SendDlgItemMessageA(page, ctl, CB_GETCURSEL, 0, 0);
}

static void press(HWND dlg, int ctl)
{
    (void)SendMessageA(dlg, WM_COMMAND, MAKEWPARAM(ctl, BN_CLICKED), (LPARAM)GetDlgItem(dlg, ctl));
}

static void test_defaults(HWND dlg)
{
    HWND overlay = g_pages[0], capture = g_pages[1];
    char t[32];

    st_check(!cfg_dirty(&app_cfg), "the template opens clean");
    st_check(!lstrcmpA(app_cfg.cur[VO_O_CORNER], "tl"), "the template has its corner");

    pick(overlay, IDC_CORNER, 3);
    st_check(!lstrcmpA(app_cfg.cur[VO_O_CORNER], "br") && cfg_dirty(&app_cfg),
             "choosing a corner changes the setting");
    SetDlgItemTextA(overlay, IDC_MARGIN, "11");
    st_check(!lstrcmpA(app_cfg.cur[VO_O_MARGIN], "11"), "typing a margin changes the setting");
    CheckDlgButton(capture, IDC_SHOT_OVERLAY, BST_CHECKED);
    notify(capture, IDC_SHOT_OVERLAY, BN_CLICKED);
    st_check(!lstrcmpA(app_cfg.cur[VO_O_SHOT_OVERLAY], "1"), "ticking a box changes the setting");
    pick(overlay, IDC_COLOR, 2);
    st_check(!lstrcmpA(app_cfg.cur[VO_O_COLOR], "yellow"), "choosing a color changes the setting");

    press(dlg, IDC_DEFAULTS);
    st_check(!lstrcmpA(app_cfg.cur[VO_O_CORNER], "tl"), "Defaults: the corner is the default");
    st_check(shown(overlay, IDC_CORNER) == 0, "Defaults: the corner box shows it");
    st_check(!lstrcmpA(app_cfg.cur[VO_O_MARGIN], "2"), "Defaults: the margin is the default");
    GetDlgItemTextA(overlay, IDC_MARGIN, t, sizeof t);
    st_check(!lstrcmpA(t, "2"), "Defaults: the margin box shows it");
    st_check(IsDlgButtonChecked(capture, IDC_SHOT_OVERLAY) == BST_UNCHECKED, "Defaults: the tick is gone");
    st_check(shown(overlay, IDC_COLOR) == 0, "Defaults: the color box shows white");
    st_check(!cfg_dirty(&app_cfg), "the template was all defaults: nothing differs from the file");
}

static void test_profiles(HWND dlg)
{
    HWND overlay = g_pages[0];
    static known_t k;
    char tool[MAX_PATH];
    unsigned n;

    st_check((int)SendDlgItemMessageA(dlg, IDC_PROFILE, CB_GETCOUNT, 0, 0) == 2,
             "the list has the template and the game");
    st_check(shown(dlg, IDC_PROFILE) == 0, "it starts on the template");
    (void)SendDlgItemMessageA(dlg, IDC_PROFILE, CB_SETCURSEL, 1, 0);
    (void)SendMessageA(dlg, WM_COMMAND, MAKEWPARAM(IDC_PROFILE, CBN_SELCHANGE),
                       (LPARAM)GetDlgItem(dlg, IDC_PROFILE));
    st_check(!lstrcmpA(app_cfg.cur[VO_O_CORNER], "bl"), "choosing the game loads its own glideovl.ini");
    st_check(shown(overlay, IDC_CORNER) == 2, "and the Overlay tab shows it");
    st_check(shown(dlg, IDC_PROFILE) == 1, "the game stays chosen in the list");

    GetModuleFileNameA(NULL, tool, sizeof tool);
    for (n = vo_strlen(tool); n > 0 && tool[n - 1] != '\\'; n--)
        ;
    tool[n - 1] = '\0';
    known_load(&k, tool);
    st_check(k.last[0] != '\0' && k.n == 1 && !lstrcmpA(k.last, k.e[0].path),
             "the game it was editing is remembered in voodoo-osd.ini");

    pick(overlay, IDC_CORNER, 1);
    press(dlg, IDC_DEFAULTS);
    st_check(!lstrcmpA(app_cfg.cur[VO_O_CORNER], "tl"), "Defaults works on a game's settings too");
    st_check(cfg_dirty(&app_cfg), "and they now differ from that game's file");
    press(dlg, IDC_SAVE);
    st_check(!cfg_dirty(&app_cfg), "Save writes them");
    st_check(vo_opt_get(app_cfg.ini, VO_O_CORNER) == 0, "the game's file now reads as the default corner");

    (void)SendDlgItemMessageA(dlg, IDC_PROFILE, CB_SETCURSEL, 0, 0);
    (void)SendMessageA(dlg, WM_COMMAND, MAKEWPARAM(IDC_PROFILE, CBN_SELCHANGE),
                       (LPARAM)GetDlgItem(dlg, IDC_PROFILE));
    st_check(shown(dlg, IDC_PROFILE) == 0 && !lstrcmpA(app_cfg.cur[VO_O_CORNER], "tl"), "back to the template");
}

int app_guitest(HWND dlg)
{
    char folder[MAX_PATH];
    unsigned n = GetModuleFileNameA(NULL, folder, sizeof folder);

    while (n > 0 && folder[n - 1] != '\\')
        n--;
    folder[n > 3 ? n - 1 : n] = '\0';
    if (!st_open(folder))
        return 101;
    st_say("voodoo-osd " VO_VERSION " window test in ", folder);
    test_defaults(dlg);
    test_profiles(dlg);
    st_close();
    return st_fail;
}
