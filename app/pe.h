/* voodoo-osd.exe - which Glide DLL does a game use (app/pe.c). Reads the import
 * tables of a 32-bit Windows executable through a callback, so the same code
 * runs on a file (Win32) and on a buffer (tests). Every offset and size in the
 * file is checked against its length; nothing it says is trusted. Plain C. */
#ifndef APP_PE_H
#define APP_PE_H

/* Reads n bytes at offset off into buf; 1 = all read. */
typedef int (*pe_read_fn)(void *ctx, unsigned long off, void *buf, unsigned n);

typedef struct {
    int imports2, imports3;     /* the import table (or the delay-load table) names glide2x.dll / glide3x.dll */
    int text2, text3;           /* the file contains the text "glide2x" / "glide3x" (loaded by name?) */
    int partial;                /* the text search stopped at its limit */
} pe_glide;

enum {
    PE_OK,
    PE_NOT_PE,                  /* not an executable of Windows */
    PE_UNSUPPORTED,             /* a 16-bit or 64-bit program: Glide 2/3 games are 32-bit */
    PE_BAD,                     /* headers that do not add up */
    PE_READ                     /* the file could not be read */
};

#define PE_MAX_TEXT (32UL * 1024UL * 1024UL)    /* bytes searched for the text */

/* Fills 'out' (zeroed first). On anything but PE_OK the fields are unreliable. */
int pe_glide_scan(pe_read_fn rd, void *ctx, unsigned long size, pe_glide *out);

#endif
