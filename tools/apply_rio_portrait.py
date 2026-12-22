#!/usr/bin/env python3
"""apply_rio_portrait.py - append Rio's 32x32 CSS portrait (and its flash) to the
Remix portrait sheet (reloc_misc/file_2565) inside a BattleShip-Remix.o2r archive.

Why a separate step: Torch extracts the sheet from the stock Smash Remix ROM, which has
no Rio entry; the archive is re-extracted on every build whose inputs changed, so the
portrait has to be re-applied after extraction.

Layout of the sheet (proven against the 92 stock portraits): each entry is a block of
0x860 bytes:
  +0x000  RGBA16 texture, 32x32, N64 TMEM odd-row XOR4 swizzle (0x800 bytes)
  +0x800  Bitmap (16 bytes), buf -> block base
  +0x810  Sprite (68 bytes), bitmap -> Bitmap
  +0x854  12 bytes of padding
Pointer fields are reloc-chain slots: a u32 word
  [31:16] = next slot (word offset), [15:0] = target (word offset), 0xFFFF ends.
The flash image of a portrait sits at offset + 0x860.

Usage:
    python3 tools/apply_rio_portrait.py <archive.o2r> [portrait.png] [--out <new.o2r>]

Without --out the archive is rewritten in place (member order kept). Re-running on an
already-patched archive replaces the existing Rio block instead of keeping it. Exit 1 if
the archive has no portrait sheet.
"""
import argparse
import os
import struct
import sys
import zipfile

SHEET_MEMBER = "reloc_misc/file_2565"
W = H = 32
SPRITE_STRIDE = 0x860          # the game adds this to the portrait offset for the flash
PORTRAIT_OFFSET = 0x30AA8      # kRemixCssPortraitOffset[0x61] in port/remix/remix_css_data.h
STOCK_END = 0x30AA8           # end of the 92 stock blocks (payload without the Rio block)
ASSET_DIR = os.path.join(os.path.dirname(os.path.dirname(os.path.abspath(__file__))), "assets", "rio")
DEFAULT_PNG = os.path.join(ASSET_DIR, "portrait_32.png")
# Full-resolution portrait art and the square of it the CSS thumbnail frames (head and shoulders).
# portrait_24.png (the earlier thumbnail) was the same square at 24x24, so both share one composition.
SOURCE_ART = os.path.join(ASSET_DIR, "portrait_art.png")
SOURCE_BOX = (0, 255, 2045, 2300)


def portrait_png(png_path):
    """The portrait PNG, generated from the full-resolution art when it is missing."""
    from PIL import Image
    if os.path.exists(png_path):
        return png_path
    if (os.path.normpath(png_path) == os.path.normpath(DEFAULT_PNG)) and os.path.exists(SOURCE_ART):
        im = Image.open(SOURCE_ART).convert("RGB").crop(SOURCE_BOX).resize((W, H), Image.LANCZOS)
        im.save(DEFAULT_PNG, optimize=True)
        print("generated " + DEFAULT_PNG + " from " + SOURCE_ART)
        return DEFAULT_PNG
    raise SystemExit("error: no portrait PNG at " + png_path)


def rgba16_texels(png_path):
    """32x32 RGBA16 (5551) texels, big-endian, with the N64 odd-row TMEM XOR4 swizzle."""
    from PIL import Image
    im = Image.open(portrait_png(png_path)).convert("RGBA")
    if im.size != (W, H):
        im = im.resize((W, H), Image.LANCZOS)
    px = im.load()
    tex = bytearray(W * H * 2)
    for y in range(H):
        for x in range(W):
            r, g, b, a = px[x, y]
            v = ((r >> 3) << 11) | ((g >> 3) << 6) | ((b >> 3) << 1) | (1 if a >= 128 else 0)
            tex[(y * W + x) * 2] = v >> 8
            tex[(y * W + x) * 2 + 1] = v & 0xFF
    row = W * 2
    for y in range(1, H, 2):                      # odd rows: swap the 4-byte halves of each 8-byte group
        for g in range(0, row, 8):
            o = y * row + g
            tex[o:o+4], tex[o+4:o+8] = tex[o+4:o+8], tex[o:o+4]
    return bytes(tex)


def white_flash(tex):
    out = bytearray(len(tex))
    for i in range(0, len(tex), 2):
        v = (tex[i] << 8) | tex[i+1]
        w = 0xFFFF if (v & 1) else 0x0000
        out[i], out[i+1] = w >> 8, w & 0xFF
    return bytes(out)


