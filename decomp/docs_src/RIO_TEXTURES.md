# Rio's textures: what his model really draws

Rio (Link clone, fkind 0x61) renders in-game but looks "worse" than the other
fighters: a dark navy silhouette with a few blue speckles and no readable
detail. This note records what was measured in this checkout and what it means.
The short version: **it is authored, not a port bug.** The renderer draws the
bytes the +EXTRA project authored (through a 16-colour CI4 palette), and the
authoring preview shows the same dark navy sheet; the speckles are the palette's
few bright entries on an 8x8..64x32 texture.

## 1. Where Rio's files come from

| Piece | File | Notes |
|---|---|---|
| Model (DObjDesc tree, MObjSubs, textures, palettes) | `reloc_misc/RioCharacter` (file id 5457, `assets/rio/character.bin`, 104048 B) | shipped as an extra reloc entry appended past the stock Remix table |
| Main (FTAttributes at 0x708, part descriptors) | `reloc_misc/RioMain` (5456, `assets/rio/main.bin`) | |
| Kirby hat | `reloc_misc/RioKirbyHat` (5455) | |

`assets/rio/*.bin` are byte-identical to the assembled files in
`smashremix-rio/build/extra_characters/Rio/`, so what the game loads is exactly
what the +EXTRA build produced. The port wraps each blob in the usual reloc
resource header and runs the normal reloc pipeline
(`port/bridge/lbreloc_bridge.cpp`, `portRelocLoadFileFromBytes`) on it.

## 2. What the renderer draws

`SSB64_RENDER_DIAG=1 SSB64_RENDER_DIAG_FILE_ID=5457` on a Rio match shows six
MObjs drawn, of which four are textured (`flags=0x0005`, `fmt=2 siz=2`,
CI4/16-bit palette). Every one of them resolves

    cur  = 0x116C8   (sprite array 0x11AC0, entry 0)
    pal  = 0x119C8   (palette array 0x11ACC, entry 0)
    dl   = 0x10988 / 0x11010

The MObjSub at 0x11A48 is `{pad00=0, fmt=2, siz=2, sprites->0x11AC0,
palettes->0x11ACC, flags=0x0005, block_fmt=2, block_siz=0, block_dxt=32,
unk36=32, unk0C=32, unk0E=32}`. Its sprite array holds seven entries; the first
three point at 0x116C8/0x117C8/0x118C8 (the three costume-ish CI4 images) and the
last four at palette-like 32-byte blocks. `texture_id_curr` and `palette_id` are
0 (`gcAddMObjForDObj` initializes them), so entry 0 is drawn.

The file's intern chain validates cleanly (617 slots, every target in range, in
`assets/rio/character.bin` and in the runtime image: the pre-byte-swap dump
`SSB64_DUMP_FILE_ID=5457` equals the shipped bytes exactly).

## 3. The texture data

Image 0x116C8 is 256 B of CI4 index data; palette 0x119C8 is 16 RGBA16 entries:

    0x0000 (transparent)  0x0045 dark navy  0x0889 mid blue  0x0849 navy
    0x0AE7 bright blue    0x0AA5 blue        ...  (12 opaque, 4 transparent)

Decoded (16x32, 4bpp pairs) it is ~46% index 0 (transparent), ~32% index 2
(dark navy) and a handful of texels in the bright blues: the "blue speckles".
The other two images are the same kind of sheet.

This is the authored art, not a decode accident:

* `rio-model/textures/mat_000.png` (the authored body sheet, 32x32, 16 colours)
  is dark navy with a few bright-blue texels. Its five-bit colours are a subset
  of the file's palette plus one brighter entry.
* The runtime RGBA8 that Fast3D uploads for the Rio body texture
  (`miss#85305EE0#2#0_32x32.bmp`, captured with `gHiResTextures.DumpMissRgba=1`)
  matches the authored `mat_000.png` with a mean per-channel difference of 1.5
  (5-bit quantisation), i.e. the port uploads what was authored.
* Matching each Rio-only dumped texture against `rio-model/textures` finds its
  authored source at a mean difference of 0..4 for 15 of 16 sheets.

