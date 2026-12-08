"""Decodes the pictures written by tests/image_test.c (or by the self-test) and
compares every pixel. Only the Python standard library; used by tests only."""
import struct
import sys
import zlib


def read_bmp(path):
    data = open(path, 'rb').read()
    assert data[:2] == b'BM' and struct.unpack_from('<I', data, 2)[0] == len(data), 'BMP header'
    offset = struct.unpack_from('<I', data, 10)[0]
    width, height, planes, bits = struct.unpack_from('<iiHH', data, 18)
    assert planes == 1 and bits == 24 and height > 0, 'BMP format'
    row = (width * 3 + 3) & ~3
    rows = []
    for y in range(height - 1, -1, -1):
        line = data[offset + y * row:offset + y * row + width * 3]
        rows.append([(line[x + 2], line[x + 1], line[x]) for x in range(0, width * 3, 3)])
    return width, height, rows


def read_png(path):
    data = open(path, 'rb').read()
    assert data[:8] == b'\x89PNG\r\n\x1a\n', 'PNG signature'
    pos, idat, size = 8, b'', None
    while pos < len(data):
        length, kind = struct.unpack_from('>I4s', data, pos)
        body = data[pos + 8:pos + 8 + length]
        assert zlib.crc32(kind + body) == struct.unpack_from('>I', data, pos + 8 + length)[0], 'CRC'
        if kind == b'IHDR':
            size = struct.unpack_from('>IIBBBBB', body)
            assert size[2:] == (8, 2, 0, 0, 0), 'PNG format'
        elif kind == b'IDAT':
            idat += body
        pos += 12 + length
    assert size is not None, 'no IHDR'
    width, height = size[:2]
    raw = zlib.decompress(idat)             # checks the Adler-32 too
    assert len(raw) == height * (1 + width * 3), 'PNG length'
    rows = []
    for y in range(height):
        line = raw[y * (1 + width * 3):(y + 1) * (1 + width * 3)]
        assert line[0] == 0, 'filter'
        rows.append([tuple(line[1 + x:4 + x]) for x in range(0, width * 3, 3)])
    return width, height, rows


def read(path):
    return read_png(path) if path.endswith('.png') else read_bmp(path)


def table(gamma):
    return [int((v / 255) ** (1 / gamma) * 255 + 0.5) for v in range(256)]


def from565(v):
    r, g, b = v >> 11, (v >> 5) & 63, v & 31
    return (r << 3 | r >> 2, g << 2 | g >> 4, b << 3 | b >> 2)


def compare(path, width, height, pixel, gammas):
    w, h, rows = read(path)
    assert (w, h) == (width, height), '%s is %dx%d' % (path, w, h)
    luts = [table(g) for g in gammas]
    for y in range(h):
        for x in range(w):
            want = tuple(lut[c] for lut, c in zip(luts, pixel(x, y)))
            assert rows[y][x] == want, '%s at %d,%d: %s, want %s' % (path, x, y, rows[y][x], want)


PATTERNS = {
    'pattern16': lambda x, y: from565((x * 223 + y * 1021) & 0xFFFF),
    'pattern32': lambda x, y: ((y * 5) & 255, (x * 3) & 255, (x + y) & 255),
    'blue': lambda x, y: (0, 0, 255),
}


def main():
    if sys.argv[1] == '--shot':     # <file> <pattern> <gamma>: a 640x480 screenshot
        gamma = float(sys.argv[4])
        compare(sys.argv[2], 640, 480, PATTERNS[sys.argv[3]], (gamma, gamma, gamma))
        return
    folder = sys.argv[1]
    for ext in ('bmp', 'png'):
        compare('%s/p16.%s' % (folder, ext), 297, 120,
                lambda x, y: from565((x * 223 + y * 1021) & 0xFFFF), (1.3, 1.7, 2.2))
        compare('%s/p32.%s' % (folder, ext), 297, 120,
                lambda x, y: ((y * 5) & 255, (x * 3) & 255, (x + y) & 255), (1.3, 1.7, 2.2))
    print('all pictures match')


if __name__ == '__main__':
    main()
