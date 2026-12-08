/* voodoo-osd - when both proxies are loaded (the Voodoo4/5 glide2x.dll can be a
 * wrapper over glide3x.dll), only the layer the game calls may count and draw.
 * Each proxy raises a counter shared by the whole process while a call it
 * hooked is inside the real DLL; a hook that finds it raised was called from
 * the other proxy's side and only forwards. Glide is used from one thread. */
#include "vo.h"

static HANDLE g_map;
static long g_local;
static long *g_depth = &g_local;

void vo_layer_init(void)
{
    char name[48];
    char num[12];
    unsigned i = sizeof num - 1;
    DWORD pid = GetCurrentProcessId();
    void *view;

    num[i] = '\0';
    do {
        num[--i] = (char)('0' + pid % 10UL);
        pid /= 10UL;
    } while (pid != 0 && i > 0);
    vo_strlcpy(name, sizeof name, "voodoo_osd_layer_");
    vo_strlcat(name, sizeof name, num + i);
    g_map = CreateFileMappingA(INVALID_HANDLE_VALUE, NULL, PAGE_READWRITE, 0,
                               sizeof *g_depth, name);
    if (g_map == NULL) {
        vo_log("layers: no shared counter (nested proxies would both draw)");
        return;
    }
    view = MapViewOfFile(g_map, FILE_MAP_WRITE, 0, 0, sizeof *g_depth);
    if (view == NULL) {
        vo_log("layers: cannot map the shared counter");
        CloseHandle(g_map);
        g_map = NULL;
        return;
    }
    g_depth = (long *)view;     /* a new mapping starts at zero */
}

void vo_layer_shutdown(void)
{
    if (g_map != NULL) {
        UnmapViewOfFile(g_depth);
        CloseHandle(g_map);
        g_map = NULL;
    }
    g_depth = &g_local;
}

int vo_layer_inner(void)
{
    return *g_depth > 0;
}

void vo_layer_enter(void)
{
    ++*g_depth;
}

void vo_layer_leave(void)
{
    --*g_depth;
}
