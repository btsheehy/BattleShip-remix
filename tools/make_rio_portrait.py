#!/usr/bin/env python3
"""make_rio_portrait.py - render the source PNGs of Rio's CSS portrait from the portrait art.

The portrait sheet (reloc_misc/file_2565) stores every portrait as a 32x32 RGBA16 texture, so Rio's
entry needs a 32x32 source image. Two files are produced from the same crop of the portrait art:

  assets/rio/portrait_32.png  the source the tool consumes (32x32)
  assets/rio/portrait_24.png  the small preview kept for reference (24x24)

The crop is the full-width square of the art, which is the framing the 24x24 thumbnail was made from
(centre 0.5, 0.5). Rendering it at 32x32 keeps more of the face than upscaling the 24x24 thumbnail:
the thumbnail has already thrown away 5/8 of the columns before the sheet's 5551 quantisation.

Usage:
    python3 tools/make_rio_portrait.py [art.jpg] [--out-dir assets/rio]
"""
import argparse
import os
import sys

DEFAULT_ART = os.path.join(os.path.dirname(os.path.dirname(os.path.abspath(__file__))),
                           "assets", "rio", "portrait_art.jpg")
SIZES = {"portrait_32.png": 32, "portrait_24.png": 24}


def square_crop(im):
    """Full-width square centred on the art (the framing of the original 24x24 thumbnail)."""
    w, h = im.size
    side = min(w, h)
    left = (w - side) // 2
    top = (h - side) // 2
    return im.crop((left, top, left + side, top + side))


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("art", nargs="?", default=DEFAULT_ART)
    parser.add_argument("--out-dir", default=os.path.join(os.path.dirname(os.path.dirname(
        os.path.abspath(__file__))), "assets", "rio"))
    args = parser.parse_args()

    from PIL import Image
    if not os.path.exists(args.art):
        print("error: portrait art not found: " + args.art, file=sys.stderr)
        print("pass it as the first argument; it is not committed to the repository", file=sys.stderr)
        return 1

    im = square_crop(Image.open(args.art).convert("RGBA"))
    for name, size in SIZES.items():
        path = os.path.join(args.out_dir, name)
        im.resize((size, size), Image.LANCZOS).save(path)
        print("wrote %s (%dx%d)" % (path, size, size))
    return 0


if __name__ == "__main__":
    sys.exit(main())
