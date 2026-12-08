/* voodoo-osd - screenshots.
 *
 * The 3dfx frame buffer holds the colors before gamma correction, which the
 * video output applies on the way to the monitor: a raw copy looks dark. The
 * picture gets the same table the card is using:
 *   [screenshot] gamma = a number   that value
 *   auto                            what the game set last; otherwise what the
 *                                   driver is configured with; otherwise 1.3
 * The driver settings are combined with the game's value the way each Glide
 * family does it (see game_and_driver). */
#include "vo_shot.h"
#include "vo_image.h"
#include "vo_out.h"

#define DEFAULT_GAMMA 1300UL    /* what 3dfx drivers start with */
#define NOTICE_MS 2000UL
#define WAIT_MS 15000UL

typedef FxBool (FX_CALL *fn_region)(FxU32, FxU32, FxU32, FxU32, FxU32, FxU32, void *);

static struct {
    fn_region region;
    vo_fn_lock lock;
    vo_fn_unlock unlock;

    int format, with_overlay;
    unsigned long forced;           /* [screenshot] gamma; 0 = auto */

    unsigned char *pixels;
    unsigned long room;             /* bytes allocated */
    FxU32 width, height;
    int bytes;

    unsigned long game[3];          /* thousandths; 0 = the game set none */
    int has_table;
    unsigned char table[768];       /* the ramp the game loaded */

    unsigned char lut[768];         /* the one the worker applies */
    vo_picture picture;
    SYSTEMTIME when;
    HANDLE worker;                  /* NULL = idle */
    volatile int saved;

    const char *notice;
    DWORD notice_at;
} s;

int vo_shot_init(const char *ini)
{
    char t[16];
    DWORD n;

    s.region = (fn_region)vo_real_proc("_grLfbReadRegion@28");
    s.lock = (vo_fn_lock)vo_real_proc("_grLfbLock@24");
    s.unlock = (vo_fn_unlock)vo_real_proc("_grLfbUnlock@8");
    if (s.region == NULL || s.lock == NULL || s.unlock == NULL) {
        vo_log("screenshot: the real DLL cannot read the frame buffer");
        return 0;
    }
    n = GetPrivateProfileStringA("screenshot", "format", "bmp", t, sizeof t, ini);
    s.format = n == 3 && vo_ends_with_nocase(t, "png") ? VO_PNG : VO_BMP;
    if (s.format == VO_BMP && !(n == 3 && vo_ends_with_nocase(t, "bmp")))
        vo_log("screenshot: invalid format, using bmp");
    n = GetPrivateProfileStringA("screenshot", "gamma", "auto", t, sizeof t, ini);
    s.forced = 0;
    if (!(n == 4 && vo_ends_with_nocase(t, "auto"))) {
        unsigned long v = n < sizeof t - 1 ? vo_gamma_parse(t) : 0;

        if (v >= 1000UL && v <= 3000UL)
            s.forced = v;
        else
            vo_log("screenshot: gamma must be auto or 1.0..3.0, using auto");
    }
    s.with_overlay = GetPrivateProfileIntA("screenshot", "include_overlay", 0, ini) != 0;
    return 1;
}

int vo_shot_with_overlay(void)
{
    return s.with_overlay;
}

void vo_shot_window(FxU32 width, FxU32 height, int bytes_per_pixel)
{
    unsigned long need;

    vo_shot_finish();               /* the worker may be reading the buffer */
    s.game[0] = s.game[1] = s.game[2] = 0;
    s.has_table = 0;
    s.width = s.height = 0;
    if (width == 0 || height == 0 || width > VO_IMAGE_SIDE || height > VO_IMAGE_SIDE)
        return;
    need = width * height * (unsigned long)bytes_per_pixel;
    if (need > s.room) {
        if (s.pixels != NULL && !VirtualFree(s.pixels, 0, MEM_RELEASE))
            vo_log("screenshot: could not free the old buffer");
        s.pixels = (unsigned char *)VirtualAlloc(NULL, need, MEM_COMMIT | MEM_RESERVE,
                                                 PAGE_READWRITE);
        s.room = s.pixels != NULL ? need : 0;
        if (s.pixels == NULL) {
            vo_log("screenshot: no memory for the buffer");
            return;
        }
    }
    s.width = width;
    s.height = height;
    s.bytes = bytes_per_pixel;
}

void vo_shot_game_gamma(unsigned long red, unsigned long green, unsigned long blue)
{
    if (red == 0 || green == 0 || blue == 0)
        return;
    s.game[0] = red;
    s.game[1] = green;
    s.game[2] = blue;
    s.has_table = 0;
}

