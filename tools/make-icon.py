#!/usr/bin/env python3
"""Writes app/res/voodoo-osd.ico: a small game screen with the overlay in its
top left corner (black box, orange names, white values). 32x32 and 16x16, 32 bit.
Usage: tools/make-icon.py   (from the root of the repository)"""
import struct


def icon(n):
    px = [[(0, 0, 0, 0)] * n for _ in range(n)]
    sc = n / 32.0

    def rect(x0, y0, x1, y1, c):
        for y in range(max(0, y0), min(n, y1)):
            for x in range(max(0, x0), min(n, x1)):
                px[y][x] = c

    def r(x0, y0, x1, y1, c):
        a, b = int(x0 * sc + .5), int(y0 * sc + .5)
        rect(a, b, max(int(x1 * sc + .5), a + 1), max(int(y1 * sc + .5), b + 1), c)

    r(1, 3, 31, 29, (40, 40, 48, 255))          # the frame of the screen
    r(2, 4, 30, 28, (24, 44, 96, 255))          # sky
    r(2, 18, 30, 28, (70, 52, 38, 255))         # ground
    r(3, 5, 20, 17, (0, 0, 0, 255))             # the overlay's box
    orange, white = (255, 120, 0, 255), (255, 255, 255, 255)
    for i, (names, values) in enumerate([(4, 5), (4, 6), (3, 5), (5, 4)]):
        y = 6 + i * 3
        r(4, y, 4 + names, y + 2, orange)
        r(4 + names + 1, y, 4 + names + 1 + values, y + 2, white)
    return px


def image(n):
    px = icon(n)
    out = struct.pack('<IiiHHIIiiII', 40, n, n * 2, 1, 32, 0, 0, 0, 0, 0, 0)
    for y in range(n - 1, -1, -1):
        for x in range(n):
            r, g, b, a = px[y][x]
            out += bytes((b, g, r, a))
    stride = ((n + 31) // 32) * 4
    for y in range(n - 1, -1, -1):
        row = bytearray(stride)
        for x in range(n):
            if px[y][x][3] == 0:
                row[x // 8] |= 0x80 >> (x % 8)
        out += bytes(row)
    return out


sizes = [32, 16]
images = [image(n) for n in sizes]
data = struct.pack('<HHH', 0, 1, len(sizes))
offset = 6 + 16 * len(sizes)
for n, img in zip(sizes, images):
    data += struct.pack('<BBBBHHII', n, n, 0, 0, 1, 32, len(img), offset)
    offset += len(img)
data += b''.join(images)
open('app/res/voodoo-osd.ico', 'wb').write(data)
