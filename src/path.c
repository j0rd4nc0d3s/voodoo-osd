#include "vo.h"

/* Accepts only "X:\dir\file" style paths: drive letter, backslashes, printable
 * ASCII, no "..", no characters that are special for the file system. Length
 * must fit in MAX_PATH. */
int vo_path_is_safe_absolute(const char *path)
{
    unsigned i;
    char c;

    if (path == NULL)
        return 0;
    for (i = 0; path[i] != '\0'; i++) {
        if (i >= MAX_PATH - 1)
            return 0;
    }
    if (i < 4)
        return 0;
    c = path[0];
    if (!((c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z')))
        return 0;
    if (path[1] != ':' || path[2] != '\\')
        return 0;
    for (i = 3; path[i] != '\0'; i++) {
        c = path[i];
        if ((unsigned char)c < 0x20 || (unsigned char)c > 0x7E)
            return 0;
        if (c == '<' || c == '>' || c == '"' || c == '|' || c == '?' ||
            c == '*' || c == '/' || c == ':')
            return 0;
        if (c == '.' && path[i + 1] == '.')
            return 0;
    }
    return 1;
}