void vo_shot_game_table(FxU32 entries, const FxU32 *red, const FxU32 *green, const FxU32 *blue)
{
    const FxU32 *from[3];
    int c, i;

    if (entries < 2 || entries > 256 || red == NULL || green == NULL || blue == NULL)
        return;
    from[0] = red;
    from[1] = green;
    from[2] = blue;
    for (c = 0; c < 3; c++) {
        for (i = 0; i < 256; i++) {
            /* shorter tables are interpolated, as the hardware does */
            unsigned long at = (unsigned long)i * (entries - 1UL);
            unsigned long k = at / 255UL, part = at % 255UL;
            unsigned long a = from[c][k] & 0xFFUL;
            unsigned long b = k + 1 < entries ? from[c][k + 1] & 0xFFUL : a;

            s.table[c * 256 + i] = (unsigned char)((a * (255UL - part) + b * part + 127UL) / 255UL);
        }
    }
    s.has_table = 1;
}

/* ---- the driver's settings ---- */

static unsigned long from_registry(HKEY root, const char *path, const char *name)
{
    HKEY k;
    char t[16];
    DWORD size = sizeof t - 1, type = 0;
    unsigned long v = 0;

    if (RegOpenKeyExA(root, path, 0, KEY_READ, &k) != ERROR_SUCCESS)
        return 0;
    if (RegQueryValueExA(k, name, NULL, &type, (LPBYTE)t, &size) == ERROR_SUCCESS &&
        type == REG_SZ && size < sizeof t) {
        t[size] = '\0';
        v = vo_gamma_parse(t);
    }
    RegCloseKey(k);
    return v;
}

/* A Glide setting: the environment first, then where that family's control
 * panel writes it. */
static unsigned long setting(int kind, const char *name)
{
    char t[16];
    DWORD n = GetEnvironmentVariableA(name, t, sizeof t);
    unsigned long v = 0;

    if (n != 0 && n < sizeof t)
        return vo_gamma_parse(t);
    if (kind == VO_CARD_VOODOO2) {
        v = from_registry(HKEY_LOCAL_MACHINE, "Software\\3Dfx Interactive\\Voodoo2\\Glide", name);
        if (v == 0)
            v = from_registry(HKEY_LOCAL_MACHINE, "Software\\3Dfx Interactive\\Voodoo2", name);
    } else if (kind >= VO_CARD_BANSHEE && kind <= VO_CARD_UMA) {
        /* under the display adapter's key, whichever number it has */
        char path[64];
        int i;

        for (i = 0; i < 8 && v == 0; i++) {
            vo_strlcpy(path, sizeof path, "System\\CurrentControlSet\\Services\\Class\\Display\\000");
            vo_cat_dec(path, sizeof path, (unsigned long)i, 0);
            vo_strlcat(path, sizeof path, "\\glide");
            v = from_registry(HKEY_CURRENT_USER, path, name);
            if (v == 0)
                v = from_registry(HKEY_LOCAL_MACHINE, path, name);
        }
    }
    return v;
}

/* The gamma of channel c (0 red, 1 green, 2 blue) the card is using. */
static unsigned long game_and_driver(int kind, int c)
{
    static const char *const v2[] = { "SSTV2_RGAMMA", "SSTV2_GGAMMA", "SSTV2_BGAMMA" };
    static const char *const sst1[] = { "SST_RGAMMA", "SST_GGAMMA", "SST_BGAMMA" };
    static const char *const h3[] = { "SSTH3_RGAMMA", "SSTH3_GGAMMA", "SSTH3_BGAMMA" };
    unsigned long game = s.game[c], user;

    if (kind == VO_CARD_VOODOO2) {
        /* the driver scales whatever the game asks by user / 1.3 */
        user = setting(kind, "SSTV2_GAMMA");
        if (user == 0)
            user = setting(kind, v2[c]);
        if (user == 0)
            user = DEFAULT_GAMMA;
        return vo_muldiv(game != 0 ? game : DEFAULT_GAMMA, user, DEFAULT_GAMMA);
    }
    if (kind == VO_CARD_VOODOO || kind == VO_CARD_RUSH) {
        /* a user setting replaces the game's value */
        user = setting(kind, "SST_GAMMA");
        if (user == 0)
            user = setting(kind, sst1[c]);
        if (user != 0)
            return user;
    } else if (game == 0) {
        user = setting(kind, h3[c]);
        if (user != 0)
            return user;
    }
    return game != 0 ? game : DEFAULT_GAMMA;
}

static void log_gamma(const char *from, unsigned long r, unsigned long g, unsigned long b)
{
    char t[96];

    vo_strlcpy(t, sizeof t, from);
    vo_strlcat(t, sizeof t, ", gamma ");
    vo_cat_dec(t, sizeof t, r, 3);
    vo_strlcat(t, sizeof t, " ");
    vo_cat_dec(t, sizeof t, g, 3);
    vo_strlcat(t, sizeof t, " ");
    vo_cat_dec(t, sizeof t, b, 3);
    vo_log_s("screenshot: ", t);
}

static void build_lut(int kind)
{
    unsigned long v[3];
    int c;

    if (s.forced != 0) {
        log_gamma("set in the INI", s.forced, s.forced, s.forced);
        v[0] = v[1] = v[2] = s.forced;
    } else if (s.has_table) {
        int i;

        vo_log("screenshot: using the gamma table the game loaded");
        for (i = 0; i < 768; i++)
            s.lut[i] = s.table[i];
        return;
    } else {
        for (c = 0; c < 3; c++)
            v[c] = game_and_driver(kind, c);
        log_gamma(s.game[0] != 0 ? "set by the game" : "the driver's", v[0], v[1], v[2]);
    }
    for (c = 0; c < 3; c++)
        vo_gamma_table(s.lut + c * 256, v[c]);
}

