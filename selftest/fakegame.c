/* voodoo-osd self-test - a minimal Glide "game" (-dFK_GLIDE3: a Glide 3 one,
 * where SELFTEST_PIXFMT != 0 opens with grSstWinOpenExt and that pixel format).
 * Loads the glide2x.dll next to the
 * executable (the proxy), calls every stubbed export once, opens Glide, swaps
 * SELFTEST_FRAMES times and exits. At the frames SELFTEST_AB1 and SELFTEST_AB2
 * (0 = never) it presses Shift+1, held for KEY_FRAMES frames; at SELFTEST_BENCH1
 * and SELFTEST_BENCH2 it presses Alt+F11 the same way, and at SELFTEST_SHOT Alt+F12.
 * SELFTEST_GAMMA: 1 = set a gamma of 1.7 before the first frame.
 * Before drawing it leaves Glide in a state that is wrong for an overlay, and checks
 * around every swap that the state comes back identical (exit code 9 if not).
 * SELFTEST_ORIGIN: 1 = open with a lower left origin, 2 = switch to it with
 * grSstOrigin after opening.
 * SELFTEST_RES: 1 = 1024x768 instead of 640x480.
 * SELFTEST_REOPEN: 1 = halfway, close the window and open it again at 1024x768.
 * SELFTEST_BOARD: the board to select (default 0).
 * SELFTEST_SHUTDOWN: 1 = halfway, shut Glide down, init it again and reopen.
 * Exports the "real" DLL lacks (fk_missing) must return 0.
 * Exit code 0 = everything was forwarded and the state was never changed. */
#include "fakeutil.h"
#include <glide.h>
#ifdef FK_GLIDE3
#include <g3ext.h>
#endif
#define FK_WANT_NAMES
#include "fake_table.h"
#include "fake_missing.h"

#define BG_COLOR 0x001F          /* blue: white text, black shadow and a half dark box all show */

#define KEY_FRAMES 8

static void shift_1(int down)
{
    DWORD up = down ? 0 : KEYEVENTF_KEYUP;

    keybd_event(VK_SHIFT, 0, up, 0);
    keybd_event('1', 0, up, 0);
}

static void alt_f11(int down)
{
    DWORD up = down ? 0 : KEYEVENTF_KEYUP;

    keybd_event(VK_MENU, 0, up, 0);
    keybd_event(VK_F11, 0, up, 0);
}

static void alt_f12(int down)
{
    DWORD up = down ? 0 : KEYEVENTF_KEYUP;

    keybd_event(VK_MENU, 0, up, 0);
    keybd_event(VK_F12, 0, up, 0);
}

/* Calls a stdcall function with 'n' bytes of zeroed-or-junk arguments. */
extern unsigned long call_stub(void *fn, unsigned n);
#pragma aux call_stub =  \
    "mov ebx, esp"       \
    "sub esp, ecx"       \
    "call eax"           \
    "mov esp, ebx"       \
    parm [eax] [ecx] value [eax] modify [ebx ecx edx];

static void say(const char *a, const char *b)
{
    HANDLE out = GetStdHandle(STD_OUTPUT_HANDLE);
    DWORD done;

    WriteFile(out, a, lstrlenA(a), &done, NULL);
    WriteFile(out, b, lstrlenA(b), &done, NULL);
    WriteFile(out, "\n", 1, &done, NULL);
}

typedef void (__stdcall *fn1)(FxU32);
typedef void (__stdcall *fn2)(FxU32, FxU32);
typedef void (__stdcall *fn4)(FxU32, FxU32, FxU32, FxU32);
typedef void (__stdcall *fn5)(FxU32, FxU32, FxU32, FxU32, FxU32);

static void *need(HMODULE dll, const char *name);

#ifdef FK_GLIDE3
#define DLL_NAME "glide3x.dll"
typedef FxU32 (__stdcall *fn_open)(FxU32, int, int, int, int, int, int);
typedef FxU32 (__stdcall *fn_openext)(FxU32, int, int, int, int, FxU32, int, int);
/* cppcheck-suppress unusedStructMember */
typedef struct { unsigned char room[4096]; } snapshot_t;
#else
#define DLL_NAME "glide2x.dll"
typedef struct { GrState state; } snapshot_t;
#endif

/* Everything the overlay saves: the state and, in Glide 3, the vertex layout. */
static void snapshot(HMODULE dll, snapshot_t *s)
{
    unsigned i;
    unsigned char *p = (unsigned char *)s;

    for (i = 0; i < sizeof *s; i++)
        p[i] = 0;
    ((fn1)need(dll, "_grGlideGetState@4"))((FxU32)p);
#ifdef FK_GLIDE3
    ((fn1)need(dll, "_grGlideGetVertexLayout@4"))((FxU32)(p + 1024));
#endif
}

