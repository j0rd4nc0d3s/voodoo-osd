/* voodoo-osd - shared declarations. Win32 ANSI API only (Windows 98). */
#ifndef VO_H
#define VO_H

#include <windows.h>

/* Forwarding table (defined in the generated assembly): one slot per export.
 * Every exported function is "jmp [vo_tbl[i]]". Slots start pointing at safe
 * stubs that return 0, and are replaced by the real function addresses. */
extern void *vo_tbl[];
extern const char * const vo_names[]; /* generated, NULL terminated */
extern const unsigned vo_count;       /* generated */

/* Bounded strings (src/str.c): always NUL terminate, never write past dstsz. */
unsigned vo_strlcpy(char *dst, unsigned dstsz, const char *src);
unsigned vo_strlcat(char *dst, unsigned dstsz, const char *src);
int vo_ends_with_nocase(const char *s, const char *suffix);

/* Path validation (src/path.c): absolute "X:\..." path, safe characters only. */
int vo_path_is_safe_absolute(const char *path);

/* Log (src/log.c): size limited, next to the DLL. */
#define VO_LOG_MAX_BYTES 32768UL
void vo_log_open(const char *path);
void vo_log(const char *msg);
void vo_log_s(const char *msg, const char *value);
void vo_log_n(const char *msg, unsigned long value);
void vo_log_close(void);

#endif
