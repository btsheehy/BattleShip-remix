#!/usr/bin/env python3
"""Build the Rio hi-res texture pack for the port's port/hires/ system.

Rio's fighter textures are already the authored ones (the runtime RGBA8 of the
Rio-only match matches rio-model/textures/*.png to within one 5-bit step), but
they are tiny (8x8..64x32, CI4 with 16-colour palettes), so at 640x480 and up
they read as dark navy with blue speckles.  This tool takes the RGBA8 texture
dump the port's hi-res miss path writes (CVar gHiResTextures.DumpMissRgba = 1,
files named `miss#<crc>#<fmt>#<siz>_<w>x<h>.bmp`) and writes each one into a
pack under

    <mods>/Rio/<name>#<rgba8crc>#<fmt>#<siz>_<w>x<h>.png

upscaled with a palette-preserving nearest filter (hard texel edges, the N64
look), which is the exact key grammar port/hires/HiResPack.cpp parses.

Input selection: pass a Rio-only match dump (vs.sh 97,97) and, optionally,
dumps of other fighters; a texture whose key also appears in another
fighter's dump is shared (stage, HUD, effects) and is skipped, so the pack only
holds Rio's own textures.

Usage:
    python3 tools/rio/rio_pack.py <rio_dump_dir> <out_mods_dir> [--scale N]
                                  [--exclude <other_dump_dir> ...]
"""
import argparse
import os
import sys

from PIL import Image


def parse_key(name):
    """`miss#<crc>#<fmt>#<siz>_<w>x<h>.bmp` -> (crc, fmt, siz, w, h) or None."""
    stem = os.path.splitext(os.path.basename(name))[0]
    if not stem.startswith("miss#"):
        return None
    body, _, size = stem.partition("_")
    parts = body.split("#")
    if len(parts) != 4 or "x" not in size:
        return None
    try:
        w, h = (int(v) for v in size.split("x"))
        return (parts[1].upper(), int(parts[2]), int(parts[3]), w, h)
    except ValueError:
        return None


def dump_keys(directory):
    keys = set()
    for name in os.listdir(directory):
        key = parse_key(name)
        if key is not None:
            keys.add((key[0], key[1], key[2]))
    return keys


def main(argv):
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("rio_dump", help="miss-dump folder of a Rio-only match")
    ap.add_argument("out_mods", help="pack folder to write, e.g. build/mods/Rio")
    ap.add_argument("--scale", type=int, default=4, help="integer upscale factor (default 4)")
    ap.add_argument("--exclude", action="append", default=[],
                    help="another fighter's dump folder; shared keys are skipped (repeatable)")
    args = ap.parse_args(argv[1:])
    if args.scale < 1:
        ap.error("--scale must be >= 1")

    shared = set()
    for directory in args.exclude:
        shared |= dump_keys(directory)

    os.makedirs(args.out_mods, exist_ok=True)
    written = skipped = 0
    for name in sorted(os.listdir(args.rio_dump)):
        if not name.lower().endswith(".bmp"):
            continue  # the dump also writes the raw .rgba next to each .bmp
        key = parse_key(name)
        if key is None:
            continue
        crc, fmt, siz, w, h = key
        if (crc, fmt, siz) in shared:
            skipped += 1
            continue
        src = Image.open(os.path.join(args.rio_dump, name)).convert("RGBA")
        if src.size != (w, h):
            src = src.resize((w, h), Image.NEAREST)
        # NEAREST keeps the authored palette and its hard texel boundaries: an
        # upscaled pack texture is drawn at the same UVs, so smoothing would
        # only blur the N64 look.
        out = src.resize((w * args.scale, h * args.scale), Image.NEAREST)
        dst = os.path.join(args.out_mods, "rio#%s#%d#%d_%dx%d.png" % (crc, fmt, siz, w, h))
        out.save(dst)
        written += 1
    print("wrote %d textures to %s (%d shared keys skipped)" % (written, args.out_mods, skipped))
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
