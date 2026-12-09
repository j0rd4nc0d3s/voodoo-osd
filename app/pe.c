/* voodoo-osd.exe - reads the import tables of a 32-bit executable, with limits. */
#include "pe.h"

#define MAX_SECTIONS 96U
#define MAX_IMPORTS 1024U
#define NAME_ROOM 32U

static unsigned long u32(const unsigned char *p)
{
    return (unsigned long)p[0] | ((unsigned long)p[1] << 8) | ((unsigned long)p[2] << 16) |
           ((unsigned long)p[3] << 24);
}

static unsigned u16(const unsigned char *p)
{
    return (unsigned)p[0] | ((unsigned)p[1] << 8);
}

typedef struct {
    unsigned long va, span, raw;
} section_t;

typedef struct {
    pe_read_fn rd;
    void *ctx;
    unsigned long size;
    unsigned nsec;
    section_t sec[MAX_SECTIONS];
} image_t;

/* The file offset of an address inside the image, 0 if it is not in a section
 * of the file (offset 0 is the DOS header, never an import). */
static unsigned long to_offset(const image_t *im, unsigned long rva, unsigned long need)
{
    unsigned i;

    for (i = 0; i < im->nsec; i++) {
        const section_t *s = &im->sec[i];

        if (rva >= s->va && rva - s->va < s->span && need <= s->span - (rva - s->va)) {
            unsigned long off = s->raw + (rva - s->va);

            if (off >= s->raw && off < im->size && need <= im->size - off)
                return off;
        }
    }
    return 0;
}

static char lower(unsigned char c)
{
    return (char)(c >= 'A' && c <= 'Z' ? c + ('a' - 'A') : c);
}

/* 'name' (NUL ended, at most NAME_ROOM - 1 characters) is "glide2x.dll" or "glide3x.dll". */
static void note_name(const char *name, pe_glide *out)
{
    static const char want[] = "glide?x.dll";
    unsigned i;

    for (i = 0; want[i] != '\0'; i++) {
        if (want[i] == '?') {
            if (name[i] != '2' && name[i] != '3')
                return;
        } else if (lower((unsigned char)name[i]) != want[i]) {
            return;
        }
    }
    if (name[i] != '\0')
        return;
    if (name[5] == '2')
        out->imports2 = 1;
    else
        out->imports3 = 1;
}

/* The name at an RVA; 1 = read. */
static int read_name(const image_t *im, unsigned long rva, char *name)
{
    unsigned long off = to_offset(im, rva, 1);
    unsigned n = NAME_ROOM - 1U, i;

    name[0] = '\0';
    if (off == 0)
        return 0;
    if (im->size - off < n)
        n = (unsigned)(im->size - off);
    if (n == 0 || !im->rd(im->ctx, off, name, n))
        return 0;
    for (i = 0; i < n; i++)
        if (name[i] == '\0')
            return 1;
    name[0] = '\0';             /* too long to be ours */
    return 1;
}

/* Walks a table of descriptors 'step' bytes long whose DLL name is the RVA at 'name_at'. */
static void walk(const image_t *im, unsigned long rva, unsigned long total, unsigned step,
                 unsigned name_at, pe_glide *out)
{
    unsigned long off;
    unsigned n;

    if (rva == 0 || total == 0)
        return;
    for (n = 0; n < MAX_IMPORTS; n++) {
        unsigned char d[32];
        char name[NAME_ROOM];
        unsigned long name_rva;

        off = to_offset(im, rva + (unsigned long)n * step, step);
        if (off == 0 || !im->rd(im->ctx, off, d, step))
            return;
        name_rva = u32(d + name_at);
        if (name_rva == 0)
            return;
        if (read_name(im, name_rva, name))
            note_name(name, out);
    }
}

/* Does the text "glide2x" / "glide3x" appear anywhere in the file? A game that
 * loads Glide by name (LoadLibrary) has no import for it. */