def put_sprite(out, s, bitmap_slot):
    struct.pack_into(">hh", out, s + 0x00, 0, 0)
    struct.pack_into(">hh", out, s + 0x04, W, H)
    struct.pack_into(">ff", out, s + 0x08, 1.0, 1.0)
    struct.pack_into(">hh", out, s + 0x10, 0, 0)
    struct.pack_into(">Hh", out, s + 0x14, 0x220, 0x1234)   # attr (SP_FASTCOPY|SP_TEXSHUF), zdepth
    out[s + 0x18:s + 0x1C] = b"\xFF\xFF\xFF\xFF"        # rgba
    struct.pack_into(">hh", out, s + 0x1C, 0, 0)           # startTLUT, nTLUT
    struct.pack_into(">hh", out, s + 0x24, 0, 1)           # istart, istep
    struct.pack_into(">hh", out, s + 0x28, 1, 36)          # nbitmaps, ndisplist
    struct.pack_into(">hh", out, s + 0x2C, H, H)           # bmheight, bmHreal
    out[s + 0x30] = 0                                     # G_IM_FMT_RGBA
    out[s + 0x31] = 2                                     # G_IM_SIZ_16b
    struct.pack_into(">I", out, s + 0x34, bitmap_slot // 4)  # bitmap (chain slot)


def build_sheet(stock_payload, png_path):
    """Rio's block appended after the stock payload: Sprite, Bitmap, texture, flash Sprite, Bitmap, flash texture."""
    tex = rgba16_texels(png_path)
    flash = white_flash(tex)

    payload = stock_payload[:STOCK_END]
    P = len(payload)                       # portrait Sprite == PORTRAIT_OFFSET
    assert P == PORTRAIT_OFFSET
    BM1 = P + 0x44                         # its Bitmap
    T1 = BM1 + 16                          # its texture
    P2 = P + SPRITE_STRIDE                 # flash Sprite
    BM2 = P2 + 0x44
    T2 = BM2 + 16
    end = (T2 + len(tex) + 15) & ~15

    out = bytearray(end)
    out[:len(payload)] = payload
    out[T1:T1 + len(tex)] = tex
    out[T2:T2 + len(flash)] = flash

    for bm in (BM1, BM2):
        struct.pack_into(">hhhh", out, bm + 0, W, W, 0, 0)      # width, width_img, s, t
        struct.pack_into(">hh", out, bm + 12, H, 0)             # actualHeight, LUToffset

    put_sprite(out, P, BM1)
    put_sprite(out, P2, BM2)

    def slot(slot_word, next_word, target_word):
        struct.pack_into(">I", out, slot_word * 4, ((next_word << 16) | target_word) & 0xFFFFFFFF)

    # Chain: last stock entry -> portrait Sprite -> BM1 -> T1 -> flash Sprite -> BM2 -> T2 (end)
    last_slot = 0x30A9C   # byte offset of the last stock chain word
    last_target = struct.unpack_from(">I", out, last_slot)[0] & 0xFFFF
    slot(last_slot // 4, (P + 0x34) // 4, last_target)
    slot((P + 0x34) // 4, (BM1 + 8) // 4, BM1 // 4)
    slot((BM1 + 8) // 4, (P2 + 0x34) // 4, T1 // 4)
    slot((P2 + 0x34) // 4, (BM2 + 8) // 4, BM2 // 4)
    slot((BM2 + 8) // 4, 0xFFFF, T2 // 4)
    return bytes(out), dict(P=P, BM1=BM1, T1=T1, P2=P2, BM2=BM2, T2=T2, end=end)


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("archive")
    parser.add_argument("portrait", nargs="?", default=DEFAULT_PNG)
    parser.add_argument("--out", default=None)
    args = parser.parse_args()

    zin = zipfile.ZipFile(args.archive)
    if SHEET_MEMBER not in zin.namelist():
        print("error: " + args.archive + " has no " + SHEET_MEMBER, file=sys.stderr)
        return 1

    member = zin.read(SHEET_MEMBER)
    old = member[0x50:]
    if len(old) < STOCK_END:
        print("error: portrait sheet payload is 0x%X bytes, shorter than the stock 0x%X"
              % (len(old), STOCK_END), file=sys.stderr)
        return 1
    # Idempotency: always rebuild Rio's block from the stock part of the payload, so a
    # previous (e.g. 24x24) Rio block is replaced, never kept, and re-running converges.
    replaced = len(old) > STOCK_END
    payload, offs = build_sheet(bytearray(old), args.portrait)
    print("%s Rio block: sheet payload 0x%X -> 0x%X (portrait 0x%X flash 0x%X end 0x%X)"
          % ("replaced existing" if replaced else "appended", len(old), len(payload),
             offs["P"], offs["P2"], offs["end"]))

    new_member = bytearray(member[:0x50]) + payload
    # REL O header: the port's BinaryReader reads data_size in the archive's endianness
    # (buffer[0] = 0 -> little-endian).
    struct.pack_into("<I", new_member, 0x4C, len(payload))

    out = args.out or args.archive
    tmp = out + ".tmp"
    with zipfile.ZipFile(tmp, "w", zipfile.ZIP_DEFLATED) as zout:
        for info in zin.infolist():
            data = bytes(new_member) if info.filename == SHEET_MEMBER else zin.read(info.filename)
            zout.writestr(info, data)
    os.replace(tmp, out)
    print("wrote " + out)
    return 0


if __name__ == "__main__":
    sys.exit(main())
