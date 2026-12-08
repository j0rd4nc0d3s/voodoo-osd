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
unsigned vo_strlen(const char *s);
/* Appends v / 10^decimals ("12.34" for 1234, 2). */
void vo_cat_dec(char *dst, unsigned dstsz, unsigned long v, int decimals);

/* Proxy core (src/proxy.c) services for the overlay. */
void *vo_real_proc(const char *name);           /* address in the real DLL, or NULL */
int vo_install(const char *name, void *hook);   /* route export 'name' to 'hook'; 1 = ok */

/* Overlay (src/overlay.c): hooks a few exports; does nothing when disabled in the INI. */
void vo_overlay_init(const char *ini, const char *real_dll_path);
void vo_overlay_shutdown(void);

/* Nesting of the glide2x and glide3x proxies (src/layer.c). */
void vo_layer_init(void);
void vo_layer_shutdown(void);
int vo_layer_inner(void);       /* 1 = called from inside the other layer */
void vo_layer_enter(void);      /* around a hooked call into the real DLL */
void vo_layer_leave(void);

/* Path validation (src/path.c): absolute "X:\..." path, safe characters only. */
int vo_path_is_safe_absolute(const char *path);

/* Log (src/log.c): size limited, next to the DLL. */
#define VO_LOG_MAX_BYTES 32768UL
#define VO_LOG_HEADROOM 8192UL  /* start over at open unless this much is still free */
void vo_log_open(const char *path);
void vo_log(const char *msg);
void vo_log_s(const char *msg, const char *value);
void vo_log_n(const char *msg, unsigned long value);
void vo_log_close(void);

#endif
