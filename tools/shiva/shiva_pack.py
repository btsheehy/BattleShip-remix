#!/usr/bin/env python3
"""Build the Shiva hi-res texture pack for the Fox-clone fighter.

Shiva is Fox's moveset and skeleton with the coat of the owner's brindle dog:
tan/sand base with dark brown-black brindle stripes, a white chest, neck,
muzzle and paws, and a blue collar.  This tool recolors Fox's textures into
that scheme and writes them as a hi-res pack under

    <mods>/Shiva/<prefix>#<rgba8crc>#<fmt>#<siz>_<w>x<h>.png

which the port's hi-res hook substitutes at draw time (port/hires/).  The
.o2r archive is never modified.

Input: the texture dump of port/hires' miss path (CVar
gHiResTextures.DumpMissRgba = 1), a folder of
`miss#<crc>#<fmt>#<siz>_<w>x<h>.bmp` files captured in a Fox match.

Usage:
    python3 tools/shiva/shiva_pack.py <miss_dump_dir> <out_mods_dir> [keys.txt]

`keys.txt` is an optional list of `miss#...` file names (as written by the
dump) restricting the recolor to those textures, for example the Fox-only
set computed by diffing a Fox match dump against dumps of other fighters.

Without arguments it prints the palette it paints with.
"""
import os
import sys

from PIL import Image

# Coat colors, read off the reference photo of Shiva.
COAT_LIGHT = (198, 164, 116)   # sand highlight
COAT_MID = (166, 126, 82)      # tan base
COAT_DARK = (74, 54, 38)       # brindle stripe
WHITE = (238, 236, 230)        # chest, muzzle, paws
COLLAR = (32, 92, 168)         # blue collar
NOSE = (30, 26, 24)

# White markings painted over the body sheet, in normalized UV space
# (x0, y0, x1, y1, kind): the chest/front runs down the middle, the muzzle is
# a band across the top, the paws sit at the bottom corners.
WHITE_REGIONS = (
    (0.36, 0.0, 0.64, 0.45, "chest"),
    (0.30, 0.0, 0.70, 0.18, "muzzle"),
    (0.0, 0.80, 0.25, 1.0, "paw"),
    (0.75, 0.80, 1.0, 1.0, "paw"),
)


def brindle_map(light: float, stripe: float) -> tuple:
    """Map a 0..1 luminance to a brindle coat color.

    `stripe` (0..1) decides how much of the dark stripe color is mixed in;
    it comes from a deterministic stripe function so the pattern is stable
    between runs.
    """
    if light < 0.18:
        return COAT_DARK
    a = COAT_MID
    b = COAT_LIGHT if light > 0.6 else COAT_MID
    t = min(1.0, light)
    r = a[0] + (b[0] - a[0]) * t
    g = a[1] + (b[1] - a[1]) * t
    bl = a[2] + (b[2] - a[2]) * t
    s = stripe * 0.55
    r = r * (1 - s) + COAT_DARK[0] * s
    g = g * (1 - s) + COAT_DARK[1] * s
    bl = bl * (1 - s) + COAT_DARK[2] * s
    return (int(r), int(g), int(bl))


def stripe_at(x: int, y: int) -> float:
    """Brindle stripes: irregular diagonal bands, denser on the flanks."""
    band = (x * 3 + y * 7 + (x * y) % 11) % 17
    return 1.0 if band < 4 else (0.45 if band < 7 else 0.0)


def region_at(x: int, y: int, w: int, h: int):
    """The white marking covering this texel, or None."""
    u, v = (x + 0.5) / w, (y + 0.5) / h
    for x0, y0, x1, y1, kind in WHITE_REGIONS:
        if x0 <= u < x1 and y0 <= v < y1:
            return kind
    return None


def recolor(img: Image.Image, body: bool = False) -> Image.Image:
    """Recolor one Fox texture into Shiva's coat.

    `body` marks the large body sheet, the only texture that gets the white
    markings and the collar band; everything else is plain brindle.
    """
    img = img.convert("RGBA")
    px = img.load()
    w, h = img.size
    for y in range(h):
        for x in range(w):
            r, g, b, a = px[x, y]
            if a == 0:
                continue
            light = (r + g + b) / (3 * 255.0)
            part = region_at(x, y, w, h) if body else None
            if part is not None:
                c = tuple(int(WHITE[i] * (0.70 + 0.30 * light)) for i in range(3))
            elif body and 0.45 <= (y + 0.5) / h < 0.52:
                # collar band across the neck
                c = COLLAR
            else:
                c = brindle_map(light, stripe_at(x, y))
            px[x, y] = (c[0], c[1], c[2], a)
    return img


def parse_key(name: str):
    """`miss#<crc>#<fmt>#<siz>_<w>x<h>.bmp` -> (crc, fmt, siz, w, h) or None."""
    stem = os.path.splitext(name)[0]
    if not stem.startswith("miss#"):
        return None
    body, _, size = stem.partition("_")
    parts = body.split("#")
    if len(parts) != 4 or "x" not in size:
        return None
    w, h = size.split("x")
    try:
        return (parts[1], int(parts[2]), int(parts[3]), int(w), int(h))
    except ValueError:
        return None


def main(argv) -> int:
    if len(argv) < 3:
        print(__doc__)
        print("coat:  light %s  mid %s  dark %s" % (COAT_LIGHT, COAT_MID, COAT_DARK))
        print("white: %s   collar: %s" % (WHITE, COLLAR))
        return 0
    src, out = argv[1], argv[2]
    keep = set()
    if len(argv) > 3:
        with open(argv[3]) as fh:
            keep = {line.split("#")[1] for line in (l.strip() for l in fh)
                    if line.startswith("miss#")}
    os.makedirs(out, exist_ok=True)
    written = 0
    for name in sorted(os.listdir(src)):
        key = parse_key(name)
        if key is None:
            continue
        crc, fmt, siz, w, h = key
        if keep and crc not in keep:
            continue
        img = Image.open(os.path.join(src, name))
        # The largest texture is the body sheet: it gets the white markings
        # and the collar; every other one is plain brindle.
        body = (w * h) >= 64 * 32
        recolored = recolor(img, body=body)
        dst = os.path.join(out, "shiva#%s#%d#%d_%dx%d.png" % (crc, fmt, siz, w, h))
        recolored.save(dst)
        written += 1
    print("wrote %d textures to %s" % (written, out))
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
