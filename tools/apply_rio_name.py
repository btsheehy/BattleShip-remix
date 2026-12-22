#!/usr/bin/env python3
"""apply_rio_name.py - append Rio's 1P title-card name sprite to the Remix name
file (reloc_misc_named/CharacterNames, file 0x0C) inside a BattleShip-Remix.o2r
archive.

Why a separate step: the 1P title card reads a fighter's name from
SinglePlayer.asm's name_texture_table, one row per Remix id 0x00..0x60, and
the stock Remix ROM has no row for Rio (0x61). Torch extracts the file from
that ROM, so the sprite has to be re-appended after every extraction.

Source: the +EXTRA Smash Remix build's scripts/000C.bin, the same file with Rio
in it. The port's file is that build's file up to the end of the stock chain
(0xD8D4), so every stock offset means the same thing in both. The Rio name is
a contiguous block there: the IA8 texture at 0x10CA8, the Bitmap at 0x10DC8 and
the Sprite at 0x10DD8. The block is copied whole because a sprite's
Bitmap.buf and a Bitmap's buf are word offsets inside the file; the two words
and the chain slot are re-based to their new positions here.

The Sprite is appended at RIO_SPRITE_OFFSET, the value of
kRemixIntroNameOffset[0x61] in port/remix/remix_css_data.h, with the Bitmap and
the texture after it, and the last slot of the file's internal chain is
threaded to it like the stock entries.

Usage:
    python3 tools/apply_rio_name.py <archive.o2r> [000C.bin]

The archive is rewritten in place, keeping member order. Exit 1 if the archive
has no CharacterNames member.
"""
import argparse
import os
import struct
import sys
import zipfile

MEMBER = "reloc_misc_named/CharacterNames"
DEFAULT_SOURCE = "/srv/apps/smashremix-rio/scripts/000C.bin"
MEMBER_HEADER = 0x50
# Word offset of the internal chain the runtime walks (REL O header reloc_intern_offset 0x4C).
INTERN_CHAIN_START = 0x4C
# Byte offset of the Rio Sprite in the source file's payload.
SOURCE_RIO_SPRITE = 0x10DD8
# Byte offset of the appended Sprite in the port's member payload, right after
# the stock payload; kRemixIntroNameOffset[0x61] in remix_css_data.h.
RIO_SPRITE_OFFSET = 0xD8E0
# Bitmap right after the Sprite, the texture 8-byte aligned after the Bitmap.
RIO_BITMAP_OFFSET = RIO_SPRITE_OFFSET + 0x44
RIO_TEXTURE_OFFSET = (RIO_BITMAP_OFFSET + 16 + 7) & ~7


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


def read_name(source, sprite_off):
    """Sprite, Bitmap and texture of one name in a payload."""
    sprite = source[sprite_off:sprite_off + 0x44]
    bitmap_off = (struct.unpack_from(">I", sprite, 0x34)[0] & 0xFFFF) * 4
    bitmap = source[bitmap_off:bitmap_off + 16]
    tex_off = (struct.unpack_from(">I", bitmap, 8)[0] & 0xFFFF) * 4
    width, height = struct.unpack_from(">hh", sprite, 4)
    return sprite, bitmap, source[tex_off:tex_off + width * height]


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("archive")
    parser.add_argument("source", nargs="?", default=DEFAULT_SOURCE)
    args = parser.parse_args()

    zin = zipfile.ZipFile(args.archive)
    if MEMBER not in zin.namelist():
        print("error: " + args.archive + " has no " + MEMBER, file=sys.stderr)
        return 1

    member = zin.read(MEMBER)
    payload = bytearray(member[MEMBER_HEADER:])

    if len(payload) > RIO_SPRITE_OFFSET:
        print("Rio name already appended (payload 0x%X); leaving it" % len(payload))
    else:
        source = open(args.source, "rb").read()
        sprite_bytes, bitmap_bytes, tex_bytes = read_name(source, SOURCE_RIO_SPRITE)
        sprite = RIO_SPRITE_OFFSET
        bitmap = RIO_BITMAP_OFFSET
        tex = RIO_TEXTURE_OFFSET

        out = bytearray(tex + len(tex_bytes))
        out[:len(payload)] = payload
        out[sprite:sprite + len(sprite_bytes)] = sprite_bytes
        out[bitmap:bitmap + len(bitmap_bytes)] = bitmap_bytes
        out[tex:tex + len(tex_bytes)] = tex_bytes

        # Thread the new sprite at the end of the internal chain, as the stock
        # entries are: the last slot keeps its target and now points at the
        # Sprite's bitmap field. The Sprite's and Bitmap's own chain words are
        # re-based to the block's new offsets.
        last = chain_end(payload, INTERN_CHAIN_START)
        last_target = struct.unpack_from(">I", out, last * 4)[0] & 0xFFFF
        struct.pack_into(">I", out, last * 4, (sprite + 0x34) // 4 << 16 | last_target)
        struct.pack_into(">I", out, sprite + 0x34, ((bitmap + 8) // 4) << 16 | bitmap // 4)
        struct.pack_into(">I", out, bitmap + 8, 0xFFFF << 16 | tex // 4)
        payload = out
        print("Rio name appended: Sprite 0x%X Bitmap 0x%X texture 0x%X, payload 0x%X -> 0x%X"
              % (sprite, bitmap, tex, len(member) - MEMBER_HEADER, len(payload)))

    new_member = bytearray(member[:MEMBER_HEADER]) + payload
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
