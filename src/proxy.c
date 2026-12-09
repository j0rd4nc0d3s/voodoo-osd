/* voodoo-osd - glide2x.dll / glide3x.dll proxy: loads the real Glide runtime by
 * absolute path and forwards every export to it (see the generated
 * trampolines). VO_GLIDE3 selects the second one. */
#include "vo.h"
#include "vo_opts.h"

#ifndef VO_VERSION
#define VO_VERSION "dev"
#endif

#define VO_INI_NAME "glideovl.ini"
#define VO_LOG_NAME "glideovl.log"
#ifdef VO_GLIDE3
#define VO_API "glide3x"
#define VO_REAL_KEY "real_dll3"
#define VO_REAL_OPT VO_O_REAL_DLL3
#else
#define VO_API "glide2x"
#define VO_REAL_KEY "real_dll"
#define VO_REAL_OPT VO_O_REAL_DLL
#endif
#define VO_REAL_NAME "\\" VO_API ".dll"

static HMODULE g_real;

void *vo_real_proc(const char *name)
{
    if (g_real == NULL)
        return NULL;
    return (void *)GetProcAddress(g_real, name);
}

int vo_install(const char *name, void *hook)
{
    unsigned i;

    for (i = 0; i < vo_count; i++) {
        unsigned j = 0;

        while (name[j] != '\0' && vo_names[i][j] == name[j])
            j++;
        if (name[j] == '\0' && vo_names[i][j] == '\0') {
            vo_tbl[i] = hook;
            return 1;
        }
    }
    return 0;
}

/* dir = folder of this DLL, with trailing backslash. */
static int module_dir(HINSTANCE self, char *dir, unsigned size)
{
    DWORD n = GetModuleFileNameA(self, dir, size);
    unsigned i;

    if (n == 0 || n >= size)
        return 0;
    for (i = (unsigned)n; i > 0; i--) {
        if (dir[i - 1] == '\\') {
            dir[i] = '\0';
            return 1;
        }
    }
    return 0;
}

static int join(char *dst, unsigned size, const char *a, const char *b)
{
    unsigned want = 0;
    unsigned got;

    while (a[want] != '\0')
        want++;
    for (got = 0; b[got] != '\0'; got++)
        ;
    want += got;
    vo_strlcpy(dst, size, a);
    got = vo_strlcat(dst, size, b);
    return got == want;
}

/* Real DLL path: [general] real_dll from the INI if present and valid,
 * otherwise <Windows system directory>\glide2x.dll
 * (real_dll3 and glide3x.dll for the Glide 3 proxy). Never a relative path. */
static int resolve_real(const char *ini, char *out, unsigned size)
{
    char custom[MAX_PATH];
    char sysdir[MAX_PATH];
    DWORD n;

    n = vo_opt_text(ini, VO_REAL_OPT, custom, sizeof custom);
    if (n >= sizeof custom - 1) {
        vo_log("config: " VO_REAL_KEY " too long");
        return 0;
    }
    if (custom[0] != '\0') {
        if (!vo_path_is_safe_absolute(custom) ||
            !vo_ends_with_nocase(custom, ".dll")) {
            vo_log("config: " VO_REAL_KEY " is not a safe absolute path to a .dll");
            return 0;
        }
        return join(out, size, custom, "");
    }
    n = GetSystemDirectoryA(sysdir, sizeof sysdir);
    if (n == 0 || n >= sizeof sysdir - sizeof VO_REAL_NAME) {
        vo_log("cannot get the system directory");
        return 0;
    }
    return join(out, size, sysdir, VO_REAL_NAME);
}

static BOOL attach(HINSTANCE self)
{
    char dir[MAX_PATH];
    char ini[MAX_PATH];
    char logp[MAX_PATH];
    char real[MAX_PATH];
    unsigned i;
    unsigned missing = 0;

    if (!module_dir(self, dir, sizeof dir) ||
        !join(ini, sizeof ini, dir, VO_INI_NAME) ||
        !join(logp, sizeof logp, dir, VO_LOG_NAME))
        return FALSE;

    if (vo_opt_get(ini, VO_O_LOG) != 0)
        vo_log_open(logp);
    vo_log_s("voodoo-osd proxy starting, version ", VO_VERSION);
    vo_log("api: " VO_API);

    if (!resolve_real(ini, real, sizeof real))
        return FALSE;
    vo_log_s("real " VO_API ": ", real);

    g_real = LoadLibraryExA(real, NULL, LOAD_WITH_ALTERED_SEARCH_PATH);
    if (g_real == NULL) {
        vo_log_n("cannot load the real " VO_API ".dll, error ", GetLastError());
        return FALSE;
    }
    if (g_real == self) {
        /* the "real" path points at this very DLL: refuse to forward to ourselves */
        vo_log("the real " VO_API ".dll path is this proxy; refusing to load");
        FreeLibrary(g_real);
        g_real = NULL;
        return FALSE;
    }

    for (i = 0; i < vo_count; i++) {
        FARPROC p = GetProcAddress(g_real, vo_names[i]);

        if (p != NULL) {
            vo_tbl[i] = (void *)p;
        } else {
            vo_log_s("missing export (stub returns 0): ", vo_names[i]);
            missing++;
        }
    }
    vo_log_n("exports forwarded: ", vo_count - missing);
    vo_log_n("exports missing: ", missing);
    vo_layer_init();
    vo_overlay_init(ini, real);
    return TRUE;
}

static void detach(LPVOID reserved)
{
    vo_overlay_shutdown();
    vo_layer_shutdown();
    vo_log("voodoo-osd proxy unloading: " VO_API);
    /* reserved != NULL: process is terminating, do not touch the loader */
    if (g_real != NULL && reserved == NULL)
        FreeLibrary(g_real);
    g_real = NULL;
    vo_log_close();
}

BOOL __stdcall DllEntry(HINSTANCE self, DWORD reason, LPVOID reserved)
{
    if (reason == DLL_PROCESS_ATTACH) {
        DisableThreadLibraryCalls(self);
        return attach(self);
    }
    if (reason == DLL_PROCESS_DETACH)
        detach(reserved);
    return TRUE;
}