So the format, TLUT, alpha and byte order all behave: CI4 with a 16-entry
palette, 1-bit alpha (the model's alpha test discards the transparent index),
and the palette the author assigned. Nothing is drawn from a zeroed array: the
three zero-heavy entries of the sprite array (0x116C8/0x117C8/0x118C8) are the
images themselves, not failed pointer slots - they resolve, they are just dark
index data, and the palette the MObj draws (0x119C8) is a real 16-entry TLUT.

## 2b. Why it looks worse than the preview

The preview in `rio-model/preview-likeness/body.png` is a Blender render of the
same dark textures at high resolution with smooth shading, so the 3-pixel-wide
bright accents read as sparkles on a rounded body. In-game the same sheets are
8x8..64x32 CI4 textures with 16 colours stretched over a whole limb, lit by the
fighter's flat N64 shading: the accents become isolated pixels and the dark navy
collapses towards black. Rio is also a Link skeleton at `scale = 1.33`, so the
texels are spread thinner than on Link.

## 4. Hi-res pack: feasible, and implemented

`port/hires/` substitutes a PNG for any decoded texture whose RGBA8 CRC32,
format and size match a file name in `mods/` (grammar
`<anything>#<crc>#<fmt>#<siz>[_<anything>].png`). The hook is called from
Fast3D's `ImportTexture*` with the decoded RGBA8, so any Rio texture can be
replaced without touching the .o2r.

`tools/rio/rio_pack.py` builds the pack from the miss dump of a Rio-only match,
skipping keys shared with other fighters' dumps (stage, HUD, effects):

    python3 tools/rio/rio_pack.py <rio_dump> build/mods/Rio --scale 4 --exclude <link_dump>

Verified: with 19 Rio textures in `mods/Rio` the log prints
`HiResPack: scanned ./mods - 19 files, 19 indexed` and the match reaches
`128 lookups, 18 hits (14.1%)`. The in-game effect is small because the pack can
only upscale the art that exists; a real improvement needs repainted sheets
(the pack accepts any PNG of any size for the same key), not just upscaling.

## 5. What actually improved the look: the repainted artwork set

`tools/rio/rio_art.py` paints new artwork for every Rio-only sheet and writes
it as a hi-res pack. Nothing in the .o2r changes; the port substitutes the
PNGs at upload time.

### 5.1 Which sheet is which

The dump of one Rio-only VS match holds 19 keys. Eighteen are Rio's fighter
art; `2ACCD5C9#2#0` (8x10) is the HUD stock icon, which ships fully opaque in
the character file and is left native (the HUD draws it through its own
palette). Each key below is `<rgba8crc>#<fmt>#<siz>`; "source" is the authored
PNG in `rio-model/textures/` it decodes to (mean difference 0..4, 5-bit
quantisation), and "part" is the body region its joint draws.

| Pack key | Native | Source PNG | Model part | Native palette (top colours) |
|---|---|---|---|---|
| `85305EE0#2#0` | 32x32 | `mat_000.png` | torso / tunic (hi_j01) | navy 8,16,41 + 8,16,32, blue 8,98,164 |
| `F66757D6#2#0` | 16x32 | `mat_032_pal1.png` / `mat_033_pal1.png` | upper leg L (hi_j22) | navy 8,16,32 + 8,8,32, blue 8,90,156 |
| `82647B3C#2#0` | 16x32 | `mat_032_pal1.png` / `mat_033_pal1.png` | upper leg R (hi_j27) | navy 8,16,32 + 8,8,32, blue 8,90,156 |
| `9DA238B8#2#0` | 16x32 | `mat_032_pal2.png` / `mat_033_pal2.png` | lower leg (hi_j23) | navy 8,16,32 + 0,8,16, blue 8,90,156 |
| `A72F3CDE#2#0` | 16x32 | `mat_002.png` | forearm cuff L (hi_j02) | navy 8,16,41 + 8,16,32, blue 8,98,164 |
| `4766F403#2#0` | 16x32 | `mat_034.png` / `mat_036.png` | sleeve (hi_j23/j28) | near-black 0,8,16, blue 8,74,131 |
| `8B3CC79D#2#0` | 16x32 | `mat_034.png` / `mat_036.png` | sleeve (hi_j23/j28) | near-black 0,8,16, blue 0,65,123 |
| `63B118B6#2#0` | 16x16 | `mat_013.png` / `mat_044.png` | belt / strap (hi_j07/j18) | navy 24,32,74, 32,49,106, grey 65,74,115 |
| `96BB61BF#2#0` | 16x16 | `mat_006.png` | gauntlet (hi_j04/j09/j10) | navy 8,16,41 + 8,16,32, blue 8,98,164 |
| `70D8864B#2#0` | 16x16 | `mat_001.png` / `mat_004.png` | trim (hi_j01/j02) | near-black 0,8,16, blue 0,65,123 |
| `0F17B370#2#0` | 16x32 | `mat_019.png` / `mat_046.png` / `mat_064.png` | hat / helmet (hi_j18) | white 255,255,255 .. 180,197,197 |
| `5E71CA90#2#0` | 16x16 | `mat_020.png` / `mat_031.png` / `mat_047.png` | face / head shell (hi_j19/j20) | white 255,255,255, grey 164,180,180 |
| `AD6A3A9B#2#0` | 16x16 | `mat_026.png` / `mat_027.png` | hand / skin (hi_j19) | tan 222,197,123, 222,222,148, 205,156,90 |
| `B08C601E#2#0` | 32x32 | `mat_021.png` / `mat_022.png` | hair / skin (hi_j19) | tan 222,197,123, 205,180,106, 189,148,82 |
| `C873C7D9#2#0` | 32x32 | `mat_023.png` | shield emblem (hi_j19) | tan 222,197,123, 205,180,106, dark 65,41,0 |
| `0D9E614E#2#0` | 8x8 | `mat_028.png` | trim dot (hi_j19) | flat tan 222,197,123 |
| `86D35D71#2#0` | 16x16 | `mat_009.png` / `mat_015.png` | boot / grip (hi_j06/j11) | brown 82,32,8, 115,41,8, 106,41,8 |
| `FCC3572E#2#0` | 16x16 | `mat_024.png` / `mat_025.png` | dark leather (hi_j19) | dark brown 41,24,8, 41,16,8, 49,24,16 |

Several keys decode to the same authored image (the author reuses sheets across
materials), so one source row appears more than once. The mapping follows from
the authored palette matching the runtime RGBA8 within one 5-bit step; the
exact material-to-joint assignment comes from `manifest.json` (`objects`) and
`inspect.log` (per-joint bounds).

### 5.2 The new artwork

Every fighter sheet is repainted at 8x-16x the native size (short side at least
128 px, long side at most 512: `8x8 -> 128x128`, `16x16 -> 128x128`,
`16x32 -> 128x256`, `32x32 -> 256x256`). The role of each sheet is pinned by CRC
in `OVERRIDES` (tunic, legs, sleeve, trim, helmet, face, gear, emblem) so the
painter knows what the sheet is; unlisted sheets fall back to a palette
classification. Detail is sized in native texels (one native texel is about one
screen pixel at match scale), so nothing smaller than a texel is drawn.

**v3 (the base): painted for the model, from the native sheet itself.**

* **Cloth motif.** The native cloth sheets are flat navy rectangles whose only
  detail is a regular lattice of 3x3 cyan blocks. `motif_sites` finds those
  blocks by palette *before* the bicubic upscale and `clean_motif` replaces them
  with the cloth colour, so the lattice no longer survives the upscale as a
  grid of bright LEDs. The painter re-adds at most three (one on 16x16 sheets,
  none on 8x8) soft four-point accents at 34% of the native cyan towards the
  cloth colour, only at motif sites at least two texels inside the silhouette.
* **One broad navy midtone** (`NAVY_MID = 38,50,80`) separates the garment
  groups by tone: tunic 1.18, sleeve 1.02, trim 0.90, trousers 0.72. Cloth
  shading is two octaves of soft drape folds plus a hem shadow and a shoulder
  catch-light placed from the per-column silhouette extent - the cloth's real
  edges - because the native cloth has no interior panel boundaries to follow.
  No star field and no dust motes.
* **Head and gear sheets.** `helmet` (0F17B370), `face` (5E71CA90), `gear`
  (63B118B6) and `emblem` (C873C7D9) are painted from the native colour
  regions (`region_map` quantises to material family + luminance band and merges
  specks into their largest neighbour): the largest cool region of the helmet is
  its grey dome (kept grey, as in the authoring preview), its rim band is drawn
  just inside that region's edge rather than at a fixed fraction, its warm
  regions are the tan brim, and the rest is the dark faceguard. The face sheet
  gets a rim, a warm cheek midtone at the edge of the face opening and a dark
  visor inside it; the gear sheet keeps navy strap, steel buckle, tan leather
  and skin with panel seams from its own regions.

The alpha silhouette is the native one (nearest-upscaled), so the repaints draw
exactly where the originals did. Colours are filled outward from the opaque
texels before the bicubic resize, so transparent index 0 cannot bleed black
into the edges.

All randomness comes from a hash of the sheet's own pixels, so a run is
deterministic: the same dump produces byte-identical PNGs (verified by
re-running and comparing md5 sums).

**v4 (current): separation at match distance.** Two changes on top of v3, both judged
at 1x (the pack downsampled to its native size) before any detail was added:

* **Clothing by broad value, not speckle.** The tunic family is a step lighter
  (tone 1.24) and the leggings a step darker (0.62), so the torso and the legs
  no longer read as one navy mass; the sleeves and trim sit between them. Each
  cloth sheet also gets a broad cylinder: the row's two silhouette sides are
  its turned-away planes (0.88) and the middle catches the light, so a sleeve
  or leg reads as a rounded limb. The tunic keeps one lighter hem panel above
  the hem shadow. When the native sheet is a single flat region (the cloth
  sheets are one navy rectangle) no panel split is invented; the tone and the
  cylinder carry the separation. The motif accents are still at most three and
  fainter (30% of the native cyan): no evenly spaced cyan points came back.
* **Preview landmarks, contiguous.** The helmet's blue crest is one muted blue
  stripe that follows the middle of the grey dome's own footprint row by row
  (a texel and a half wide, not a vertical line across the whole sheet). The
  wrist wrap is its own role (`wrap`, the A72F3CDE forearm cuff) painted with
  `WRAP_MID = 86,100,128` - light navy, not white - and the mixed gear sheet
  paints its pale wrap palette entries at the same value, so the glove edge
  separates from the strap. The face sheet's cheek band (the edge of the face
  opening) is a warm, lighter midtone two native texels wide and its visor a
  step lighter than v3, for the 640x480 case where the face, the hand and the
  clothing ran together next to Mario. The boot sheet (86D35D71) gets a broad
  cuff band at the top of the silhouette with a dark line under it.

