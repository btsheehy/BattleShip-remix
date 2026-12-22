#!/usr/bin/env python3
"""Paint Rio's fighter textures at high resolution and build the hi-res pack.

`rio_pack.py` upscales the native sheets with NEAREST; this tool instead
repaints them with new, procedural artwork (smooth shading, cloth, trim,
brushed metal, warm skin) at 8x-16x the native size, keeping the exact alpha
silhouette of each sheet.  The port's port/hires/ hook substitutes a pack PNG
for any decoded texture whose RGBA8 CRC32, format and size match the file
name, so a repaint needs no change to the .o2r.

Input is the miss dump of a Rio-only VS match (CVar
gHiResTextures.DumpMissRgba = 1, files `miss#<crc>#<fmt>#<siz>_<w>x<h>.bmp`),
minus every key that also shows up in another fighter's dump (stage, HUD,
effects).  Every output PNG is named

    rio#<rgba8crc>#<fmt>#<siz>_<w>x<h>.png

which is the exact key grammar port/hires/HiResPack.cpp parses.

The artwork is painted for the model, from the native sheet itself: the cyan
cloth motif is identified by palette BEFORE the bicubic upscale and replaced
with the cloth colour, panel seams follow the actual colour-panel boundaries
of the native sheet, helmet rims and face edges follow the native silhouette,
and every region gets a midtone instead of a generic band.  Detail is sized
in native texels (one native texel is about one screen pixel at match scale),
so nothing smaller than a texel is drawn.

The artwork is deterministic: all randomness comes from a hash of the
texture's own pixels, so re-running on the same dump produces byte-identical
PNGs.

Usage:
    python3 tools/rio/rio_art.py --dump hires_miss_dump/rio \\
        --exclude hires_miss_dump/link --out build/mods/Rio
    python3 tools/rio/rio_art.py ... --table          # print what each sheet is
    python3 tools/rio/rio_art.py ... --copy-to DIR   # also copy the pack there
"""
import argparse
import math
import os
import shutil
import sys

from PIL import Image

# ── key grammar ─────────────────────────────────────────────────────────────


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


def load_dump(directory):
    """key (crc, fmt, siz) -> (w, h, RGBA image, file stem)."""
    out = {}
    for name in sorted(os.listdir(directory)):
        if not name.lower().endswith(".bmp"):
            continue
        key = parse_key(name)
        if key is None:
            continue
        crc, fmt, siz, w, h = key
        im = Image.open(os.path.join(directory, name)).convert("RGBA")
        if im.size != (w, h):
            im = im.resize((w, h), Image.NEAREST)
        out[(crc, fmt, siz)] = (w, h, im, os.path.splitext(name)[0])
    return out


def pixels(im):
    """Flat RGBA list of an image (one entry per texel, row major)."""
    return list(im.getdata())


# ── palette helpers ────────────────────────────────────────────────────────


def opaque_colours(im):
    """[(count, (r, g, b))] for texels with alpha > 0, most common first."""
    counts = {}
    for r, g, b, a in pixels(im):
        if a == 0:
            continue
        counts[(r, g, b)] = counts.get((r, g, b), 0) + 1
    return sorted(((n, c) for c, n in counts.items()), reverse=True)


def lum(c):
    return 0.299 * c[0] + 0.587 * c[1] + 0.114 * c[2]


def sat(c):
    return max(c) - min(c)


def soft_knee(v, knee=200.0, top=242.0):
    """Compress values above `knee` towards `top` (no hard clipping)."""
    if v <= knee:
        return v
    return knee + (top - knee) * (1.0 - math.exp(-(v - knee) / (top - knee)))


def mix(a, b, t):
    return tuple(a[i] + (b[i] - a[i]) * t for i in range(3))


def clamp(v, lo=0.0, hi=255.0):
    return lo if v < lo else hi if v > hi else v


def shade(c, f):
    return tuple(clamp(c[i] * f) for i in range(3))


def colour_family(c):
    """Coarse material family of one native colour, for panels and regions."""
    r, g, b = c
    v = lum(c)
    if b > 110 and b > r + 40 and g > 40:
        return "accent"          # the bright cyan cloth motif
    if v < 26:
        return "dark"
    if max(c) - min(c) < 40 and v > 130:
        return "metal"           # white / grey
    if r > 140 and g > 100 and b < g:
        return "skin"
    if r > 50 and r > b + 15:
        return "leather"
    if b >= r:
        return "navy"
    return "warm"


# ── deterministic RNG / noise ──────────────────────────────────────────────


class Rng:
    """xorshift32, seeded from the sheet's own pixels: same sheet -> same art."""

    def __init__(self, seed):
        self.s = seed & 0xFFFFFFFF or 0x1234567

    def next(self):
        s = self.s
        s ^= (s << 13) & 0xFFFFFFFF
        s ^= s >> 17
        s ^= (s << 5) & 0xFFFFFFFF
        self.s = s & 0xFFFFFFFF
        return self.s

    def uniform(self, lo=0.0, hi=1.0):
        return lo + (hi - lo) * (self.next() / 0xFFFFFFFF)


def value_noise(w, h, cell, seed):
    """Smooth 2D value noise in [0, 1], bilinear over a `cell`-sized lattice."""
    rng = Rng(seed)
    gw, gh = w // cell + 2, h // cell + 2
    grid = [[rng.uniform() for _ in range(gw)] for _ in range(gh)]
    out = [0.0] * (w * h)
    for y in range(h):
        gy, fy = divmod(y, cell)
        fy = fy / cell
        fy = fy * fy * (3 - 2 * fy)
        for x in range(w):
            gx, fx = divmod(x, cell)
            fx = fx / cell
            fx = fx * fx * (3 - 2 * fx)
            a = grid[gy][gx]
            b = grid[gy][gx + 1]
            c = grid[gy + 1][gx]
            d = grid[gy + 1][gx + 1]
            top = a + (b - a) * fx
            bot = c + (d - c) * fx
            out[y * w + x] = top + (bot - top) * fy
    return out


