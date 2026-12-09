/* voodoo-osd.exe - the configuration tool (see docs/TOOL.md). Win32 ANSI API
 * only, classic look, no C runtime. The proxies never use anything in here;
 * the tool shares src/options.c, lines.c, scene.c, font.c, gamma.c, path.c and
 * output.c with them. */
#ifndef APP_H
#define APP_H

#ifndef VO_VERSION
#define VO_VERSION "dev"
#endif

#include "vo.h"
#include "vo_opts.h"
#include "vo_lines.h"
#include "vo_out.h"
#include "vo_draw.h"
#include <commctrl.h>
#include "res/resource.h"

/* ---- cfg.c: the settings of one glideovl.ini, as text ---- */

#define CFG_TEXT 260

typedef struct {
    char ini[MAX_PATH];
    char orig[VO_O_COUNT][CFG_TEXT];    /* what the proxy reads from the file now */
    char cur[VO_O_COUNT][CFG_TEXT];     /* what the window shows */
    int backed_up;                      /* glideovl.ini.bak made in this session */
} cfg_t;

/* 1 = 'path' may be edited: named glideovl.ini, a plain local path, its folder
 * outside the Windows and system folders. Otherwise why is in 'why' (or NULL). */
int cfg_ini_ok(const char *path, const char **why);
/* Reads every option of the file through the same code as the proxy. */
int cfg_load(cfg_t *c, const char *ini);
/* Sets the window's value to the default of every option. */
void cfg_defaults(cfg_t *c);
/* 1 = something differs from the file. */
int cfg_dirty(const cfg_t *c);
/* Sets one value; 0 = refused (the proxy would not read it as written). */
int cfg_set(cfg_t *c, int id, const char *text);
/* Writes the changed keys only. 0 = failed, 'err' says what. */
int cfg_save(cfg_t *c, char *err, unsigned size);
/* Numbers of the current text: BOOL, INT, ALT value; CHOICE index (-1 = none). */
long cfg_num(const cfg_t *c, int id);
/* The text of an option's default. */
void cfg_default_text(int id, char *out, unsigned size);

/* ---- verinfo.c: which DLLs are ours ---- */

enum { DLL_NONE, DLL_OURS, DLL_OTHER };
/* Looks at a DLL file; 'version' gets "0.3.0" for ours. */
int app_dll_kind(const char *path, char *version, unsigned size);

/* ---- preview.c ---- */

#define PV_W 256
#define PV_H 192
/* Draws the overlay as the Glide renderer would, on a sample game screen of
 * w x h pixels, into panel (PV_W x PV_H, 0x00RRGGBB). zoom 0 = the whole
 * screen scaled down; 1 = the overlay and a margin, as large as fits. */
void pv_render(const cfg_t *c, int w, int h, int zoom, unsigned long *panel);

/* ---- page.c: the Overlay page of the window ---- */
BOOL CALLBACK page_proc(HWND dlg, UINT msg, WPARAM wp, LPARAM lp);
/* Shows the settings again (after a file was loaded, or Defaults). */
void page_refresh(HWND dlg);

/* ---- strings (the STRINGTABLE of the resources) ---- */
void app_str(UINT id, char *out, unsigned size);

/* ---- selftest.c: voodoo-osd.exe /selftest <folder> ---- */
int app_selftest(const char *folder);

extern HINSTANCE g_inst;

#endif
