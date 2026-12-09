/* voodoo-osd.exe - the list of game folders it installed in, kept in
 * voodoo-osd.ini next to the tool. A path in that file is a hint, not a
 * permission: each one is checked again when it is loaded, and again before
 * anything is done with it (inst_folder_ok). */
#include "app.h"

static void entry_key(unsigned n, char *key, unsigned size)
{
    key[0] = '\0';
    vo_strlcpy(key, size, "dir");
    vo_cat_dec(key, size, n, 0);
}

static int same_nocase(const char *a, const char *b)
{
    unsigned i;

    for (i = 0; a[i] != '\0'; i++) {
        char x = a[i], y = b[i];

        if (x >= 'A' && x <= 'Z')
            x = (char)(x + 32);
        if (y >= 'A' && y <= 'Z')
            y = (char)(y + 32);
        if (x != y)
            return 0;
    }
    return b[i] == '\0';
}

/* 1 = a path the tool would ever work on. */
static int path_ok(const char *path)
{
    return vo_strlen(path) < 200 && vo_out_check(path) == NULL;
}

static int exists_as_folder(const char *path)
{
    DWORD a = GetFileAttributesA(path);

    return a != INVALID_FILE_ATTRIBUTES && (a & FILE_ATTRIBUTE_DIRECTORY);
}

void known_load(known_t *k, const char *tool_dir)
{
    char key[16], path[MAX_PATH];
    unsigned n, count;

    k->n = 0;
    k->dropped = 0;
    k->last[0] = '\0';
    vo_strlcpy(k->ini, sizeof k->ini, tool_dir);
    vo_strlcat(k->ini, sizeof k->ini, "\\voodoo-osd.ini");
    if (GetPrivateProfileStringA("tool", "last", "", path, sizeof path, k->ini) < sizeof path - 1 &&
        path_ok(path))
        vo_strlcpy(k->last, sizeof k->last, path);             /* validated again before it is used */
    count = GetPrivateProfileIntA("installed", "count", 0, k->ini);
    if (count > KNOWN_MAX)
        count = KNOWN_MAX;
    for (n = 1; n <= count; n++) {
        DWORD len;

        entry_key(n, key, sizeof key);
        len = GetPrivateProfileStringA("installed", key, "", path, sizeof path, k->ini);
        if (len == 0 || len >= sizeof path - 1 || !path_ok(path) || known_find(k, path) >= 0) {
            k->dropped++;
            continue;
        }
        vo_strlcpy(k->e[k->n].path, sizeof k->e[k->n].path, path);
        k->e[k->n].missing = !exists_as_folder(path);
        k->n++;
    }
}

int known_find(const known_t *k, const char *path)
{
    int i;

    for (i = 0; i < k->n; i++)
        if (same_nocase(k->e[i].path, path))
            return i;
    return -1;
}

int known_add(known_t *k, const char *path)
{
    if (!path_ok(path) || known_find(k, path) >= 0)
        return known_find(k, path) >= 0;
    if (k->n >= KNOWN_MAX)
        return 0;
    vo_strlcpy(k->e[k->n].path, sizeof k->e[k->n].path, path);
    k->e[k->n].missing = !exists_as_folder(path);
    k->n++;
    return 1;
}

void known_remove(known_t *k, int index)
{
    int i;

    if (index < 0 || index >= k->n)
        return;
    for (i = index; i + 1 < k->n; i++)
        k->e[i] = k->e[i + 1];
    k->n--;
}

void known_set_last(known_t *k, const char *folder)
{
    if (folder != NULL && path_ok(folder))
        vo_strlcpy(k->last, sizeof k->last, folder);
    else
        k->last[0] = '\0';
}

int known_save(const known_t *k)
{
    char key[16], num[12];
    int i;

    (void)WritePrivateProfileStringA("tool", NULL, NULL, k->ini);
    if (!WritePrivateProfileStringA("tool", "last", k->last, k->ini))
        return 0;
    (void)WritePrivateProfileStringA("installed", NULL, NULL, k->ini);     /* the whole section */
    num[0] = '\0';
    vo_cat_dec(num, sizeof num, (unsigned long)k->n, 0);
    if (!WritePrivateProfileStringA("installed", "count", num, k->ini))
        return 0;
    for (i = 0; i < k->n; i++) {
        entry_key((unsigned)i + 1U, key, sizeof key);
        if (!WritePrivateProfileStringA("installed", key, k->e[i].path, k->ini))
            return 0;
    }
    (void)WritePrivateProfileStringA(NULL, NULL, NULL, k->ini);
    return 1;
}
