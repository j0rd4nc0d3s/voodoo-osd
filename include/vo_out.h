/* voodoo-osd - output folders and files (src/output.c). Everything the proxy
 * writes outside its log goes through here. */
#ifndef VO_OUT_H
#define VO_OUT_H

#include "vo.h"

enum { VO_OUT_BENCHMARKS, VO_OUT_SCREENSHOTS, VO_OUT_KINDS };

/* Reads [output] and creates the folders; an invalid one falls back to the
 * default next to the DLL. 'ini' is the full path of glideovl.ini. */
void vo_out_init(const char *ini);

/* Can this folder be used? NULL = yes, else why not. For a path typed or chosen
 * by a person, before anything is made: the same checks the proxy makes on
 * [output] benchmarks_dir / screenshots_dir (a plain X:\\folder path on a local
 * disk, not a network or CD-ROM drive, no longer than 179 characters, no level
 * that is a file, nothing inside the Windows or system folders). Creates nothing. */
const char *vo_out_check(const char *path);

/* Folder in use, without trailing backslash; "" = nothing can be written. */
const char *vo_out_dir(int kind);

/* The game's executable without folder or extension, safe for a file name. */
void vo_out_exe(char *out, unsigned size);
/* How many files of that folder match 'pattern' (the program's own). */
unsigned vo_out_count(int kind, const char *pattern);

/* Creates a new file <exe>_<date>_<time><tag>[_2.._999].<ext>, never an existing
 * one, if the disk has room for 'need' bytes. 'tag' (up to 11 characters) and
 * 'ext' (up to 4) are the program's own. path must hold MAX_PATH characters.
 * Returns INVALID_HANDLE_VALUE (and logs why) on failure. */
HANDLE vo_out_create(int kind, const SYSTEMTIME *when, const char *tag, const char *ext,
                     unsigned long need, char *path, unsigned size);

#endif