/* Everything the overlay must override, set to something it cannot draw with. */
static void hostile_state(HMODULE dll)
{
#ifdef FK_GLIDE3
    typedef void (__stdcall *fn3)(FxU32, FxU32, FxU32);

    ((fn3)need(dll, "_grVertexLayout@12"))(GR_PARAM_XY, 16, 0);
    ((fn3)need(dll, "_grVertexLayout@12"))(GR_PARAM_ST0, 24, 1);
    ((fn1)need(dll, "_grCoordinateSpace@4"))(1);
    ((fn1)need(dll, "_grEnable@4"))(GR_STENCIL_MODE_EXT);
#endif
    ((fn5)need(dll, "_grColorCombine@20"))(3, 8, 1, 2, 1);
    ((fn5)need(dll, "_grAlphaCombine@20"))(3, 8, 1, 2, 1);
    ((fn4)need(dll, "_grAlphaBlendFunction@16"))(0, 0, 0, 0);
    ((fn4)need(dll, "_grClipWindow@16"))(0, 0, 8, 8);
    ((fn2)need(dll, "_grColorMask@8"))(0, 1);
    ((fn1)need(dll, "_grDepthBufferMode@4"))(1);
    ((fn1)need(dll, "_grDepthMask@4"))(1);
    ((fn1)need(dll, "_grAlphaTestFunction@4"))(0);
    ((fn1)need(dll, "_grFogMode@4"))(2);
    ((fn1)need(dll, "_grChromakeyMode@4"))(1);
    ((fn1)need(dll, "_grRenderBuffer@4"))(0);
    ((fn1)need(dll, "_grCullMode@4"))(2);
    ((fn1)need(dll, "_grAlphaControlsITRGBLighting@4"))(1);
}

static void *need(HMODULE dll, const char *name)
{
    void *p = (void *)GetProcAddress(dll, name);

    if (p == NULL) {
        say("fakegame: the proxy does not export ", name);
        ExitProcess(2);
    }
    return p;
}

static int run(void)
{
    char path[MAX_PATH];
    HMODULE dll;
    DWORD n;
    unsigned i;
    unsigned long frames, f, shot, bench1, bench2, ab1, ab2, origin, res, reopen, board, restart;
    static snapshot_t before, after;
#ifdef FK_GLIDE3
    FxU32 ctx;
#else
    GrHwConfiguration hw;
#endif
    GrTexInfo ti;
    unsigned char *p;

    void (__stdcall *init)(void);
    void (__stdcall *shutdown)(void);
#ifndef FK_GLIDE3
    FxBool (__stdcall *query)(GrHwConfiguration *);
#endif
    void (__stdcall *select)(int);
#ifdef FK_GLIDE3
    fn_open winopen_ctx;
    FxU32 (__stdcall *winclose_ctx)(FxU32);
    fn_openext winopen_ext = NULL;
    unsigned long pixfmt;
#else
    FxBool (__stdcall *winopen)(FxU32, int, int, int, int, int, int);
    void (__stdcall *winclose)(void);
#endif
    void (__stdcall *clear)(FxU32, int, int);
    void (__stdcall *swap)(int);
    void (__stdcall *dlmip)(int, FxU32, FxU32, GrTexInfo *);
    void (__stdcall *dllevel)(int, FxU32, int, int, int, int, FxU32, void *);

    n = GetModuleFileNameA(NULL, path, sizeof path);
    if (n == 0 || n >= sizeof path)
        return 3;
    while (n > 0 && path[n - 1] != '\\')
        n--;
    if (n == 0 || n + sizeof DLL_NAME > sizeof path)
        return 3;
    lstrcpynA(path + n, DLL_NAME, (int)(sizeof path - n));
    dll = LoadLibraryA(path);
    if (dll == NULL) {
        say("fakegame: cannot load ", path);
        return 4;
    }

    for (i = 0; i < FK_STUBS; i++) {
        unsigned long r = call_stub(need(dll, fk_stubs[i].name), fk_stubs[i].argbytes);

        if (r != FK_MARK + i) {
            say("fakegame: not forwarded: ", fk_stubs[i].name);
            return 5;
        }
    }

    for (i = 0; fk_missing[i].name != NULL; i++) {
        if (call_stub(need(dll, fk_missing[i].name), fk_missing[i].argbytes) != 0) {
            say("fakegame: missing export did not return 0: ", fk_missing[i].name);
            return 10;
        }
    }

    *(void **)&init = need(dll, "_grGlideInit@0");
    *(void **)&shutdown = need(dll, "_grGlideShutdown@0");
#ifndef FK_GLIDE3
    *(void **)&query = need(dll, "_grSstQueryHardware@4");
#endif
    *(void **)&select = need(dll, "_grSstSelect@4");
#ifdef FK_GLIDE3
    *(void **)&winopen_ctx = need(dll, "_grSstWinOpen@28");
    *(void **)&winclose_ctx = need(dll, "_grSstWinClose@4");
#else
    *(void **)&winopen = need(dll, "_grSstWinOpen@28");
    *(void **)&winclose = need(dll, "_grSstWinClose@0");
#endif
    *(void **)&clear = need(dll, "_grBufferClear@12");
    *(void **)&swap = need(dll, "_grBufferSwap@4");
    *(void **)&dlmip = need(dll, "_grTexDownloadMipMap@16");
    *(void **)&dllevel = need(dll, "_grTexDownloadMipMapLevel@32");

    frames = env_num("SELFTEST_FRAMES", 100);
    origin = env_num("SELFTEST_ORIGIN", 0);
    res = env_num("SELFTEST_RES", 0) != 0 ? GR_RESOLUTION_1024x768 : GR_RESOLUTION_640x480;
    reopen = env_num("SELFTEST_REOPEN", 0);
    board = env_num("SELFTEST_BOARD", 0);
    restart = env_num("SELFTEST_SHUTDOWN", 0);
    bench1 = env_num("SELFTEST_BENCH1", 0);
    bench2 = env_num("SELFTEST_BENCH2", 0);
    shot = env_num("SELFTEST_SHOT", 0);
    ab1 = env_num("SELFTEST_AB1", 0);
    ab2 = env_num("SELFTEST_AB2", 0);
    init();
#ifdef FK_GLIDE3
    pixfmt = env_num("SELFTEST_PIXFMT", 0);
    if (pixfmt != 0) {
        void *(__stdcall *procaddr)(const char *);

        *(void **)&procaddr = need(dll, "_grGetProcAddress@4");
        *(void **)&winopen_ext = procaddr("grSstWinOpenExt");
        if (winopen_ext == NULL)
            return 11;
    }
#define OPEN(r, o) ((ctx = winopen_ext != NULL \
        ? winopen_ext(0, (int)(r), GR_REFRESH_60Hz, 0, (o), (FxU32)pixfmt, 2, 1) \
        : winopen_ctx(0, (int)(r), GR_REFRESH_60Hz, 0, (o), 2, 1)) != 0)
