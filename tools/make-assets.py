#!/usr/bin/env python3
"""Makes the binary assets of the configuration tool from the pictures in img/:
  app/res/voodoo-osd.ico  from img/3dfx-interactive-logo.png (48, 32 and 16 pixels, 32 bit + mask)
  app/res/backdrop.bmp    from img/3dfx-techdemot.jpg (a 4:3 crop, 400x300, 24 bit): the sample
                          game screen the overlay preview is painted on
Needs libgdk_pixbuf (the pictures are decoded by it) and python3.
Usage: tools/make-assets.py   (from the root of the repository)"""
import ctypes
import struct

# GdkPixbuf decodes the pictures. The introspection data is often missing, so its
# C library is used directly.
gp = ctypes.CDLL("libgdk_pixbuf-2.0.so.0")
P = ctypes.c_void_p
gp.gdk_pixbuf_new_from_file.restype = P
gp.gdk_pixbuf_new_from_file.argtypes = [ctypes.c_char_p, ctypes.c_void_p]
gp.gdk_pixbuf_get_width.argtypes = [P]
gp.gdk_pixbuf_get_height.argtypes = [P]
gp.gdk_pixbuf_get_rowstride.argtypes = [P]
gp.gdk_pixbuf_get_n_channels.argtypes = [P]
gp.gdk_pixbuf_get_has_alpha.argtypes = [P]
gp.gdk_pixbuf_get_pixels.restype = ctypes.POINTER(ctypes.c_ubyte)
gp.gdk_pixbuf_get_pixels.argtypes = [P]
gp.gdk_pixbuf_add_alpha.restype = P
gp.gdk_pixbuf_add_alpha.argtypes = [P, ctypes.c_int, ctypes.c_ubyte, ctypes.c_ubyte, ctypes.c_ubyte]
gp.gdk_pixbuf_scale_simple.restype = P
gp.gdk_pixbuf_scale_simple.argtypes = [P, ctypes.c_int, ctypes.c_int, ctypes.c_int]
gp.gdk_pixbuf_new_subpixbuf.restype = P
gp.gdk_pixbuf_new_subpixbuf.argtypes = [P, ctypes.c_int, ctypes.c_int, ctypes.c_int, ctypes.c_int]
gp.gdk_pixbuf_new.restype = P
gp.gdk_pixbuf_new.argtypes = [ctypes.c_int, ctypes.c_int, ctypes.c_int, ctypes.c_int, ctypes.c_int]
gp.gdk_pixbuf_fill.argtypes = [P, ctypes.c_uint32]
gp.gdk_pixbuf_copy_area.argtypes = [P, ctypes.c_int, ctypes.c_int, ctypes.c_int, ctypes.c_int, P,
                                    ctypes.c_int, ctypes.c_int]
HYPER = 3


class Pixbuf:
    def __init__(self, handle):
        self.h = handle

    def width(self):
        return gp.gdk_pixbuf_get_width(self.h)

    def height(self):
        return gp.gdk_pixbuf_get_height(self.h)


def load(path):
    h = gp.gdk_pixbuf_new_from_file(path.encode(), None)
    if not h:
        raise SystemExit("cannot read " + path)
    if not gp.gdk_pixbuf_get_has_alpha(h):
        h = gp.gdk_pixbuf_add_alpha(h, 0, 0, 0, 0)
    return Pixbuf(h)


def scaled(pb, w, h):
    return Pixbuf(gp.gdk_pixbuf_scale_simple(pb.h, w, h, HYPER))


def pixels(pb):
    """Rows of (r, g, b, a) tuples."""
    w, h = pb.width(), pb.height()
    stride = gp.gdk_pixbuf_get_rowstride(pb.h)
    n = gp.gdk_pixbuf_get_n_channels(pb.h)
    data = gp.gdk_pixbuf_get_pixels(pb.h)
    rows = []
    for y in range(h):
        row = []
        for x in range(w):
            o = y * stride + x * n
            row.append((data[o], data[o + 1], data[o + 2], data[o + 3] if n == 4 else 255))
        rows.append(row)
    return rows


def icon_image(logo, n):
    px = pixels(scaled(logo, n, n))
    out = struct.pack("<IiiHHIIiiII", 40, n, n * 2, 1, 32, 0, 0, 0, 0, 0, 0)
    for y in range(n - 1, -1, -1):
        for x in range(n):
            r, g, b, a = px[y][x]
            out += bytes((b, g, r, a))
    stride = ((n + 31) // 32) * 4
    for y in range(n - 1, -1, -1):
        row = bytearray(stride)
        for x in range(n):
            if px[y][x][3] < 128:
                row[x // 8] |= 0x80 >> (x % 8)
        out += bytes(row)
    return out


def write_icon(src, dst):
    logo = load(src)
    # square, with the picture centred (the logo is square already)
    side = max(logo.width(), logo.height())
    sq = Pixbuf(gp.gdk_pixbuf_new(0, 1, 8, side, side))
    gp.gdk_pixbuf_fill(sq.h, 0)
    gp.gdk_pixbuf_copy_area(logo.h, 0, 0, logo.width(), logo.height(), sq.h,
                            (side - logo.width()) // 2, (side - logo.height()) // 2)
    sizes = [48, 32, 16]
    images = [icon_image(sq, n) for n in sizes]
    data = struct.pack("<HHH", 0, 1, len(sizes))
    offset = 6 + 16 * len(sizes)
    for n, img in zip(sizes, images):
        data += struct.pack("<BBBBHHII", n, n, 0, 0, 1, 32, len(img), offset)
        offset += len(img)
    open(dst, "wb").write(data + b"".join(images))


def write_backdrop(src, dst, w=400, h=300):
    pb = load(src)
    cw = pb.height() * 4 // 3                      # the middle 4:3 of a 16:9 picture
    crop = Pixbuf(gp.gdk_pixbuf_new_subpixbuf(pb.h, (pb.width() - cw) // 2, 0, cw, pb.height()))
    px = pixels(scaled(crop, w, h))
    stride = (w * 3 + 3) // 4 * 4
    body = b""
    for y in range(h - 1, -1, -1):
        row = b"".join(bytes((b, g, r)) for r, g, b, _ in px[y])
        body += row + b"\0" * (stride - w * 3)
    # a BITMAPINFOHEADER and the pixels, as the resource compiler wants a .bmp
    head = struct.pack("<IiiHHIIiiII", 40, w, h, 1, 24, 0, len(body), 2835, 2835, 0, 0)
    file_header = b"BM" + struct.pack("<IHHI", 14 + len(head) + len(body), 0, 0, 14 + len(head))
    open(dst, "wb").write(file_header + head + body)


write_icon("img/3dfx-interactive-logo.png", "app/res/voodoo-osd.ico")
write_backdrop("img/3dfx-techdemot.jpg", "app/res/backdrop.bmp")