def blur(field, w, h, passes=2):
    """Separable 3-tap box blur: turns 1-px noise into soft shading."""
    cur = field
    for _ in range(passes):
        tmp = [0.0] * (w * h)
        for y in range(h):
            row = y * w
            for x in range(w):
                a = cur[row + max(0, x - 1)]
                b = cur[row + x]
                c = cur[row + min(w - 1, x + 1)]
                tmp[row + x] = (a + 2 * b + c) * 0.25
        cur = tmp
        tmp = [0.0] * (w * h)
        for y in range(h):
            for x in range(w):
                a = cur[max(0, y - 1) * w + x]
                b = cur[y * w + x]
                c = cur[min(h - 1, y + 1) * w + x]
                tmp[y * w + x] = (a + 2 * b + c) * 0.25
        cur = tmp
    return cur


# ── roles ─────────────────────────────────────────────────────────────────

# A sheet's role decides which artwork it gets.  Most are classified from the
# palette (see classify); these CRCs are pinned because their palette alone is
# ambiguous, or because the sheet has a verified job on the model.
OVERRIDES = {
    "2ACCD5C9": "hud",       # stock icon (HUD), 8x10: left native, see the doc
    # head: the helmet shell, the face opening and the mixed gear sheets
    "0F17B370": "helmet",    # hat / helmet (hi_j18), 16x32, tan brim + grey shell
    "5E71CA90": "face",      # face / head shell (hi_j19/j20), 16x16, dark visor
    "63B118B6": "gear",      # belt / strap (hi_j07/j18), 16x16, navy + steel + tan
    "C873C7D9": "emblem",    # shield emblem (hi_j19), 32x32, tan ground + dark ring
    # cloth: tunic and trousers get different navy midtones, sleeves/trim their own
    "85305EE0": "tunic",     # torso / tunic (hi_j01)
    "A72F3CDE": "wrap",      # forearm cuff L (hi_j02): the pale wrist wrap
    "96BB61BF": "tunic",     # gauntlet (hi_j04/j09/j10)
    "4766F403": "sleeve",    # sleeve (hi_j23/j28)
    "8B3CC79D": "sleeve",    # sleeve (hi_j23/j28)
    "70D8864B": "trim",      # trim (hi_j01/j02)
    "F66757D6": "legs",      # upper leg L (hi_j22)
    "82647B3C": "legs",      # upper leg R (hi_j27)
    "9DA238B8": "legs",      # lower leg (hi_j23)
    # leather: the boots get a broad cuff band, the rest plain grain
    "86D35D71": "boot",      # boot / grip (hi_j06/j11)
    "FCC3572E": "leather",   # dark leather (hi_j19)
}

# role -> painter family
FAMILY = {
    "tunic": "fabric", "legs": "fabric", "sleeve": "fabric", "trim": "fabric",
    "wrap": "fabric", "boot": "leather",
    "helmet": "head", "face": "head", "gear": "head", "emblem": "head",
}


def classify(im):
    """Guess a sheet's material family from its opaque palette."""
    cols = opaque_colours(im)
    if not cols:
        return "empty"
    total = sum(n for n, _ in cols)
    mean = [0.0, 0.0, 0.0]
    for n, c in cols:
        for i in range(3):
            mean[i] += c[i] * n
    mean = tuple(v / total for v in mean)
    top = cols[0][1]
    s = sat(top)
    if s < 28 and lum(mean) > 90:
        return "metal"       # silver / white / grey
    darkest = min(lum(c) for _, c in cols)
    if max(im.size) >= 4 * min(im.size) and darkest > 20 and mean[2] > mean[0]:
        return "blade"       # long thin sheet with no near-black base: the blade
    if mean[2] > mean[0] + 12:
        return "fabric"      # navy / blue
    if mean[0] > mean[2] + 25 and mean[1] > mean[2]:
        return "skin" if lum(mean) > 110 else "leather"
    if lum(mean) > 150:
        return "metal"
    return "mixed"


def family(role):
    return FAMILY.get(role, role)


def describe(role):
    return {
        "fabric": "navy fabric (tunic / sleeves / leggings)",
        "tunic": "navy tunic cloth (torso / cuffs / gauntlets)",
        "wrap": "pale wrist wrap / glove cuff",
        "boot": "brown boot leather (cuff band)",
        "legs": "navy trouser cloth (upper / lower legs)",
        "sleeve": "navy sleeve cloth",
        "trim": "navy trim cloth",
        "helmet": "helmet shell: tan brim, grey dome, rim, dark faceguard",
        "face": "face shell: rim, cheek midtone, dark faceguard",
        "gear": "mixed gear: navy strap, steel buckle, tan leather",
        "emblem": "shield emblem: tan ground, dark ring, bright core",
        "metal": "silver metal (helmet / shield rim)",
        "blade": "blue sword blade",
        "skin": "skin (face / hands)",
        "leather": "brown leather (boots / straps)",
        "mixed": "mixed sheet (face detail / trim)",
        "hud": "HUD stock icon (not fighter art)",
        "empty": "fully transparent",
    }[role]


# ── native sheet analysis ─────────────────────────────────────────────────


def accent_colours(im):
    """Native palette entries that make up the bright cloth motif."""
    out = []
    for _, c in opaque_colours(im):
        if colour_family(c) == "accent":
            out.append(c)
    return out


