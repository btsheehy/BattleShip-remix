#!/usr/bin/env python3
"""apply_rio_nameplate.py - append Rio's 72x16 CSS nameplate to the Remix
MNPlayersCommon sprite file (reloc_menus/MNPlayersCommon, file 0x11) inside a
BattleShip-Remix.o2r archive.

Why a separate step: Torch extracts the menus from the stock Smash Remix ROM,
which has no Rio entry; the archive is re-extracted on every build whose inputs
changed, so the nameplate has to be re-applied after extraction.

Layout (same as RIO_PORTRAIT.md, verified against the stock name sprites):
  Sprite (68 bytes)   fields per decomp/include/PR/sp.h; bitmap is a chain slot
  Bitmap (16 bytes)   width/width_img/s/t, buf is a chain slot, actualHeight
  IA8 texture         width_img * height bytes, N64 odd-row TMEM XOR4 swizzle
Pointer fields are reloc-chain slots: a u32 word
  [31:16] = next slot (word offset), [15:0] = target (word offset), 0xFFFF ends.
The appended sprite is threaded in at the end of the file's internal chain.

Usage:
    python3 tools/apply_rio_nameplate.py <archive.o2r> [nameplate.png]

The archive is rewritten in place, keeping member order. Exit 1 if the archive
has no MNPlayersCommon member.
"""
import argparse
import os
import struct
import sys
import zipfile

MEMBER = "reloc_menus/MNPlayersCommon"
W, H = 72, 16
DEFAULT_PNG = os.path.join(os.path.dirname(os.path.dirname(os.path.abspath(__file__))),
                           "assets", "rio", "nameplate_72x16.png")
# Byte offset of the appended Sprite; kRemixCssNameOffset[0x61] in port/remix/remix_css_data.h.
SPRITE_OFFSET = 0x28030
INTERN_CHAIN_START = 0x0E


