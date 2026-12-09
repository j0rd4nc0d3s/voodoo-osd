/* voodoo-osd.exe - the About page: version, license, notices, and where the
 * project lives, as text only (the tool has no network code). */
#include "app.h"

BOOL CALLBACK about_proc(HWND dlg, UINT msg, WPARAM wp, LPARAM lp)
{
    char t[4200], v[24];

    (void)wp;
    (void)lp;
    if (msg != WM_INITDIALOG)
        return FALSE;
    app_str(IDS_APP_ABOUT, t, sizeof t);
    vo_strlcpy(v, sizeof v, VO_VERSION);
    vo_strlcat(t, sizeof t, v);
    SetDlgItemTextA(dlg, IDC_ABOUT_NAME, t);
    SetDlgItemTextA(dlg, IDC_ABOUT_URL, "https://github.com/j0rd4nc0d3s/voodoo-osd");
    app_str(IDS_LICENSE, t, sizeof t);
    SetDlgItemTextA(dlg, IDC_ABOUT_TEXT, t);
    return TRUE;
}
