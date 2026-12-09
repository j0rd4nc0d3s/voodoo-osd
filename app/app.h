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
#include "vo_core.h"
#include "vo_draw.h"
#include <commctrl.h>
#include "pe.h"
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
/* The same for a file with another name (a temporary copy) that must be the
 * proxy 'name' ("glide2x" or "glide3x"). */
int app_dll_kind_named(const char *path, const char *name, char *version, unsigned size);

/* ---- install.c: the proxies in a game folder ---- */

enum { ACT_NONE, ACT_COPY, ACT_UPDATE, ACT_KEEP, ACT_BLOCKED, ACT_NO_SOURCE };

typedef struct {
    char name[16];                      /* glide2x.dll, glide3x.dll, glideovl.ini */
    int action;                         /* what Install will do to it */
    char src[MAX_PATH], dst[MAX_PATH];
    char src_version[24], dst_version[24];
} inst_item;

typedef struct {
    char tool_dir[MAX_PATH], game_dir[MAX_PATH];
    char game[40];                      /* the folder name of the game, made safe */
    inst_item item[3];
    int n;
    int blocked;                        /* something stops it: nothing at all will be done */
    int will_change;                    /* there is something to copy */
    char why[160];                      /* what stops it, for the person */
} inst_plan;

typedef struct {
    int del_ini, del_log;               /* only when the person said yes */
} uninst_opts;

typedef struct {
    int removed_dlls, kept_foreign, removed_ini, removed_log;
} uninst_result;

/* A folder a game may be in: it exists, a plain local path, not the Windows folders. */
int inst_folder_ok(const char *dir, const char **why);
void inst_game_name(const char *game_dir, char *out, unsigned size);
/* What Install would do, without doing it. 1 = it can go ahead. */
int inst_plan_make(inst_plan *p, const char *tool_dir, const char *game_dir, int want2, int want3);
int inst_apply(const inst_plan *p, char *err, unsigned size);
int inst_uninstall(const char *game_dir, const uninst_opts *o, uninst_result *r, char *err,
                   unsigned size);

/* Reads the imports of a game .exe: PE_OK, or why not. */
int inst_scan_exe(const char *exe, pe_glide *g);

/* ---- known.c: the game folders installed in (voodoo-osd.ini) ---- */

#define KNOWN_MAX 64

typedef struct {
    char path[MAX_PATH];
    int missing;                        /* the folder is gone */
} known_entry;

typedef struct {
    char ini[MAX_PATH];
    known_entry e[KNOWN_MAX];
    int n;
    int dropped;                        /* entries of the file that were not valid paths */
    char last[MAX_PATH];                /* the game folder edited last time, "" = the template */
} known_t;

void known_load(known_t *k, const char *tool_dir);
int known_find(const known_t *k, const char *path);
int known_add(known_t *k, const char *path);
void known_remove(known_t *k, int index);
int known_save(const known_t *k);
void known_set_last(known_t *k, const char *folder);
#define NPAGES 4
extern HWND g_pages[NPAGES];       /* Overlay, Capture, Install, About */
extern known_t g_known;             /* the one the window and the Install page share */
extern cfg_t app_cfg;                /* the settings being edited */

/* ---- preview.c ---- */

#define PV_W 256
#define PV_H 192
/* Draws the overlay as the Glide renderer would, on a sample game screen of
 * w x h pixels, into panel (PV_W x PV_H, 0x00RRGGBB). zoom 0 = the whole
 * screen scaled down; 1 = the overlay and a margin, as large as fits. */
void pv_render(const cfg_t *c, int w, int h, int zoom, unsigned long *panel);

/* ---- bind.c: controls bound to options of the table ---- */

enum { B_CHECK, B_CHOICE, B_KEY, B_ALT, B_SIZE, B_NUM };

typedef struct {
    int ctl, opt, kind;
    int strbase;                        /* B_CHOICE: IDS_xxx of the first name */
    int spin;                           /* B_NUM: the up-down control, 0 = none */
} bind_t;

void bind_fill(HWND dlg, const bind_t *b, int n);
void bind_load(HWND dlg, const cfg_t *c, const bind_t *b, int n);
/* A control sent a notification. 0 = not one of ours, 1 = handled (nothing
 * changed), 2 = the value in 'c' changed. */
int bind_command(HWND dlg, cfg_t *c, const bind_t *b, int n, int ctl, int code);
void bind_combo_add(HWND dlg, int ctl, const char *text);

/* ---- the pages of the window; each shows the settings again on WM_APP + 1 ---- */
#define WM_APP_CHANGED (WM_APP)         /* page -> window: a value changed */
#define WM_APP_REFRESH (WM_APP + 1)     /* window -> page: show the settings again */
#define WM_APP_VALIDATE (WM_APP + 2)    /* window -> page: a value elsewhere changed */
#define WM_APP_OPEN (WM_APP + 3)        /* page -> window: edit the glideovl.ini in lParam (a path) */
#define WM_APP_KNOWN (WM_APP + 4)       /* page -> window: the list of games changed */
BOOL CALLBACK page_proc(HWND dlg, UINT msg, WPARAM wp, LPARAM lp);      /* Overlay */
BOOL CALLBACK capture_proc(HWND dlg, UINT msg, WPARAM wp, LPARAM lp);   /* Capture */
BOOL CALLBACK install_proc(HWND dlg, UINT msg, WPARAM wp, LPARAM lp);   /* Install */
BOOL CALLBACK about_proc(HWND dlg, UINT msg, WPARAM wp, LPARAM lp);     /* About */

/* ---- strings (the STRINGTABLE of the resources) ---- */
void app_str(UINT id, char *out, unsigned size);

/* ---- selftest.c, selftest_inst.c: voodoo-osd.exe /selftest <folder> ---- */
int app_selftest(const char *folder);
extern int st_fail;
extern char st_dir[MAX_PATH];
void st_say(const char *a, const char *b);
void st_check(int ok, const char *what);
void st_path_of(char *out, unsigned size, const char *name);
int st_write_file(const char *path, const char *text);
unsigned st_read_file(const char *path, char *out, unsigned size);
int st_has(const char *text, const char *part);
void selftest_install(void);
int st_open(const char *folder);
void st_close(void);
/* "/guitest": drives the open window with messages (guitest.c); returns the failures. */
int app_guitest(HWND dlg);

extern HINSTANCE g_inst;

#endif