#define CLOSE() ((void)winclose_ctx(ctx))
#else
    if (!query(&hw))
        return 6;
#define OPEN(r, o) winopen(0, (int)(r), GR_REFRESH_60Hz, 0, (o), 2, 1)
#define CLOSE() winclose()
#endif
    select((int)board);
    if (!OPEN(res, origin == 1 ? GR_ORIGIN_LOWER_LEFT : GR_ORIGIN_UPPER_LEFT))
        return 7;
    if (origin == 2)
        ((fn1)need(dll, "_grSstOrigin@4"))(GR_ORIGIN_LOWER_LEFT);
    hostile_state(dll);
    p = (unsigned char *)&ti;
    for (i = 0; i < sizeof ti; i++)
        p[i] = 0;
    dlmip(0, 0, 0, &ti);
    dllevel(1, 0, 0, 0, 0, 0, GR_MIPMAPLEVELMASK_BOTH, NULL);
    if (env_num("SELFTEST_GAMMA", 0) != 0) {
        const FxU32 g17 = 0x3FD9999AUL;         /* 1.7f */
#ifdef FK_GLIDE3
        typedef void (__stdcall *fn3)(FxU32, FxU32, FxU32);

        ((fn3)need(dll, "_guGammaCorrectionRGB@12"))(g17, g17, g17);
#else
        ((fn1)need(dll, "_grGammaCorrectionValue@4"))(g17);
#endif
    }
    for (f = 0; f < frames; f++) {
        if (reopen != 0 && f == frames / 2) {   /* a resolution change */
            CLOSE();
            if (!OPEN(GR_RESOLUTION_1024x768, GR_ORIGIN_UPPER_LEFT))
                return 7;
            hostile_state(dll);
        }
        if (restart != 0 && f == frames / 2) {
            CLOSE();
            shutdown();
            init();
            select((int)board);
            if (!OPEN(res, GR_ORIGIN_UPPER_LEFT))
                return 7;
            hostile_state(dll);
        }
        if ((ab1 != 0 && f == ab1) || (ab2 != 0 && f == ab2))
            shift_1(1);
        if ((ab1 != 0 && f == ab1 + KEY_FRAMES) || (ab2 != 0 && f == ab2 + KEY_FRAMES))
            shift_1(0);
        if ((bench1 != 0 && f == bench1) || (bench2 != 0 && f == bench2))
            alt_f11(1);
        if ((bench1 != 0 && f == bench1 + KEY_FRAMES) || (bench2 != 0 && f == bench2 + KEY_FRAMES))
            alt_f11(0);
        if (shot != 0 && f == shot)
            alt_f12(1);
        if (shot != 0 && f == shot + KEY_FRAMES)
            alt_f12(0);
        clear(BG_COLOR, 0, 0);
        snapshot(dll, &before);
        swap(0);
        snapshot(dll, &after);
        for (i = 0; i < sizeof before; i++) {
            if (((unsigned char *)&before)[i] != ((unsigned char *)&after)[i]) {
                say("fakegame: the swap changed the Glide state", "");
                return 9;
            }
        }
    }
    CLOSE();
    shutdown();
    if (!FreeLibrary(dll))
        return 8;
    say("fakegame: done", "");
    return 0;
}

void __stdcall start(void)
{
    ExitProcess((UINT)run());
}