def motif_sites(im):
    """[(cx, cy, texels)] cluster centres of the cloth motif, plus its colour.

    The native motif is a few 3x3 cyan blocks on a regular lattice; this finds
    them before the upscale so the painter can decide which ones survive.
    """
    accents = accent_colours(im)
    if not accents:
        return [], (96, 176, 255)
    aset = set(accents)
    w, h = im.size
    px = pixels(im)
    hit = [px[i][3] > 0 and (px[i][0], px[i][1], px[i][2]) in aset for i in range(w * h)]
    seen = [False] * (w * h)
    sites = []
    for i in range(w * h):
        if not hit[i] or seen[i]:
            continue
        stack = [i]
        seen[i] = True
        cells = []
        while stack:
            j = stack.pop()
            cells.append(j)
            x, y = j % w, j // w
            for dx, dy in ((1, 0), (-1, 0), (0, 1), (0, -1)):
                nx, ny = x + dx, y + dy
                if 0 <= nx < w and 0 <= ny < h:
                    k = ny * w + nx
                    if hit[k] and not seen[k]:
                        seen[k] = True
                        stack.append(k)
        cx = sum(c % w for c in cells) / len(cells) + 0.5
        cy = sum(c // w for c in cells) / len(cells) + 0.5
        sites.append((cx, cy, len(cells)))
    sites.sort(key=lambda t: (round(t[1], 3), round(t[0], 3)))
    return sites, max(accents, key=lum)


def clean_motif(im):
    """Replace the motif's cyan texels with the cloth colour, keeping alpha.

    The motif blocks survive a bicubic upscale as bright blobs, which read as
    a grid of LEDs in game; the painter re-adds them deliberately afterwards.
    """
    accents = set(accent_colours(im))
    if not accents:
        return im
    rest = [c for _, c in opaque_colours(im) if c not in accents]
    fill = rest[0] if rest else (8, 16, 32)
    out = []
    for r, g, b, a in pixels(im):
        if a > 0 and (r, g, b) in accents:
            out.append((fill[0], fill[1], fill[2], a))
        else:
            out.append((r, g, b, a))
    oim = Image.new("RGBA", im.size)
    oim.putdata(out)
    return oim


def edge_distance(mask, w, h):
    """Distance in texels from each opaque texel to the nearest cutout edge."""
    INF = 1 << 20
    dist = [INF] * (w * h)
    queue = []
    for y in range(h):
        for x in range(w):
            i = y * w + x
            if not mask[i]:
                continue
            if (x == 0 or x == w - 1 or y == 0 or y == h - 1 or
                    not mask[i - 1] or not mask[i + 1] or
                    not mask[i - w] or not mask[i + w]):
                dist[i] = 0
                queue.append(i)
    head = 0
    while head < len(queue):
        i = queue[head]
        head += 1
        x, y = i % w, i // w
        for dx, dy in ((1, 0), (-1, 0), (0, 1), (0, -1)):
            nx, ny = x + dx, y + dy
            if 0 <= nx < w and 0 <= ny < h:
                j = ny * w + nx
                if mask[j] and dist[j] > dist[i] + 1:
                    dist[j] = dist[i] + 1
                    queue.append(j)
    return [0 if not mask[i] else dist[i] for i in range(w * h)]


def region_map(im, min_area=0.03, band=64):
    """Connected same-colour regions of a native sheet, small ones merged.

    Returns (labels, area): labels[i] is a region id (-1 transparent) and area
    maps a region id to its texel count (0 once it has been merged away).
    Regions smaller than `min_area` of the sheet are merged, smallest first,
    into the neighbour they share the longest boundary with, so a seam is
    drawn only where the art has a real panel, not around every speck.
    """
    w, h = im.size
    px = pixels(im)
    # Quantise to (material family, luminance band) first: the native palettes
    # differ by a few levels inside one panel, and exact colours would split
    # every panel into specks.
    keys = [None if a == 0 else (colour_family((r, g, b)), int(lum((r, g, b)) // band))
            for r, g, b, a in px]
    labels = [-1] * (w * h)
    n = 0
    for i in range(w * h):
        if keys[i] is None or labels[i] != -1:
            continue
        k = keys[i]
        stack = [i]
        labels[i] = n
        while stack:
            j = stack.pop()
            x, y = j % w, j // w
            for dx, dy in ((1, 0), (-1, 0), (0, 1), (0, -1)):
                nx, ny = x + dx, y + dy
                if 0 <= nx < w and 0 <= ny < h:
                    q = ny * w + nx
                    if labels[q] == -1 and keys[q] == k:
                        labels[q] = n
                        stack.append(q)
        n += 1
    area = [0] * n
    for lab in labels:
        if lab >= 0:
            area[lab] += 1
    floor = max(3, int(min_area * w * h))
    while True:
        small = [l for l in set(labels) if l >= 0 and area[l] < floor]
        if not small:
            break
        s = min(small, key=lambda l: area[l])
        contacts = {}
        for i in range(w * h):
            if labels[i] != s:
                continue
            x, y = i % w, i // w
            for dx, dy in ((1, 0), (-1, 0), (0, 1), (0, -1)):
                nx, ny = x + dx, y + dy
                if 0 <= nx < w and 0 <= ny < h:
                    t = labels[ny * w + nx]
                    if t >= 0 and t != s:
                        contacts[t] = contacts.get(t, 0) + 1
        if not contacts:
            break
        t = max(contacts, key=contacts.get)
        for i in range(w * h):
            if labels[i] == s:
                labels[i] = t
        area[t] += area[s]
        area[s] = 0
    return labels, area


def panel_edges(labels, w, h):
    """[(x + 0.5, y + 0.5, 'v' | 'h')] where two different panels meet."""
    edges = []
    for y in range(h):
        for x in range(w):
            i = y * w + x
            if labels[i] < 0:
                continue
            if x + 1 < w and labels[i + 1] not in (-1, labels[i]):
                edges.append((x + 0.5, y + 0.5, "v"))
            if y + 1 < h and labels[i + w] not in (-1, labels[i]):
                edges.append((x + 0.5, y + 0.5, "h"))
    return edges


def region_inner(labels, w, h):
    """Per-texel distance (native texels) to the boundary of its own region."""
    INF = 1 << 20
    dist = [INF] * (w * h)
    queue = []
    for y in range(h):
        for x in range(w):
            i = y * w + x
            if labels[i] < 0:
                continue
            x0, x1 = x == 0, x == w - 1
            y0, y1 = y == 0, y == h - 1
            if (x0 or x1 or y0 or y1 or
                    (x0 or labels[i - 1] != labels[i]) or
                    (x1 or labels[i + 1] != labels[i]) or
                    (y0 or labels[i - w] != labels[i]) or
                    (y1 or labels[i + w] != labels[i])):
                dist[i] = 0
                queue.append(i)
    head = 0
    while head < len(queue):
        i = queue[head]
        head += 1
        x, y = i % w, i // w
        for dx, dy in ((1, 0), (-1, 0), (0, 1), (0, -1)):
            nx, ny = x + dx, y + dy
            if 0 <= nx < w and 0 <= ny < h:
                j = ny * w + nx
                if labels[j] >= 0 and dist[j] > dist[i] + 1:
                    dist[j] = dist[i] + 1
                    queue.append(j)
    return [0 if labels[i] < 0 else dist[i] for i in range(w * h)]


class Sheet:
    """One native sheet plus its destination canvas, for the painters."""

    def __init__(self, px, w, h, mask, scale, native, rng):
        self.px = px
        self.w = w
        self.h = h
        self.mask = mask
        self.scale = scale
        self.native = native
        self.nw, self.nh = native.size
        self.rng = rng
        self._nat = pixels(native)

    def native_at(self, x, y):
        nx = min(self.nw - 1, x // self.scale)
        ny = min(self.nh - 1, y // self.scale)
        return self._nat[ny * self.nw + nx]

    def native_index(self, x, y):
        return min(self.nw - 1, x // self.scale), min(self.nh - 1, y // self.scale)


# ── painting ──────────────────────────────────────────────────────────────


def inpaint_transparent(im):
    """Fill transparent texels with the nearest opaque colour.

    The dump writes (0,0,0,0) where the palette index is transparent; a plain
    bicubic resize would bleed that black into the edges of the art.  Fill
    first, resize, and re-apply the nearest-upscaled alpha mask afterwards.
    """
    w, h = im.size
    px = pixels(im)
    known = [px[i][3] > 0 for i in range(w * h)]
    if not any(known):
        return im
    if all(known):
        return im
    out = [tuple(p[:3]) + (255,) for p in px]
    frontier = [i for i in range(w * h) if known[i]]
    while frontier:
        nxt = []
        for i in frontier:
            x, y = i % w, i // w
            for dx, dy in ((1, 0), (-1, 0), (0, 1), (0, -1)):
                nx, ny = x + dx, y + dy
                if 0 <= nx < w and 0 <= ny < h:
                    j = ny * w + nx
                    if not known[j]:
                        known[j] = True
                        out[j] = out[i]
                        nxt.append(j)
        frontier = nxt
    filled = Image.new("RGBA", (w, h))
    filled.putdata(out)
    return filled


def dest_size(w, h):
    """8x-16x, at least 128 px on the short side, at most 512 on the long one."""
    s = max(8, math.ceil(128 / max(w, h)))
    while max(w * s, h * s) > 512 and s > 1:
        s -= 1
    return w * s, h * s, s


def draw_star(px, w, h, cx, cy, r, colour, mask, core=(255, 255, 255), strength=1.0):
    """Add a four-point star with a bright core, clipped to the alpha mask."""
    rr = max(1.0, r)
    for dy in range(-int(rr), int(rr) + 1):
        for dx in range(-int(rr), int(rr) + 1):
            x, y = cx + dx, cy + dy
            if not (0 <= x < w and 0 <= y < h):
                continue
            if not mask[y * w + x]:
                continue
            d = (abs(dx) + abs(dy)) / rr
            if d >= 1.0:
                continue
            t = (1.0 - d) ** 1.7 * strength
            target = core if (abs(dx) <= 1 and abs(dy) <= 1) else colour
            i = y * w + x
            px[i] = tuple(px[i][k] + (target[k] - px[i][k]) * min(1.0, t * 1.3) for k in range(3))
    halo = max(1.5, rr * 1.8)
    for dy in range(-int(halo), int(halo) + 1):
        for dx in range(-int(halo), int(halo) + 1):
            x, y = cx + dx, cy + dy
            if not (0 <= x < w and 0 <= y < h) or not mask[y * w + x]:
                continue
            d = math.hypot(dx, dy) / halo
            if d >= 1.0:
                continue
            i = y * w + x
            t = (1.0 - d) ** 2 * 0.35 * strength
            px[i] = tuple(px[i][k] + (colour[k] - px[i][k]) * t for k in range(3))


# the one broad navy midtone; tunic and trousers are its two ends
NAVY_MID = (38, 50, 80)
NAVY_TONE = {
    "tunic": 1.24,     # lighter, warmer: the tunic
    "wrap": 1.00,      # the pale wrist wrap / glove cuff
    "sleeve": 1.00,
    "trim": 0.86,
    "legs": 0.62,      # darker, cooler: the trousers
}
WRAP_MID = (86, 100, 128)   # the pale wrist wrap: light navy, not white
WRAP_PALE = (150, 162, 184)   # the wrist wrap itself: light, still cool


def panel_field(native, min_area=0.02, band=48):
    """Per native texel, a broad value factor read from the sheet's regions.

    On a cloth sheet the largest region is the lit outer face of the panel, the
    next ones sit back and the rest are seams or shadow.  One value per rank
    (nothing finer) separates the garment groups at match distance without
    bringing back the speckle the motif used to draw.
    """
    labels, area = region_map(native, min_area=min_area, band=band)
    regs = sorted((l for l in set(labels) if l >= 0), key=lambda l: area[l], reverse=True)
    if len(regs) < 2:
        # a flat sheet (the cloth sheets are one navy rectangle): no panel split
        # to read, so the broad value comes from the tone and the row shading
        return [1.0] * len(labels)
    rank = {l: i for i, l in enumerate(regs)}
    out = []
    for l in labels:
        if l < 0:
            out.append(1.0)
        else:
            r = rank[l]
            out.append(1.10 if r == 0 else 1.02 if r == 1 else 0.90)
    return out


def draw_seams(sh, edges, dark=0.66, light=1.16):
    """Draw native panel boundaries as a dark line with a light bevel beside it."""
    w, h, mask, s = sh.w, sh.h, sh.mask, sh.scale
    px = sh.px
    for ex, ey, ori in edges:
        cx, cy = int(ex * s), int(ey * s)
        if ori == "v":
            for y in range(max(0, cy - s // 2), min(h, cy + s // 2 + 1)):
                for dx, f in ((-1, dark), (0, dark), (2, light)):
                    x = cx + dx
                    if 0 <= x < w and mask[y * w + x]:
                        i = y * w + x
                        px[i] = shade(px[i], f)
        else:
            for x in range(max(0, cx - s // 2), min(w, cx + s // 2 + 1)):
                for dy, f in ((-1, dark), (0, dark), (2, light)):
                    y = cy + dy
                    if 0 <= y < h and mask[y * w + x]:
                        i = y * w + x
                        px[i] = shade(px[i], f)


def column_extents(mask, w, h):
    """Per column, the first and last opaque row (None where the column is empty)."""
    top = [None] * w
    bot = [None] * w
    for x in range(w):
        for y in range(h):
            if mask[y * w + x]:
                top[x] = y
                break
        for y in range(h - 1, -1, -1):
            if mask[y * w + x]:
                bot[x] = y
                break
    return top, bot


def row_extents(mask, w, h):
    """Per row, the first and last opaque column (None where the row is empty)."""
    left = [None] * h
    right = [None] * h
    for y in range(h):
        row = y * w
        for x in range(w):
            if mask[row + x]:
                left[y] = x
                break
        for x in range(w - 1, -1, -1):
            if mask[row + x]:
                right[y] = x
                break
    return left, right


def paint_fabric(sh, role, sites, accent):
    """Navy cloth: broad panel values, drape folds, silhouette hem, few accents.

    The native cloth sheets are flat navy rectangles whose only detail is a
    regular cyan lattice, so the garment's real edges are the silhouette.  The
    panel split comes from the sheet's own colour regions (`panel_field`): the
    lit outer panel of the tunic is a step lighter and the leggings are the
    darkest cloth.  The hem shadow and the shoulder catch-light are placed from
    the per-column silhouette extent, and no seam is drawn where the native art
    has none.
    """
    w, h, mask, s, rng = sh.w, sh.h, sh.mask, sh.scale, sh.rng
    px = sh.px
    target = WRAP_MID if role == "wrap" else shade(NAVY_MID, NAVY_TONE.get(role, 1.0))
    panel = panel_field(sh.native)
    # Drape: two octaves of soft anisotropic shading, blurred into folds.
    fold = blur(value_noise(w, h, max(10, 34 * s // 8), rng.next()), w, h, 2)
    fine = blur(value_noise(w, h, max(5, 11 * s // 8), rng.next()), w, h, 1)
    top, bot = column_extents(mask, w, h)
    left, right = row_extents(mask, w, h)
    hem = 2.2 * s        # shadow band above the lower silhouette edge
    hem_panel = 2.4 * s  # broad lighter panel just above that shadow
    shoulder = 1.6 * s   # catch-light below the upper one
    for y in range(h):
        ty = y / max(1, h - 1)
        for x in range(w):
            i = y * w + x
            if not mask[i]:
                continue
            nx, ny = sh.native_index(x, y)
            v = 1.0 + 0.15 * (fold[i] - 0.5) + 0.05 * (fine[i] - 0.5) + 0.06 * (0.5 - ty)
            v *= panel[ny * sh.nw + nx]
            if left[y] is not None and right[y] > left[y]:
                # broad cylinder: the sheet wraps a limb, so the row's two
                # sides are its turned-away planes and the middle catches light
                t = (x - left[y]) / (right[y] - left[y])
                v *= 0.88 + 0.12 * math.sin(math.pi * t)
            if bot[x] is not None:
                d = bot[x] - y
                if d < hem:                      # hem shadow, follows the cutout
                    # The tunic keeps its lighter value to the hem so the whole garment
                    # separates from the darker leggings at match scale (v4 vision review:
                    # the dark hem used to merge into the leggings); the other cloths keep
                    # the stronger shadow.
                    if role == "tunic":
                        v *= 0.95 + 0.05 * (d / hem)
                    else:
                        v *= 0.80 + 0.20 * (d / hem)
                elif role in ("tunic", "wrap") and d < hem + hem_panel:
                    t = 1.0 - (d - hem) / hem_panel
                    v *= 1.0 + (0.16 if role == "tunic" else 0.13) * t   # hem panel: one broad step
            if top[x] is not None:
                d = y - top[x]
                if d < shoulder:                 # shoulder / fold catch-light
                    v *= 1.0 + 0.13 * (1.0 - d / shoulder)
            px[i] = shade(target, v)
    # Motif accents: a few, low contrast, only on the larger cloth panels.
    if sites and max(sh.nw, sh.nh) >= 16:
        dist = edge_distance([a[3] > 0 for a in sh._nat], sh.nw, sh.nh)
        keep = 3 if max(sh.nw, sh.nh) >= 32 else 1
        cand = [(cx, cy) for cx, cy, n in sites
                if dist[min(sh.nh - 1, int(cy)) * sh.nw + min(sh.nw - 1, int(cx))] >= 2]
        chosen = []
        while cand and len(chosen) < keep:
            pick = cand.pop(int(rng.uniform(0, len(cand))) % len(cand))
            chosen.append(pick)
        soft = mix(target, accent, 0.30)
        core = mix(soft, (255, 255, 255), 0.22)
        for cx, cy in chosen:
            draw_star(px, w, h, int(cx * s), int(cy * s), 1.6 * s, soft, mask,
                      core=core, strength=0.45)


def paint_metal(sh):
    """Brushed silver: rim shading that follows the silhouette, not a fixed band."""
    w, h, mask, s, rng = sh.w, sh.h, sh.mask, sh.scale, sh.rng
    px = sh.px
    dist = edge_distance(mask, w, h)
    streak = blur(value_noise(w, h, max(4, 8 * s // 8), rng.next()), w, h, 1)
    blotch = blur(value_noise(w, h, max(12, 40 * s // 8), rng.next()), w, h, 2)
    rim = 1.5 * s
    for y in range(h):
        ty = y / max(1, h - 1)
        for x in range(w):
            i = y * w + x
            if not mask[i]:
                continue
            c = sh.native_at(x, y)
            d = dist[i] / s
            # Cylindrical falloff across the sheet, rim highlight near the edge.
            cyl = 0.70 + 0.42 * math.sin(math.pi * min(1.0, max(0.0, ty * 0.85 + 0.10)))
            edge = 1.0 + 0.22 * math.exp(-((d - 0.8) ** 2) / 1.2)
            bevel = 0.80 if 0.8 < d < 2.2 else 1.0
            n = (streak[i] - 0.5) * 8 + (blotch[i] - 0.5) * 8
            px[i] = tuple(soft_knee(clamp(c[k] * cyl * edge * bevel + n)) for k in range(3))
            if d < 1.2:                       # bright rim line on the silhouette
                px[i] = shade(px[i], 1.12)


def paint_blade(sh):
    """Sword blade: a bright fuller down the middle, darker edges, edge glint."""
    w, h, mask, s, rng = sh.w, sh.h, sh.mask, sh.scale, sh.rng
    px = sh.px
    streak = value_noise(w, h, 2, rng.next())
    for y in range(h):
        for x in range(w):
            i = y * w + x
            if not mask[i]:
                continue
            c = sh.native_at(x, y)
            tx = x / max(1, w - 1)
            cross = 0.75 + 0.55 * math.sin(math.pi * min(1.0, max(0.0, tx)))
            glint = 0.18 * math.exp(-((tx - 0.5) ** 2) / 0.004)
            n = (streak[i] - 0.5) * 8
            px[i] = tuple(clamp(c[k] * (cross + glint) + n + 18 * (k == 2)) for k in range(3))


def paint_skin(sh):
    """Warm tan: soft top light, a cheek blush, subtle tonal variation."""
    w, h, mask, s, rng = sh.w, sh.h, sh.mask, sh.scale, sh.rng
    px = sh.px
    blotch = value_noise(w, h, max(6, 18 * s // 8), rng.next())
    for y in range(h):
        ty = y / max(1, h - 1)
        for x in range(w):
            i = y * w + x
            if not mask[i]:
                continue
            c = sh.native_at(x, y)
            tx = x / max(1, w - 1)
            light = 1.05 - 0.14 * ty
            blush = 0.09 * math.exp(-(((tx - 0.5) * 2.4) ** 2 + ((ty - 0.55) * 2.2) ** 2))
            n = (blotch[i] - 0.5) * 6
            px[i] = (clamp(c[0] * light + n + 9 * blush),
                     clamp(c[1] * light + n - 5 * blush),
                     clamp(c[2] * light + n - 4 * blush))


def paint_leather(sh, cuff=False):
    """Brown leather: grain, a highlight along the top, stitching on panel edges.

    With `cuff` (the boot sheet) the upper part of the silhouette gets one broad
    bright cuff band with a dark line under it, and the lit outer plane a rim,
    so the forward boot reads as a boot and not as a dark blob at match scale.
    """
    w, h, mask, s, rng = sh.w, sh.h, sh.mask, sh.scale, sh.rng
    px = sh.px
    grain = blur(value_noise(w, h, max(5, 10 * s // 8), rng.next()), w, h, 2)
    top, _ = column_extents(mask, w, h) if cuff else (None, None)
    cuff_h = 2.6 * s
    for y in range(h):
        ty = y / max(1, h - 1)
        for x in range(w):
            i = y * w + x
            if not mask[i]:
                continue
            c = sh.native_at(x, y)
            n = (grain[i] - 0.5) * 12
            light = 1.08 - 0.18 * ty
            if cuff and top[x] is not None:
                d = y - top[x]
                if d < cuff_h:
                    light *= 1.0 + 0.34 * (1.0 - d / cuff_h)
                elif d < cuff_h + 0.7 * s:
                    light *= 0.86            # dark line under the cuff
            px[i] = tuple(clamp(c[k] * light + n) for k in range(3))
    labels, _ = region_map(sh.native)
    for ex, ey, ori in panel_edges(labels, sh.nw, sh.nh):
        cx, cy = int(ex * s), int(ey * s)
        if (int(ex) + int(ey)) % 2:
            continue
        if ori == "v":
            for y in range(max(0, cy - s), min(h, cy + s)):
                if 0 <= cx < w and mask[y * w + cx]:
                    i = y * w + cx
                    px[i] = tuple(clamp(px[i][k] * 1.25 + 14) for k in range(3))


def paint_mixed(sh):
    """Mixed sheet: panel-aware contrast lift that keeps the native shapes."""
    w, h, mask, s, rng = sh.w, sh.h, sh.mask, sh.scale, sh.rng
    px = sh.px
    blotch = blur(value_noise(w, h, max(8, 20 * s // 8), rng.next()), w, h, 2)
    dist = edge_distance(mask, w, h)
    for y in range(h):
        ty = y / max(1, h - 1)
        for x in range(w):
            i = y * w + x
            if not mask[i]:
                continue
            c = sh.native_at(x, y)
            light = 1.06 - 0.12 * ty
            n = (blotch[i] - 0.5) * 8
            px[i] = tuple(clamp(c[k] * light + n + 6) for k in range(3))
            if dist[i] < s:            # keep a crisp dark edge around cutouts
                px[i] = shade(px[i], 0.90)


def region_props(labels, im):
    """id -> dict(area, warm, edge, box) for each native colour region."""
    w, h = im.size
    px = pixels(im)
    props = {}
    for i, lab in enumerate(labels):
        if lab < 0:
            continue
        p = props.setdefault(lab, dict(area=0, warm=0, edge=0, x0=w, x1=-1, y0=h, y1=-1))
        p["area"] += 1
        r, g, b, _ = px[i]
        if r > b + 20 and r > 90:
            p["warm"] += 1
        x, y = i % w, i // w
        p["x0"], p["x1"] = min(p["x0"], x), max(p["x1"], x)
        p["y0"], p["y1"] = min(p["y0"], y), max(p["y1"], y)
        if x == 0 or y == 0 or x == w - 1 or y == h - 1:
            p["edge"] += 1
    for p in props.values():
        p["warm"] /= p["area"]
        p["edge"] /= p["area"]
    return props


def paint_helmet(sh):
    """Helmet shell: tan brim, grey dome, rim tied to the dome's region edge.

    The native sheet's own colour regions decide what each texel is.  The dome
    is the largest region that is neither warm nor a silhouette-edge band; warm
    regions are the tan brim / hair band; small grey regions are the rim pieces.
    The rim band is drawn just inside the dome's region edge, not at a fixed
    fraction of the rectangle, and the grey is kept (as in the authoring preview).
    """
    w, h, mask, s = sh.w, sh.h, sh.mask, sh.scale
    px = sh.px
    labels, area = region_map(sh.native)
    inner = region_inner(labels, sh.nw, sh.nh)
    props = region_props(labels, sh.native)
    regs = [l for l in props if props[l]["area"] >= 3]
    cool = [l for l in regs if props[l]["warm"] < 0.4 and props[l]["edge"] < 0.7]
    main = max(cool, key=lambda l: props[l]["area"]) if cool else max(regs, key=lambda l: props[l]["area"])
    # the dome's own footprint, row by row: the stripe follows its middle
    dome_rows = {}
    if main is not None:
        for ny in range(sh.nh):
            xs = [nx for nx in range(sh.nw) if labels[ny * sh.nw + nx] == main]
            if xs:
                dome_rows[ny] = (min(xs), max(xs))
    for y in range(h):
        ty = y / max(1, h - 1)
        for x in range(w):
            i = y * w + x
            if not mask[i]:
                continue
            nx, ny = sh.native_index(x, y)
            nr, ng, nb, _ = sh.native_at(x, y)
            p = props.get(labels[ny * sh.nw + nx])
            d = inner[ny * sh.nw + nx]
            if p is not None and p["warm"] > 0.5 and p is not props.get(main):
                # tan brim: warm leather, darker at its lower lip
                px[i] = shade((152, 120, 70), 1.10 - 0.20 * ty)
            elif p is not None and p is props.get(main):
                if d < 1.0:
                    px[i] = (226, 234, 236)                  # rim
                elif d < 2.2:
                    px[i] = shade((176, 186, 188), 0.96)      # bevel midtone
                else:
                    col = mix((152, 160, 164), (nr, ng, nb), 0.20)
                    px[i] = shade(col, 0.90 + 0.24 * (1.0 - ty))
                    # one muted blue crest stripe down the dome's middle, a
                    # native texel and a half wide on each row it crosses:
                    # contiguous, so it survives the match zoom
                    band = dome_rows.get(ny)
                    if band is not None and d > 2.5:
                        mid = (band[0] + band[1] + 1) / 2.0
                        if abs(nx + 0.5 - mid) <= max(0.9, 0.9 * s / 8):
                            px[i] = mix(px[i], (84, 116, 158), 0.72)
            elif lum((nr, ng, nb)) < 120 or (p is not None and p["area"] <= 2):
                px[i] = mix((40, 44, 52), (nr, ng, nb), 0.25)  # faceguard / line
            else:
                px[i] = shade((188, 198, 200), 0.95 + 0.10 * (1.0 - ty))


def paint_face(sh):
    """Face shell: rim, cheek midtone and dark faceguard, from the native regions.

    The outer region is the shell rim; the inner one is the face opening.  Inside
    the opening, the texels near its edge get the warm cheek midtone and the deep
    ones the dark faceguard, so both follow the painted shape instead of a
    fixed oval.
    """
    w, h, mask, s = sh.w, sh.h, sh.mask, sh.scale
    px = sh.px
    labels, area = region_map(sh.native)
    inner = region_inner(labels, sh.nw, sh.nh)
    regs = sorted((l for l in set(labels) if l >= 0), key=lambda l: area[l], reverse=True)
    shell = regs[0] if regs else -1
    open_ = regs[1] if len(regs) > 1 else shell
    for y in range(h):
        ty = y / max(1, h - 1)
        for x in range(w):
            i = y * w + x
            if not mask[i]:
                continue
            nx, ny = sh.native_index(x, y)
            nr, ng, nb, _ = sh.native_at(x, y)
            lab = labels[ny * sh.nw + nx]
            d = inner[ny * sh.nw + nx]
            if lab == shell and lab != open_:
                if d < 1.0:
                    px[i] = (230, 240, 240)                  # rim
                else:
                    px[i] = shade((198, 208, 210), 0.95 + 0.12 * (1.0 - ty))
            elif d < 2.0:
                # cheek: the opening's edge, warm and light enough to separate
                # the face from the dark clothing at 640x480
                px[i] = mix((214, 196, 172), (nr, ng, nb), 0.25)
            else:
                # faceguard / visor: dark, cool, with a faint sheen on its top
                base = mix((52, 58, 72), (nr, ng, nb), 0.22)
                px[i] = shade(base, 1.0 + 0.25 * (1.0 - ty))


def paint_gear(sh):
    """Mixed gear: navy strap, steel buckle, warm leather and skin, panel seams."""
    w, h, mask, s = sh.w, sh.h, sh.mask, sh.scale
    px = sh.px
    dist = edge_distance(mask, w, h)
    for y in range(h):
        for x in range(w):
            i = y * w + x
            if not mask[i]:
                continue
            nr, ng, nb, _ = sh.native_at(x, y)
            fam = colour_family((nr, ng, nb))
            v = lum((nr, ng, nb))
            d = dist[i] / s
            if fam == "skin":
                px[i] = (198 + (nr - 198) * 0.4, 168 + (ng - 168) * 0.4, 132 + (nb - 132) * 0.4)
            elif fam == "metal":
                px[i] = shade((176, 186, 190), 0.92 + 0.10 * (v / 255.0))
                if d < 1.2:
                    px[i] = shade(px[i], 1.16)
            elif fam in ("leather", "warm"):
                px[i] = (128, 96, 58)
            elif fam == "dark":
                px[i] = (30, 26, 26)
            elif v >= 70:
                # the pale wrist wrap / glove edge: the one light navy of the
                # sheet, kept as a broad patch so the hand separates from the strap
                px[i] = shade(WRAP_PALE, 0.94 + 0.08 * (1.0 - v / 255.0))
            else:
                px[i] = shade(NAVY_MID, 0.95 + 0.08 * (1.0 - v / 255.0))
    labels, _ = region_map(sh.native)
    draw_seams(sh, panel_edges(labels, sh.nw, sh.nh), dark=0.72, light=1.12)


def paint_emblem(sh):
    """Shield emblem: tan ground, dark ring and bright core kept and embossed."""
    w, h, mask, s = sh.w, sh.h, sh.mask, sh.scale
    px = sh.px
    blotch = blur(value_noise(w, h, max(10, 24 * s // 8), 0x51A7), w, h, 2)
    for y in range(h):
        ty = y / max(1, h - 1)
        for x in range(w):
            i = y * w + x
            if not mask[i]:
                continue
            nr, ng, nb, _ = sh.native_at(x, y)
            fam = colour_family((nr, ng, nb))
            v = lum((nr, ng, nb))
            tx = x / max(1, w - 1)
            if fam in ("accent", "metal"):
                # the bright core: cool white with a cyan centre
                core = mix((236, 240, 250), (140, 214, 236), 0.35)
                px[i] = shade(core, 0.96 + 0.10 * (blotch[i] - 0.5))
            elif v < 90:
                # the dark ring: brown-black, embossed (light top-left)
                emb = 1.0 + 0.22 * (0.5 - ty) + 0.12 * (0.5 - tx)
                px[i] = shade((54, 36, 10), emb)
            else:
                # tan ground: warm midtone, slight grain
                px[i] = shade((214, 186, 118), 0.96 + 0.10 * (blotch[i] - 0.5))


def paint(im, role, scale):
    """Repaint one native sheet -> (RGBA image at destination size)."""
    w, h = im.size
    dw, dh, s = dest_size(w, h)
    # The seed must be stable per texture, so fold the sheet's own pixels in.
    digest = 0
    for b in im.tobytes()[::7]:
        digest = (digest * 131 + b) & 0xFFFFFFFF
    rng = Rng(digest ^ 0x9E3779B9)

    fam = family(role)
    sites, accent = motif_sites(im)
    src_im = clean_motif(im) if fam == "fabric" else im
    src = inpaint_transparent(src_im)
    base = src.convert("RGB").resize((dw, dh), Image.BICUBIC)
    alpha = im.getchannel("A").resize((dw, dh), Image.NEAREST)
    av = list(alpha.getdata())
    mask = [a > 0 for a in av]
    px = [tuple(float(v) for v in p) for p in base.getdata()]
    sh = Sheet(px, dw, dh, mask, s, im, rng)

    if fam == "fabric":
        paint_fabric(sh, role, sites, accent)
    elif role == "helmet":
        paint_helmet(sh)
    elif role == "face":
        paint_face(sh)
    elif role == "gear":
        paint_gear(sh)
    elif role == "emblem":
        paint_emblem(sh)
    elif fam == "metal":
        paint_metal(sh)
    elif fam == "blade":
        paint_blade(sh)
    elif fam == "skin":
        paint_skin(sh)
    elif fam == "leather":
        paint_leather(sh, cuff=(role == "boot"))
    elif fam == "mixed":
        paint_mixed(sh)

    out = Image.new("RGBA", (dw, dh))
    out.putdata([tuple(int(round(v)) for v in px[i]) + (int(av[i]),) for i in range(dw * dh)])
    return out


# ── stats / table ─────────────────────────────────────────────────────────


def stats(im):
    cols = opaque_colours(im)
    if not cols:
        return dict(n=0, mean=0, median=0, peak=0, colours=0, dark=0)
    vals = []
    for n, c in cols:
        vals += [lum(c)] * n
    vals.sort()
    total = len(vals)
    return dict(n=total, mean=sum(vals) / total, median=vals[total // 2],
                peak=vals[-1], colours=len(cols),
                dark=sum(1 for v in vals if v < 24) / total)


def main(argv):
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--dump", default="hires_miss_dump/rio", help="miss-dump folder of a Rio-only match")
    ap.add_argument("--exclude", action="append", default=["hires_miss_dump/link"],
                    help="another fighter's dump; shared keys are skipped (repeatable)")
    ap.add_argument("--out", default="build/mods/Rio", help="pack folder to write")
    ap.add_argument("--copy-to", dest="copy_to", default=None,
                    help="also copy the pack PNGs into this folder (e.g. a deployment's mods/Rio)")
    ap.add_argument("--table", action="store_true", help="print pack key -> role -> palette stats")
    ap.add_argument("--include-hud", action="store_true", help="also repaint the HUD stock icon")
    args = ap.parse_args(argv[1:])

    rio = load_dump(args.dump)
    shared = set()
    for d in args.exclude:
        if os.path.isdir(d):
            shared |= set(load_dump(d))
    keys = [k for k in sorted(rio) if k not in shared]
    if not keys:
        print("no Rio-only keys found in %s" % args.dump, file=sys.stderr)
        return 1

    os.makedirs(args.out, exist_ok=True)
    written = skipped = 0
    if args.table:
        print("%-18s %-9s %-32s %s" % ("pack key", "size", "role", "palette / stats"))
    for key in keys:
        crc, fmt, siz = key
        w, h, im, stem = rio[key]
        role = OVERRIDES.get(crc) or classify(im)
        if role == "hud" and not args.include_hud:
            skipped += 1
            if args.table:
                print("%-18s %-9s %-32s skipped" % ("%s#%d#%d" % (crc, fmt, siz), "%dx%d" % (w, h), describe(role)))
            continue
        out = paint(im, role, dest_size(w, h)[2])
        name = "rio#%s#%d#%d_%dx%d.png" % (crc, fmt, siz, w, h)
        out.save(os.path.join(args.out, name))
        written += 1
        if args.table:
            before, after = stats(im), stats(out)
            cols = opaque_colours(im)
            top = ", ".join("%d,%d,%d" % c for _, c in cols[:3])
            print("%-18s %-9s %-40s %dx%d -> %dx%d  median-lum %.0f -> %.0f  dark %.0f%% -> %.0f%%  [%s]" % (
                "%s#%d#%d" % (crc, fmt, siz), "%dx%d" % (w, h), describe(role),
                w, h, out.width, out.height,
                before["median"], after["median"],
                100 * before["dark"], 100 * after["dark"], top))
    print("wrote %d repainted textures to %s (%d skipped)" % (written, args.out, skipped))

    if args.copy_to:
        os.makedirs(args.copy_to, exist_ok=True)
        for name in sorted(os.listdir(args.out)):
            if name.endswith(".png"):
                shutil.copy2(os.path.join(args.out, name), os.path.join(args.copy_to, name))
        print("copied the pack to %s" % args.copy_to)
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
