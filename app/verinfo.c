/* voodoo-osd.exe - tells our proxy DLLs from any other DLL by their version
 * resource (ProductName "voodoo-osd"). A name or a size is not evidence. */
#include "app.h"

#define MAX_VERINFO 16384UL

static int lang_string(const void *block, const char *name, char *out, unsigned size)
{
    static const char *const langs[] = { "040904E4", "040904B0", "000004B0", "00000000" };
    char query[64];
    char *value = NULL;
    UINT len = 0;
    unsigned i;

    for (i = 0; i < sizeof langs / sizeof langs[0]; i++) {
        vo_strlcpy(query, sizeof query, "\\StringFileInfo\\");
        vo_strlcat(query, sizeof query, langs[i]);
        vo_strlcat(query, sizeof query, "\\");
        vo_strlcat(query, sizeof query, name);
        if (VerQueryValueA((void *)block, query, (void **)&value, &len) && value != NULL && len > 0) {
            vo_strlcpy(out, size, value);
            return 1;
        }
    }
    return 0;
}

int app_dll_kind(const char *path, char *version, unsigned size)
{
    static char block[MAX_VERINFO];
    char product[48], internal[16];
    DWORD handle = 0, n;
    HANDLE h;
    DWORD attr;

    version[0] = '\0';
    attr = GetFileAttributesA(path);
    if (attr == INVALID_FILE_ATTRIBUTES || (attr & FILE_ATTRIBUTE_DIRECTORY))
        return DLL_NONE;
    /* the version functions may be slow or fail on odd files: a file we cannot read is not ours */
    h = CreateFileA(path, GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE, NULL, OPEN_EXISTING,
                    FILE_ATTRIBUTE_NORMAL, NULL);
    if (h == INVALID_HANDLE_VALUE)
        return DLL_OTHER;
    if (!CloseHandle(h))
        return DLL_OTHER;
    n = GetFileVersionInfoSizeA((LPSTR)path, &handle);
    if (n == 0 || n > sizeof block)
        return DLL_OTHER;
    if (!GetFileVersionInfoA((LPSTR)path, 0, n, block))
        return DLL_OTHER;
    if (!lang_string(block, "ProductName", product, sizeof product) ||
        lstrcmpA(product, "voodoo-osd") != 0)
        return DLL_OTHER;
    /* the file is one of the two proxies, not another program of ours */
    if (!lang_string(block, "InternalName", internal, sizeof internal) ||
        (lstrcmpA(internal, "glide2x") != 0 && lstrcmpA(internal, "glide3x") != 0))
        return DLL_OTHER;
    if (!lang_string(block, "FileVersion", version, size))
        vo_strlcpy(version, size, "?");
    return DLL_OURS;
}