/* ---- the worker thread ---- */

static int put_file(void *to, const void *data, unsigned long length)
{
    DWORD done = 0;

    return WriteFile((HANDLE)to, data, length, &done, NULL) && done == length;
}

static DWORD WINAPI save(LPVOID unused)
{
    char path[MAX_PATH];
    HANDLE h;
    int ok;

    (void)unused;
    h = vo_out_create(VO_OUT_SCREENSHOTS, &s.when, "", s.format == VO_PNG ? "png" : "bmp",
                      vo_image_size(&s.picture, s.format), path, sizeof path);
    if (h == INVALID_HANDLE_VALUE)
        return 0;
    ok = vo_image_write(&s.picture, s.format, put_file, h);
    if (!CloseHandle(h))
        ok = 0;
    if (ok) {
        s.saved = 1;
        vo_log_s("screenshot: saved ", path);
    } else if (!DeleteFileA(path)) {
        vo_log_s("screenshot: could not remove the unfinished ", path);
    }
    return 0;
}

/* ---- the game's side ---- */

static void notice(DWORD now, const char *text)
{
    s.notice = text;
    s.notice_at = now;
}

int vo_shot_request(void)
{
    if (s.worker != NULL) {
        vo_log("screenshot: ignored, the previous one is still being written");
        return 0;
    }
    s.notice = NULL;                /* it must not be in the next picture */
    return 1;
}

/* 1 = the back buffer is now in s.picture */
static int read_back(void)
{
    GrLfbInfo_t info;
    unsigned long row = s.width * (unsigned long)s.bytes, x;

    s.picture.pixels = s.pixels;
    s.picture.stride = row;
    s.picture.width = (int)s.width;
    s.picture.height = (int)s.height;
    s.picture.bytes = s.bytes;
    s.picture.lut = s.lut;
    if (s.bytes == 2)       /* knows about SLI and the buffer layout */
        return s.region(GR_BUFFER_BACKBUFFER, 0, 0, s.width, s.height, row, s.pixels) != 0;

    /* 32 bpp (Voodoo4/5): grLfbReadRegion only copies 16 bit pixels */
    info.size = sizeof info;
    if (!s.lock(GR_LFB_READ_ONLY, GR_BUFFER_BACKBUFFER, GR_LFBWRITEMODE_ANY,
                GR_ORIGIN_UPPER_LEFT, FXFALSE, &info))
        return 0;
    if (info.lfbPtr != NULL && info.strideInBytes >= row) {
        unsigned long y;

        for (y = 0; y < s.height; y++) {
            const FxU32 *src = (const FxU32 *)((const char *)info.lfbPtr + y * info.strideInBytes);
            FxU32 *dst = (FxU32 *)(s.pixels + y * row);

            for (x = 0; x < s.width; x++)
                dst[x] = src[x];
        }
        x = 1;
    } else {
        x = 0;
    }
    if (!s.unlock(GR_LFB_READ_ONLY, GR_BUFFER_BACKBUFFER))
        vo_log("screenshot: unlock failed");
    return (int)x;
}

void vo_shot_take(DWORD now, const vo_card *card)
{
    DWORD id;

    if (s.worker != NULL)
        return;
    if (s.width == 0 || vo_out_dir(VO_OUT_SCREENSHOTS)[0] == '\0' || !read_back()) {
        vo_log("screenshot: the picture could not be taken");
        notice(now, "SHOT NOT SAVED");
        return;
    }
    build_lut(card->kind);
    GetLocalTime(&s.when);
    s.saved = 0;
    s.worker = CreateThread(NULL, 0, save, NULL, 0, &id);
    if (s.worker == NULL) {
        vo_log_n("screenshot: cannot start the writer, error ", GetLastError());
        notice(now, "SHOT NOT SAVED");
    }
}

static void ended(DWORD now)
{
    if (!CloseHandle(s.worker))
        vo_log("screenshot: could not close the writer");
    s.worker = NULL;
    notice(now, s.saved ? "SHOT SAVED" : "SHOT NOT SAVED");
}

void vo_shot_poll(DWORD now)
{
    if (s.worker != NULL && WaitForSingleObject(s.worker, 0) == WAIT_OBJECT_0)
        ended(now);
}

void vo_shot_finish(void)
{
    if (s.worker == NULL)
        return;
    if (WaitForSingleObject(s.worker, WAIT_MS) == WAIT_OBJECT_0)
        ended(GetTickCount());
    else
        vo_log("screenshot: the writer did not finish in time");
}

int vo_shot_status(DWORD now, char *out, unsigned size)
{
    if (s.notice == NULL || now - s.notice_at >= NOTICE_MS) {
        s.notice = NULL;
        return 0;
    }
    vo_strlcpy(out, size, s.notice);
    return 1;
}