def ia8_texels(png_path):
    """72x16 IA8 texels with the N64 odd-row TMEM XOR4 swizzle."""
    from PIL import Image
    im = Image.open(png_path)
    if im.mode != "LA":
        im = im.convert("RGBA")
        px = im.load()
        out = Image.new("LA", im.size)
        op = out.load()
        for y in range(im.height):
            for x in range(im.width):
                r, g, b, a = px[x, y]
                op[x, y] = ((r + g + b) // 3, a)
        im = out
    if im.size != (W, H):
        im = im.resize((W, H), Image.LANCZOS)
    # IA8 is one byte per texel: 4-bit intensity in the high nibble, 4-bit
    # alpha in the low one (an LA PNG holds two bytes per pixel).
    la = im.tobytes()
    tex = bytearray((la[i] & 0xF0) | (la[i + 1] >> 4) for i in range(0, len(la), 2))
    row = W
    for y in range(1, H, 2):                       # odd rows: swap the 4-byte halves of each 8-byte group
        for g in range(0, row, 8):
            o = y * row + g
            tex[o:o + 4], tex[o + 4:o + 8] = tex[o + 4:o + 8], tex[o:o + 4]
    return bytes(tex)


def put_sprite(out, s):
    struct.pack_into(">hh", out, s + 0x00, 0, 0)
    struct.pack_into(">hh", out, s + 0x04, W, H)
    struct.pack_into(">ff", out, s + 0x08, 1.0, 1.0)
    struct.pack_into(">hh", out, s + 0x10, 0, 0)
    struct.pack_into(">Hh", out, s + 0x14, 0x220, 0x1234)   # attr (SP_FASTCOPY|SP_TEXSHUF), zdepth
    out[s + 0x18:s + 0x1C] = b"\xFF\xFF\xFF\xFF"             # rgba
    struct.pack_into(">hh", out, s + 0x1C, 0, 0)            # startTLUT, nTLUT
    struct.pack_into(">hh", out, s + 0x24, 0, 1)            # istart, istep
    struct.pack_into(">hh", out, s + 0x28, 1, 36)           # nbitmaps, ndisplist
    struct.pack_into(">hh", out, s + 0x2C, H, H)            # bmheight, bmHreal
    out[s + 0x30] = 3                                       # G_IM_FMT_IA
    out[s + 0x31] = 1                                       # G_IM_SIZ_8b
    # bitmap (chain slot) is written by the chain threading in main()


def put_bitmap(out, b):
    struct.pack_into(">hhhh", out, b + 0, W, W, 0, 0)       # width, width_img, s, t
    # buf (chain slot) is written by the chain threading in main()
    struct.pack_into(">hh", out, b + 12, H, 0)              # actualHeight, LUToffset


def chain_end(payload, start):
    """Word offset of the last slot of the internal chain that starts at `start`."""
    slot = start
    seen = set()
    while slot != 0xFFFF:
        if slot in seen or slot * 4 + 4 > len(payload):
            raise SystemExit("error: corrupt internal chain at word 0x%X" % slot)
        seen.add(slot)
        nxt = struct.unpack_from(">I", payload, slot * 4)[0] >> 16
        if nxt == 0xFFFF:
            return slot
        slot = nxt
    raise SystemExit("error: empty internal chain")


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("archive")
    parser.add_argument("nameplate", nargs="?", default=DEFAULT_PNG)
    args = parser.parse_args()

    zin = zipfile.ZipFile(args.archive)
    if MEMBER not in zin.namelist():
        print("error: " + args.archive + " has no " + MEMBER, file=sys.stderr)
        return 1

    member = zin.read(MEMBER)
    payload = bytearray(member[0x50:])
    # The internal chain start the runtime walks. The archive's REL O header
    # keeps the offsets in N64 big-endian (0xE00 -> bytes 0E 00), but the
    # decomp's lbRelocDesc read of this member has always started at word
    # 0x0E, and that is the chain whose last slot this tool extends.
    intern = INTERN_CHAIN_START

    # Idempotency: the appended block starts at SPRITE_OFFSET and the member's
    # data_size records the extended payload.
    if len(payload) > SPRITE_OFFSET:
        print("nameplate already appended (payload 0x%X); leaving it" % len(payload))
    else:
        tex = ia8_texels(args.nameplate)
        P = SPRITE_OFFSET                  # Sprite
        BM = P + 0x44                      # Bitmap
        T = (BM + 16 + 7) & ~7              # IA8 texture, 8-byte aligned like every stock texture
        end = (T + len(tex) + 15) & ~15

        out = bytearray(end)
        out[:len(payload)] = payload
        out[T:T + len(tex)] = tex
        put_bitmap(out, BM)
        put_sprite(out, P)

        # Thread the new sprite at the end of the internal chain: the last stock
        # slot keeps its target and now points at the Sprite's bitmap field.
        # Sprite and Bitmap already hold the chain words of their pointer
        # fields, so only the two words this tool writes are set here.
        last = chain_end(payload, intern)
        last_target = struct.unpack_from(">I", out, last * 4)[0] & 0xFFFF
        struct.pack_into(">I", out, last * 4, (P + 0x34) // 4 << 16 | last_target)
        struct.pack_into(">I", out, P + 0x34, (BM + 8) // 4 << 16 | BM // 4)
        struct.pack_into(">I", out, BM + 8, 0xFFFF << 16 | T // 4)
        payload = out
        print("nameplate appended: Sprite 0x%X Bitmap 0x%X texture 0x%X, payload 0x%X -> 0x%X"
              % (P, BM, T, len(member) - 0x50, len(payload)))

    new_member = bytearray(member[:0x50]) + payload
    # REL O header: the port's BinaryReader reads data_size in the archive's endianness
    # (buffer[0] = 0 -> little-endian).
    struct.pack_into("<I", new_member, 0x4C, len(payload))

    tmp = args.archive + ".tmp"
    with zipfile.ZipFile(tmp, "w", zipfile.ZIP_DEFLATED) as zout:
        for info in zin.infolist():
            data = bytes(new_member) if info.filename == MEMBER else zin.read(info.filename)
            zout.writestr(info, data)
    zin.close()
    os.replace(tmp, args.archive)
    print("wrote " + args.archive)
    return 0


if __name__ == "__main__":
    sys.exit(main())
