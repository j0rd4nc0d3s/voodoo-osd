/* voodoo-osd.exe - controls bound to options of the table: what goes in a combo
 * box, how a value is shown, and how a change goes back into the settings. */
#include "app.h"

void bind_combo_add(HWND dlg, int ctl, const char *text)
{
    (void)SendDlgItemMessageA(dlg, ctl, CB_ADDSTRING, 0, (LPARAM)text);
}

static void fill_keys(HWND dlg, int ctl)
{
    char t[16], none[24];
    int i;

    app_str(IDS_KEY_NONE, none, sizeof none);
    bind_combo_add(dlg, ctl, none);
    for (i = 0; i < 26; i++) {
        t[0] = (char)('A' + i);
        t[1] = '\0';
        bind_combo_add(dlg, ctl, t);
    }
    for (i = 0; i < 10; i++) {
        t[0] = (char)('0' + i);
        t[1] = '\0';
        bind_combo_add(dlg, ctl, t);
    }
    for (i = 1; i <= 12; i++) {
        t[0] = '\0';
        vo_strlcpy(t, sizeof t, "F");
        vo_cat_dec(t, sizeof t, (unsigned long)i, 0);
        bind_combo_add(dlg, ctl, t);
    }
}

static void fill_one(HWND dlg, const bind_t *b)
{
    char t[48];
    int k;

    switch (b->kind) {
    case B_CHOICE:
        for (k = 0; k <= (int)vo_opts[b->opt].max; k++) {
            app_str((UINT)(b->strbase + k), t, sizeof t);
            bind_combo_add(dlg, b->ctl, t);
        }
        break;
    case B_KEY:
        fill_keys(dlg, b->ctl);
        break;
    case B_ALT:
        app_str(IDS_NO_ALT, t, sizeof t);
        bind_combo_add(dlg, b->ctl, t);
        app_str(IDS_ALT_ANY, t, sizeof t);
        bind_combo_add(dlg, b->ctl, t);
        app_str(IDS_ALT_LEFT, t, sizeof t);
        bind_combo_add(dlg, b->ctl, t);
        break;
    case B_SIZE:
        app_str(IDS_AUTO, t, sizeof t);
        bind_combo_add(dlg, b->ctl, t);
        for (k = 1; k <= 4; k++) {
            t[0] = '\0';
            vo_cat_dec(t, sizeof t, (unsigned long)k * 100UL, 0);
            vo_strlcat(t, sizeof t, "%");
            bind_combo_add(dlg, b->ctl, t);
        }
        break;
    case B_NUM:
        if (b->spin != 0) {
            (void)SendDlgItemMessageA(dlg, b->spin, UDM_SETRANGE, 0,
                                      MAKELONG((short)vo_opts[b->opt].max, (short)vo_opts[b->opt].min));
            (void)SendDlgItemMessageA(dlg, b->spin, UDM_SETBUDDY, (WPARAM)GetDlgItem(dlg, b->ctl), 0);
        }
        break;
    default:
        break;
    }
}

void bind_fill(HWND dlg, const bind_t *b, int n)
{
    int i;

    for (i = 0; i < n; i++)
        fill_one(dlg, &b[i]);
}

static void load_one(HWND dlg, const cfg_t *c, const bind_t *b)
{
    const char *cur = c->cur[b->opt];
    long n = cfg_num(c, b->opt);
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

void bind_load(HWND dlg, const cfg_t *c, const bind_t *b, int n)
{
    int i;

    for (i = 0; i < n; i++)
        load_one(dlg, c, &b[i]);
}

/* The control changed: copy it into the settings. */
static void store(HWND dlg, cfg_t *c, const bind_t *b)
{
    char t[32];
    int idx;
    BOOL ok;
    UINT v;

    switch (b->kind) {
    case B_CHECK:
        (void)cfg_set(c, b->opt, IsDlgButtonChecked(dlg, b->ctl) == BST_CHECKED ? "1" : "0");
        break;
    case B_CHOICE:
        idx = (int)SendDlgItemMessageA(dlg, b->ctl, CB_GETCURSEL, 0, 0);
        if (idx >= 0)
            (void)cfg_set(c, b->opt, vo_opts[b->opt].names[idx]);
        break;
    case B_ALT:
        idx = (int)SendDlgItemMessageA(dlg, b->ctl, CB_GETCURSEL, 0, 0);
        t[0] = '\0';
        vo_cat_dec(t, sizeof t, (unsigned long)(idx < 0 ? 0 : idx), 0);
        (void)cfg_set(c, b->opt, t);
        break;
    case B_KEY:
        idx = (int)SendDlgItemMessageA(dlg, b->ctl, CB_GETCURSEL, 0, 0);
        if (idx == 0)
            (void)cfg_set(c, b->opt, "none");
        else if (idx > 0 && SendDlgItemMessageA(dlg, b->ctl, CB_GETLBTEXT, (WPARAM)idx, (LPARAM)t) > 0)
            (void)cfg_set(c, b->opt, t);
        break;
    case B_SIZE:
        idx = (int)SendDlgItemMessageA(dlg, b->ctl, CB_GETCURSEL, 0, 0);
        if (idx == 0) {
            (void)cfg_set(c, b->opt, "0");
        } else if (idx > 0 && SendDlgItemMessageA(dlg, b->ctl, CB_GETLBTEXT, (WPARAM)idx, (LPARAM)t) > 0) {
            unsigned i;

            for (i = 0; t[i] >= '0' && t[i] <= '9'; i++)
                ;
            t[i] = '\0';
            (void)cfg_set(c, b->opt, t);
        }
        break;
    case B_NUM:
        v = GetDlgItemInt(dlg, b->ctl, &ok, FALSE);
        if (ok) {
            t[0] = '\0';
            vo_cat_dec(t, sizeof t, (unsigned long)v, 0);
            (void)cfg_set(c, b->opt, t);
        }
        break;
    default:
        break;
    }
}

int bind_command(HWND dlg, cfg_t *c, const bind_t *b, int n, int ctl, int code)
{
    int i;

    for (i = 0; i < n; i++) {
        if (b[i].ctl != ctl)
            continue;
        if (code == EN_KILLFOCUS) {         /* a number typed out of range goes back */
            load_one(dlg, c, &b[i]);
            return 1;
        }
        if (code == BN_CLICKED || code == CBN_SELCHANGE || code == EN_CHANGE) {
            store(dlg, c, &b[i]);
            return 2;
        }
        return 1;
    }
    return 0;
}