Poses checked in game with the v4 pack: side-on idle, walk right (frames
460-860), the VS entrance (front-facing and side-on, frames 120-360), and the
neutral special bow draw (frames 415-490, 600-850). No missing part, seam or
clipping showed up in any of them; the hand overlaps the sword grip in the
side-on idle as it does natively (the pose, not the pack).

### 5.3 Generating and installing the pack

```sh
python3 tools/rio/rio_art.py --dump hires_miss_dump/rio \
    --exclude hires_miss_dump/link --out build/mods/Rio --table
```

`--table` prints every key with its role, destination size and the median
luminance / near-black share before and after. The port scans `./mods` next to
the executable (so `build/mods/` when run from `build/`); drop the output folder
there as `Rio/`. Pass `--copy-to <dir>` to copy the same pack into another
mods folder (e.g. a deployment's `mods/Rio`).

To collect a fresh dump, run a Rio-only VS match with the CVar
`gHiResTextures.DumpMissRgba = 1`; the miss path writes
`hires_miss_dump/miss#<crc>#<fmt>#<siz>_<w>x<h>.bmp` for every unique texture.
A match against another fighter is needed too, to exclude the shared keys
(stage, HUD, effects).

### 5.4 Verification

With the pack installed the log shows
`HiResPack: scanned ./mods - 18 files, 18 indexed, 0 unparsed` and
`HiResPack: 128 lookups, 17 hits (13.3%), 0 decode-fails, LRU=2 MB`; without it
the same match reports `scanned ./mods - 0 files` and 0 hits. In the captured
frame the near-black share of Rio's body drops from 2.9% to 0.6%, and the
repainted sheets carry a median luminance of 24-38 where the native ones were
7-16. With the v3 pack the same match still reports 18/18 indexed and
`128 lookups, 17 hits (13.3%)`, the body region of frame 300 is about six
luminance levels brighter than with v2, and a 40-frame idle run shows zero
isolated bright specks with a frame-to-frame body difference of 0.2-0.5
luminance (no shimmer).

### 5.5 What remains

* The HUD stock icon (`2ACCD5C9#2#0`) stays native; it is HUD art, not the
  fighter.
* The dump only covers what a VS match draws. Sheets used solely by other
  scenes (the CSS model, items, the 1P intro) are not in the pack until a dump
  of those scenes is added.
* The pack ships outside the .o2r (in `mods/`), so it has to be distributed
  alongside the game; the .o2r itself keeps Rio's native textures.
* A material-level change (prim/env colour or a different combiner) would need
  the MObjSub's colour fields edited; the current flags (0x0005) use a plain
  textured, alpha-tested combiner.
