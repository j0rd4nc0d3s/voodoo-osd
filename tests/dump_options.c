/* Prints the option table, one line per option: section key type default.
 * tools/check-ini.sh compares it with glideovl.ini and the README.
 * Build with:  make check-ini */
#include <stdio.h>
#include "vo_opts.h"

DWORD GetPrivateProfileStringA(const char *s, const char *k, const char *d, char *o, DWORD n, const char *f)
{ (void)s; (void)k; (void)d; (void)o; (void)n; (void)f; return 0; }
UINT GetPrivateProfileIntA(const char *s, const char *k, int d, const char *f)
{ (void)s; (void)k; (void)f; return (UINT)d; }
void vo_log(const char *m) { (void)m; }
void vo_log_s(const char *m, const char *v) { (void)m; (void)v; }
void vo_log_n(const char *m, unsigned long v) { (void)m; (void)v; }

int main(void)
{
    static const char *const types[] = { "bool", "int", "choice", "key", "alt", "gamma", "dir", "dll" };
    int i;

    for (i = 0; i < VO_O_COUNT; i++) {
        const vo_opt *o = &vo_opts[i];

        printf("%s %s %s ", o->section, o->key, types[o->type]);
        if (o->type == VO_OT_CHOICE)
            printf("%s\n", o->names[0]);
        else if (o->type == VO_OT_KEY || o->type == VO_OT_GAMMA)
            printf("%s\n", o->text);
        else if (o->type == VO_OT_DIR || o->type == VO_OT_DLL)
            printf("-\n");
        else
            printf("%ld\n", o->def);
    }
    return 0;
}