static void scan_text(pe_read_fn rd, void *ctx, unsigned long size, pe_glide *out)
{
    static unsigned char buf[16384 + 8];
    unsigned long off = 0, limit = size < PE_MAX_TEXT ? size : PE_MAX_TEXT;

    if (size > PE_MAX_TEXT)
        out->partial = 1;
    while (off < limit) {
        unsigned long left = limit - off;
        unsigned n = left < 16384UL ? (unsigned)left : 16384U, i;

        if (!rd(ctx, off, buf, n))
            return;
        for (i = 0; i + 7 <= n; i++) {
            if (lower(buf[i]) == 'g' && lower(buf[i + 1]) == 'l' && lower(buf[i + 2]) == 'i' &&
                lower(buf[i + 3]) == 'd' && lower(buf[i + 4]) == 'e' && lower(buf[i + 6]) == 'x') {
                if (buf[i + 5] == '2')
                    out->text2 = 1;
                else if (buf[i + 5] == '3')
                    out->text3 = 1;
            }
        }
        if (n < 16384U)
            break;
        off += n - 6UL;             /* a name cut by the end of the block is found in the next */
    }
}

int pe_glide_scan(pe_read_fn rd, void *ctx, unsigned long size, pe_glide *out)
{
    image_t im;
    unsigned char dos[64], nt[24 + 96 + 16 * 8], sh[40];
    unsigned long nt_off, sect_off, imp_rva, imp_size, dly_rva, dly_size;
    unsigned nsec, optsize, ndirs, i, magic;
    unsigned char *p = (unsigned char *)out;

    for (i = 0; i < sizeof *out; i++)
        p[i] = 0;
    im.rd = rd;
    im.ctx = ctx;
    im.size = size;
    im.nsec = 0;
    if (size < sizeof dos)
        return PE_NOT_PE;
    if (!rd(ctx, 0, dos, sizeof dos))
        return PE_READ;
    if (dos[0] != 'M' || dos[1] != 'Z')
        return PE_NOT_PE;
    nt_off = u32(dos + 0x3C);
    if (nt_off < sizeof dos || nt_off > size || size - nt_off < sizeof nt)
        return PE_UNSUPPORTED;      /* a DOS program, or one with a header that does not fit */
    if (!rd(ctx, nt_off, nt, sizeof nt))
        return PE_READ;
    if (nt[0] != 'P' || nt[1] != 'E' || nt[2] != 0 || nt[3] != 0)
        return PE_UNSUPPORTED;      /* NE, LE: Windows 3.x or DOS extenders */
    if (u16(nt + 4) != 0x14C)
        return PE_UNSUPPORTED;
    nsec = u16(nt + 6);
    optsize = u16(nt + 20);
    magic = u16(nt + 24);
    if (magic != 0x10B)
        return PE_UNSUPPORTED;
    if (nsec == 0 || nsec > MAX_SECTIONS || optsize < 96 || optsize > 1024)
        return PE_BAD;
    ndirs = (unsigned long)u32(nt + 24 + 92) > 16UL ? 16U : (unsigned)u32(nt + 24 + 92);
    if (ndirs < 2 || (unsigned long)96 + (unsigned long)ndirs * 8UL > optsize)
        return PE_BAD;
    if (ndirs * 8U + 96U + 24U > sizeof nt)
        ndirs = (unsigned)((sizeof nt - 24U - 96U) / 8U);
    imp_rva = u32(nt + 24 + 96 + 1 * 8);
    imp_size = u32(nt + 24 + 96 + 1 * 8 + 4);
    dly_rva = ndirs > 13 ? u32(nt + 24 + 96 + 13 * 8) : 0;
    dly_size = ndirs > 13 ? u32(nt + 24 + 96 + 13 * 8 + 4) : 0;
    sect_off = nt_off + 24UL + optsize;
    if (sect_off > size || (unsigned long)nsec * 40UL > size - sect_off)
        return PE_BAD;
    for (i = 0; i < nsec; i++) {
        unsigned long vsize, rsize, raw;

        if (!rd(ctx, sect_off + (unsigned long)i * 40UL, sh, sizeof sh))
            return PE_READ;
        vsize = u32(sh + 8);
        rsize = u32(sh + 16);
        raw = u32(sh + 20);
        im.sec[i].va = u32(sh + 12);
        im.sec[i].span = vsize > rsize ? vsize : rsize;
        im.sec[i].raw = raw;
        if (raw > size)
            im.sec[i].span = 0;             /* no data in the file */
        else if (im.sec[i].span > size - raw)
            im.sec[i].span = size - raw;
    }
    im.nsec = nsec;
    walk(&im, imp_rva, imp_size, 20, 12, out);
    walk(&im, dly_rva, dly_size, 32, 4, out);
    scan_text(rd, ctx, size, out);
    return PE_OK;
}
