#!/usr/bin/env python3
"""Build a homebrew Nintendo DS .nds ROM from arm7/arm9 binaries plus a banner.

Generates the NDS cartridge header (Nintendo logo, secure-area and header
CRC16s), writes the binaries at their card offsets, and appends the
icon/title banner used by homebrew menus.
"""
import argparse
import struct

NINTENDO_LOGO = bytes([
    0x24, 0xFF, 0xAE, 0x51, 0x69, 0x9A, 0xA2, 0x21, 0x3D, 0x84, 0x82, 0x0A, 0x84, 0xE4, 0x09, 0xAD,
    0x11, 0x24, 0x8B, 0x98, 0xC0, 0x81, 0x7F, 0x21, 0xA3, 0x52, 0xBE, 0x19, 0x93, 0x09, 0xCE, 0x20,
    0x10, 0x46, 0x4A, 0x4A, 0xF8, 0x27, 0x31, 0xEC, 0x58, 0xC7, 0xE8, 0x33, 0x82, 0xE3, 0xCE, 0xBF,
    0x85, 0xF4, 0xDF, 0x94, 0xCE, 0x4B, 0x09, 0xC1, 0x94, 0x56, 0x8A, 0xC0, 0x13, 0x72, 0xA7, 0xFC,
    0x9F, 0x84, 0x4D, 0x73, 0xA3, 0xCA, 0x9A, 0x61, 0x58, 0x97, 0xA3, 0x27, 0xFC, 0x03, 0x98, 0x76,
    0x23, 0x1D, 0xC7, 0x61, 0x03, 0x04, 0xAE, 0x56, 0xBF, 0x38, 0x84, 0x00, 0x40, 0xA7, 0x0E, 0xFD,
    0xFF, 0x52, 0xFE, 0x03, 0x6F, 0x95, 0x30, 0xF1, 0x97, 0xFB, 0xC0, 0x85, 0x60, 0xD6, 0x80, 0x25,
    0xA9, 0x63, 0xBE, 0x03, 0x01, 0x4E, 0x38, 0xE2, 0xF9, 0xA2, 0x34, 0xFF, 0xBB, 0x3E, 0x03, 0x44,
    0x78, 0x00, 0x90, 0xCB, 0x88, 0x11, 0x3A, 0x94, 0x65, 0xC0, 0x7C, 0x63, 0x87, 0xF0, 0x3C, 0xAF,
    0xD6, 0x25, 0xE4, 0x8B, 0x38, 0x0A, 0xAC, 0x72, 0x21, 0xD4, 0xF8, 0x07,
])


def crc16(data, crc=0xFFFF):
    for byte in data:
        crc ^= byte
        for _ in range(8):
            if crc & 1:
                crc = (crc >> 1) ^ 0xA001
            else:
                crc >>= 1
    return crc & 0xFFFF


def align(n, boundary):
    return (n + boundary - 1) & ~(boundary - 1)


def make_banner(title_en, icon_rows, palette):
    icon = bytearray(0x200)
    for y, row in enumerate(icon_rows):
        for x in range(32):
            ch = row[x]
            idx = 0 if ch == '.' else (ord(ch) - ord('A') + 1)
            off = y * 32 + x
            if off % 2 == 0:
                icon[off // 2] |= idx & 0x0F
            else:
                icon[off // 2] |= (idx & 0x0F) << 4
    pal = bytearray(0x20)
    pal[0] = 0x00
    pal[1] = 0x00
    for i, c in enumerate(palette):
        struct.pack_into('<H', pal, (i + 1) * 2, c)
    titles = bytearray(0x600)
    for slot in range(6):
        encoded = title_en.encode('utf-16-le')
        titles[slot * 0x100:slot * 0x100 + len(encoded)] = encoded
    banner = bytearray()
    banner += struct.pack('<H', 0x0001)
    banner += struct.pack('<H', 0)
    banner += bytes(0x1C)
    banner += icon
    banner += pal
    banner += titles
    struct.pack_into('<H', banner, 2, crc16(banner))
    return bytes(banner)


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--arm9', required=True)
    ap.add_argument('--arm7', required=True)
    ap.add_argument('--title', default='AETHER KNIGHT')
    ap.add_argument('--code', default='AKNS')
    ap.add_argument('--maker', default='HB')
    ap.add_argument('--banner-title', default='Aether Knights')
    ap.add_argument('-o', '--output', required=True)
    args = ap.parse_args()

    import os
    import sys
    sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
    from icon import ICON_ROWS, ICON_PALETTE

    arm9 = open(args.arm9, 'rb').read()
    arm7 = open(args.arm7, 'rb').read()

    arm9_off = 0x200
    arm9_len = len(arm9)
    arm7_off = align(arm9_off + arm9_len, 0x200)
    arm7_len = len(arm7)
    banner_off = align(arm7_off + arm7_len, 0x200)

    banner = make_banner(args.banner_title, ICON_ROWS, ICON_PALETTE)

    rom = bytearray(banner_off + len(banner))
    rom[arm9_off:arm9_off + arm9_len] = arm9
    rom[arm7_off:arm7_off + arm7_len] = arm7
    rom[banner_off:banner_off + len(banner)] = banner

    header = bytearray(0x200)
    header[0x00:0x0C] = args.title[:12].ljust(12).encode('ascii')
    header[0x0C:0x10] = args.code[:4].ljust(4).encode('ascii')
    header[0x10:0x12] = args.maker[:2].ljust(2).encode('ascii')
    header[0x12] = 0x00
    header[0x13] = 0x00
    size = len(rom)
    devcap = -18
    x = size
    while x:
        x >>= 1
        devcap += 1
    header[0x14] = devcap if devcap > 0 else 0
    header[0x1F] = 0x00
    struct.pack_into('<I', header, 0x20, arm9_off)
    struct.pack_into('<I', header, 0x24, 0x02000000)
    struct.pack_into('<I', header, 0x28, 0x02000000)
    struct.pack_into('<I', header, 0x2C, arm9_len)
    struct.pack_into('<I', header, 0x30, arm7_off)
    struct.pack_into('<I', header, 0x34, 0x02380000)
    struct.pack_into('<I', header, 0x38, 0x02380000)
    struct.pack_into('<I', header, 0x3C, arm7_len)
    header[0x60:0x68] = bytes([0x00, 0x60, 0x58, 0x00, 0xF8, 0x08, 0x18, 0x00])
    struct.pack_into('<I', header, 0x68, banner_off)
    if arm9_off < 0x8000:
        secure = bytes(rom[arm9_off:]) + b'\xff' * (0x8000 - arm9_off)
        secure = secure[:0x8000 - arm9_off]
        struct.pack_into('<H', header, 0x6C, crc16(secure))
    else:
        struct.pack_into('<H', header, 0x6C, 0)
    struct.pack_into('<H', header, 0x6E, 0x051E)
    header[0xC0:0x15C] = NINTENDO_LOGO
    struct.pack_into('<I', header, 0x80, size)
    struct.pack_into('<I', header, 0x84, 0x200)
    struct.pack_into('<H', header, 0x15E, crc16(header[:0x15E]))

    rom[0:0x200] = header
    open(args.output, 'wb').write(rom)
    print('%s: %d bytes, arm9@0x%x (%d B), arm7@0x%x (%d B), banner@0x%x, '
          'header_crc=0x%04x' % (args.output, size, arm9_off, arm9_len,
                                 arm7_off, arm7_len, banner_off,
                                 crc16(header[:0x15E])))


if __name__ == '__main__':
    main()
