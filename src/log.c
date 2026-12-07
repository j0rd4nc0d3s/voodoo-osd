#include "vo.h"

static HANDLE g_log = INVALID_HANDLE_VALUE;
static unsigned long g_written;

void vo_log_open(const char *path)
{
    HANDLE h;
    DWORD size;

    if (g_log != INVALID_HANDLE_VALUE)
        return;
    h = CreateFileA(path, GENERIC_WRITE, FILE_SHARE_READ, NULL, OPEN_ALWAYS,
                    FILE_ATTRIBUTE_NORMAL, NULL);
    if (h == INVALID_HANDLE_VALUE)
        return;
    size = GetFileSize(h, NULL);
    if (size == 0xFFFFFFFFUL || size >= VO_LOG_MAX_BYTES - VO_LOG_HEADROOM) {
        /* too big (or unknown): start over so the log never grows unbounded */
        if (SetFilePointer(h, 0, NULL, FILE_BEGIN) == 0xFFFFFFFFUL ||
            !SetEndOfFile(h)) {
            CloseHandle(h);
            return;
        }
        size = 0;
    } else if (SetFilePointer(h, 0, NULL, FILE_END) == 0xFFFFFFFFUL) {
        CloseHandle(h);
        return;
    }
    g_log = h;
    g_written = size;
}

static void put(const char *line, unsigned len)
{
    DWORD done = 0;

    if (g_log == INVALID_HANDLE_VALUE)
        return;
    if (g_written + len > VO_LOG_MAX_BYTES)
        return;
    if (!WriteFile(g_log, line, len, &done, NULL)) {
        CloseHandle(g_log);
        g_log = INVALID_HANDLE_VALUE;
        return;
    }
    g_written += done;
}

static void put_line(char *buf, unsigned size)
{
    unsigned n = vo_strlcat(buf, size, "\r\n");

    put(buf, n);
}

void vo_log(const char *msg)
{
    char buf[512];

    vo_strlcpy(buf, sizeof buf, msg);
    put_line(buf, sizeof buf);
}

void vo_log_s(const char *msg, const char *value)
{
    char buf[512];

    vo_strlcpy(buf, sizeof buf, msg);
    vo_strlcat(buf, sizeof buf, value);
    put_line(buf, sizeof buf);
}

void vo_log_n(const char *msg, unsigned long value)
{
    char buf[512];
    char num[16];
    unsigned i = sizeof num - 1;

    num[i] = '\0';
    do {
        num[--i] = (char)('0' + (value % 10UL));
        value /= 10UL;
    } while (value != 0 && i > 0);
    vo_strlcpy(buf, sizeof buf, msg);
    vo_strlcat(buf, sizeof buf, num + i);
    put_line(buf, sizeof buf);
}

void vo_log_close(void)
{
    if (g_log != INVALID_HANDLE_VALUE) {
        CloseHandle(g_log);
        g_log = INVALID_HANDLE_VALUE;
    }
}
