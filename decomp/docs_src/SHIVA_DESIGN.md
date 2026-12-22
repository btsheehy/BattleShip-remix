# Shiva: a clothed-out, dog-colored Fox clone

Design notes and status for **Shiva**, a fighter whose moveset, skeleton and animations are Fox's
and whose look is the owner's brindle dog: tan/sand coat with dark brindle stripes, white chest,
neck and muzzle, white paws, white tail tip, floppy ears, blue collar. The on-screen name is
"Shiva".

This file records what was measured in this checkout, what was implemented, and what is left.
Nothing here is a playable fighter yet: the identity, moveset and recolor pieces are separate
steps, and only the recolor (a hi-res texture pack, `tools/shiva/shiva_pack.py`) exists so far.

## 1. How a clone is structured

Three independent pieces make a clone. A clone only has to change the ones it wants.

| Piece | What it carries | Where it lives |
|---|---|---|
| Model / visual | DObjDesc joint tree, the display lists it points at, MObjSubs (textures + palettes + material colors) and the costume MatAnim joints | The fighter's **main** reloc file (Fox: `decomp/src/relocData/313_FoxModel.c`, file id 313) |
| Attributes (physics) | `FTAttributes` (speeds, gravity, jump, weight, ECB, cliff box, SFX ids, hurtbox table) | Inside the same main file, at `FTData.o_attributes` (Fox: offset **0x46C** of file 209 `FoxMain`) |
| Moveset | Special statuses and their procs | `decomp/src/ft/ftchar/ftfox/` (shared through the parent) |
| Identity | FTData file ids, descriptor fields, CSS row, results data, Kirby hat, crowd chant | `port/remix/remix_roster.cpp` + `port/fighter_registry.h` (`FighterDescriptor`) |

Remix fighters in the port are *synth fighters*: `port_fighter_synth_ft_create(parent_fkind, spec)`
copies the parent's `FTData` and descriptor and overwrites only the fields the record supplies
(`decomp/src/ft/ftport.c`). The registry (`port/fighter_registry.cpp`) is the single
redirection point for every per-`fkind` table read, so a synth can have an id past the vanilla
27 without any table going out of bounds.

### What a Fox clone needs

1. **Identity**: a new `fkind` (the next free id is **0x61**, the first past the Remix roster
   0x00..0x60; a Rio branch also wanted 0x61, so the two must be coordinated when both land),
   `parent_fkind = 1` (`nFTKindFox`), a `FighterDescriptor` copied from Fox's with
   `results_name = "Shiva"`, its own CSS row and portrait offset, its own Kirby hat and crowd
   chant.
2. **Moveset**: nothing. Fox's specials come from `dFTCommonSpecial*StatusList[1]` and the
   `ftfox` sources, reached through the parent fkind. Fox's main motion file (208) and its
   motions are reused as they are.
3. **Model**: either reuse Fox's main file 313 (cheapest, and what this design recommends for
   the first playable) or ship a Shiva main file (copy of 313 with edited textures and removed
   clothing geometry) as a new reloc entry.
4. **Attributes**: reuse Fox's (offset 0x46C) or point `o_attributes` at an edited copy.

## 2. Fox's model, measured

Fox's main file is `FoxModel` (file id 313, 0x7E50 bytes). Its `FTAttributes` (in file 209)
references two `FTCommonPart` entries: a high-detail tree at `dFoxModel_JointTree` and a
low-detail tree at `dFoxModel_JointTree_0x5510`.

### Joint tree (DObjDesc, 0x2C bytes per entry in the port)

The port's `struct DObjDesc` is `{s32 id; PortRefGfx dl; Vec3f translate; Vec3f rotate; Vec3f scale;}`
= 44 bytes (`decomp/src/sys/objtypes.h`; the N64 layout is smaller). Entry ids follow the N64
convention: id `n` continues the previous chain as a child, a later `n+1` starts a sibling,
and id 0 ends a sibling list. The high-detail tree starts at file offset **0x2938**
(the low-detail one at 0x5510) and the index -> joint id map is
`0,1,2,3,4,5,6,3,4,3,4,5,6,7,2,3,4,5,6,2,3,4,5,6,2,3,1,18`.

| idx | joint id | dl token | translate | rotate |
|---|---|---|---|---|
| 0 | 0 | 0x00000000 | (0.00, 249.00, 0.00) | (0.000, 0.000, 0.000) |
| 1 | 1 | 0x0A65065C | (0.00, 0.00, 0.00) | (0.000, 0.000, 0.000) |
| 2 | 2 | 0x0A7B06AC | (0.00, 0.00, 0.00) | (0.000, 0.000, 0.000) |
| 3 | 3 | 0x00000000 | (88.85, 62.64, 6.86) | (-1.571, 0.000, -1.571) |
| 4 | 4 | 0x0A860732 | (0.00, 0.00, 0.00) | (0.316, -0.092, 0.055) |
| 5 | 5 | 0x0A910766 | (47.68, 0.00, 0.00) | (0.000, 0.000, -0.015) |
| 6 | 6 | 0x0A9C077E | (67.42, 0.00, 0.00) | (0.000, 0.000, 0.000) |
| 7 | 3 | 0x0AA7079E | (0.00, 84.00, 0.00) | (0.000, 0.000, 0.000) |
| 8 | 4 | 0x0ABD07B6 | (0.00, 15.75, -4.50) | (0.000, 0.000, 0.000) |
| 9 | 3 | 0x00000000 | (-88.85, 62.64, 6.86) | (-1.571, 0.000, -1.571) |
| 10 | 4 | 0x0AC80878 | (0.00, 0.00, 0.00) | (-0.316, 0.092, 0.055) |
| 11 | 5 | 0x0AD308AE | (48.12, 0.00, -0.00) | (0.000, 0.000, -0.015) |
| 12 | 6 | 0x0AF408C6 | (68.09, 0.00, -0.00) | (-0.000, 0.000, 0.000) |
| 13 | 7 | 0x00000000 | (48.00, -20.99, 3.07) | (0.003, 0.000, -3.142) |
| 14 | 2 | 0x00000000 | (33.29, -32.34, 11.22) | (-1.571, 0.000, -1.571) |
| 15 | 3 | 0x0AFF08E6 | (0.00, 0.00, -0.00) | (0.092, -0.019, 0.052) |
| 16 | 4 | 0x0B15090E | (106.63, 0.00, 0.00) | (0.000, 0.000, 0.000) |
| 17 | 5 | 0x00000000 | (97.20, 1.43, 2.43) | (0.000, -0.000, -1.599) |
| 18 | 6 | 0x0B2B092A | (0.00, 0.00, 0.00) | (0.070, -0.376, 0.004) |
| 19 | 2 | 0x00000000 | (-33.29, -32.34, 11.22) | (-1.571, 0.000, -1.571) |
| 20 | 3 | 0x0B360956 | (0.00, 0.00, -0.00) | (-0.092, 0.019, 0.052) |
| 21 | 4 | 0x0B4C097E | (106.63, 0.00, -0.00) | (0.000, 0.000, 0.000) |
| 22 | 5 | 0x00000000 | (97.03, 1.26, 2.43) | (0.000, 0.000, -1.599) |
| 23 | 6 | 0x0B57099A | (0.00, -0.00, 0.00) | (-0.090, 0.413, 0.006) |
| 24 | 2 | 0x0B6209C6 | (0.00, -31.50, -24.00) | (0.000, 0.000, 0.000) |
| 25 | 3 | 0x0B850A06 | (0.00, 16.20, -112.50) | (0.000, 0.000, 0.000) |
| 26 | 1 | 0x00000000 | (0.00, -249.00, 0.00) | (0.000, 0.000, 0.000) |
| 27 | 18 | 0x00000000 | (0.00, 0.00, 0.00) | (0.000, 0.000, 0.000) |

Reading the chain: joint 0 is the root (at torso height 249); joint 1 (head) hangs off it with
joint 2 (ear) as its child and joint 3 (torso) as its sibling; joints 4-6 on the right and
4-6 on the left are the arm chains; joints 2-6 are the leg chains; joint 7 is the tail. The last
two rows (1, 18) are the root's sibling-list terminator and the accessory slot.

The per-joint MObjSub pointer arrays (`dFoxModel_gap_0x2E60_sub_0xAF0` ... `_0xB54`) are the
records that carry the material for each joint; they point at the MObjSubs listed below.

### Textures and materials

Fox's visible body is drawn from a handful of small images at the end of file 313, plus
flat-color materials. What is certain from the dump and the runtime texture log:

| Offset | Bytes | Used as |
|---|---|---|
| 0x75D0 | 256 | the body sheet (16b, 4bpp-ish texel data) |
| 0x79D8 | 256 | the limb sheet (16b) |
| 0x7AE0 | 64 | a small detail texture |
| 0x76C8 | 32 | palette data (four 16-color costume rows follow each other) |
| 0x7500 | 32 | second palette block |
| 0x7B28 | 80 | series emblem sprite (4bpp 16x10) |
| 0x7C78 | 384 | stock icon sprite (32x24) |
| 0x2D0..0xB6C | - | MObjSub records, the material table |

The MObjSub records hold `fmt`, `siz`, the texture and palette chain words, UV
scale/translate and the material colors. **Their exact layout in the dumped file is not
reliable ground truth**: the port's reloc loader rewrites chain slots in place with tokens at
load time (`port/bridge/lbreloc_bridge.cpp`), so a post-load dump shows resolved tokens where
the ROM file had chain words, and reading a chain word out of that image returns a neighbour's
token. The `MObjSub` C layout itself is in `decomp/src/sys/objtypes.h` (0x78 bytes in the port)
and the byte-swap fixups in `port/bridge/lbreloc_byteswap.cpp` (`portFixupMObjSub`) document
each field's width.

To get the authoritative mapping of material -> body part, use the runtime texture log
(`SSB64_TEX_FIXUP_LOG=1`, which prints `fmt/siz/first16` per texture actually drawn) together
with the hi-res miss dump (section 3.1), which gives the decoded image per material.

### "No clothes" is a concrete list

Fox's clothing is not separate objects with a flag to turn off: `dFoxMain_hiddenparts` has only
four rows and hides whole joints, not materials. The clothes are parts of the same meshes drawn
with the same shared materials. What would have to change:

1. the torso shell and the two arm chains (the jersey and sleeves),
2. the boot shells on the shins and feet,
3. the glove shells on the hands,
4. the head shell (helmet) and the ear shapes,
and for the dog look: floppy ears and a thin blue collar ring.

There is no data-only switch for this. The realistic options are:

- **Option A (implemented here):** keep Fox's geometry and recolor it so the clothes read as
  the same brindle fur, with white on the chest, muzzle and paws. Silhouette stays Fox's.
- **Option B (the real answer):** edit the meshes in Blender through the +EXTRA
  export/edit/import pipeline (section 5): delete the boot/glove/jersey shells, reshape the
  ears, add the collar.

## 3. Fur recolor: how it is done

Two mechanisms are available in the port, and the design uses both for different parts.

### 3.1 Hi-res texture substitution (implemented: the Shiva pack)

The port's hi-res hook (`port/hires/`) replaces any texture the renderer uploads, keyed by
`<CRC32-IEEE of decoded RGBA8>#<fmt>#<siz>`. A pack is a folder of PNGs under
`<app-data>/mods/` (or a `.zip`). The `.o2r` is untouched: the pack overrides what it draws.

1. Run the game once with the port menu CVar `gHiResTextures.DumpMissRgba = 1`
   (`SSB64_PORT_MENU_SET="Dump Unmatched (native key)=1@100"`). Every unmatched texture is
   written to `hires_miss_dump/` as `miss#<crc>#<fmt>#<siz>_<w>x<h>.bmp` + `.rgba`, named with
   the exact lookup key.
2. Pick the Fox entries (the ones that appear in a Fox-only match and not in other fighters'
   matches), recolor them, save as PNG under `mods/Shiva/` keeping the `#<crc>#<fmt>#<siz>` part
   of the name. The prefix and a trailing `_<anything>` are free-form.
3. Drop the folder in `<app-data>/mods/`.

The pack is generated by `tools/shiva/shiva_pack.py <miss_dump_dir> <mods_dir> [keys.txt]`:
it recolors the dumped textures into the coat colors read off the photo (sand `#C6A474`, tan
`#A67E52`, brindle `#4A3626`, white markings `#EEECE6`, collar `#205CA8`), drawing brindle
stripes from a deterministic band function and painting the white chest/muzzle/paw regions
and the collar band over the largest (body) sheet.

Verified in this checkout:
- A single-texture pack loads (`HiResPack: scanned ... 1 indexed`) and is substituted
  (`1 hits` in a 2600-frame Fox-vs-Kirby match).
- The 52-texture pack (Fox-only textures, `keys.txt` = the set that appears in a Fox match
  and not in Mario's or Kirby's) loads and gets **23 hits** in a 1500-frame match.
- The VS character-select panel is the clearest in-game view: with the pack, Fox's head is
  brindle-brown and his torso tan where the stock textures are white/grey (A/B frames
  captured on the :99 display).

Limits: a hi-res pack substitutes textures, it cannot remove geometry, and the stock shorts
still read green because their material is shared with other fighters and was excluded from
the Fox-only set. Costume palettes are not recolored yet (the four costume rows at 0x76C8).

### 3.2 Palette and MObjSub edits (not implemented)

The palette data at 0x76C8 is four 16-color rows, one per costume; the costume index picks
the row (`mobj->palette_id`, read in `decomp/src/sys/objdisplay.c`). Editing a row changes
every part drawn with that costume. This has **not** been verified yet: the exact row -> MObjSub
mapping has to be read at runtime (the loaded image has chain slots replaced by tokens), and
the row is shared by several materials.

### 3.3 Head shape, ears and collar

Ears: the ear joints (index 2, joint id 2) point at a display list. Floppy ears would be a
short flattened display list at that joint, or a rotated ear joint. The collar is a thin ring
around the neck joint with a blue MObjSub. Both are geometry changes (Option B above); the
pack's collar band is only a painted stripe.

## 4. Build plan

| Step | Work | Risk | Status |
|---|---|---|---|
| 1 | Recolor pack (Fox's textures) under `mods/Shiva/`, generated by `tools/shiva/shiva_pack.py` | Low: no code, no archive change | done (pack + script; costume palettes open) |
| 2 | Register Shiva as fkind 0x61, Fox clone, same main file 313, descriptor name "Shiva" | Low: mirrors the Rio pattern, needs the id coordinated | not done |
| 3 | CSS row + portrait + results name | Medium: CSS tables are hand-maintained arrays | not done |
| 4 | Kirby hat, crowd chant, announcer | Low: descriptor fields | not done |
| 5 | Geometry pass in Blender: remove boots/gloves/jersey shells, reshape ears, add collar | High: needs the +EXTRA toolchain and a real main.bin export | not done |

## 5. Model authoring reference (Smash Remix +EXTRA)

The +EXTRA project at `/srv/apps/smashremix-rio/` documents the workflow for a main.bin /
character.bin pair: `extra_characters/<Name>/config.yaml` says "export this folder, edit it in
Blender, import", with `offsets.main` / `offsets.character` locating the file tables,
`definitions.base_character` naming the clone parent, and `files` listing the shared files.
`rio-model/make_rio.py` shows the Blender-side edits (texture recolor in place, deleting a hat
mesh, adding new geometry parented to a joint by vertex group). For Shiva the same pipeline
would be: export Fox's main file, edit the meshes in Blender with `make_shiva.py`, import.

## 6. Verified

- Fox main file 313 decoded: DObjDesc joint tree (base 0x2938, stride 0x2C, 28 rows) and the
  texture/palette offsets (section 2).
- Fox's attributes live at 0x46C of file 209 (located by the `1.0f, 90.0f` pair followed by
  the walk lengths).
- The Shiva pack (52 textures) loads under a throwaway `SHIP_HOME` and recolors Fox in game:
  23 texture hits in a match and a visibly brindle/tan CSS figure.
- The N64 / matching build is untouched: no decomp source, ROM, `.o2r` or deployed listing edit. The
  only repository files written are this document and `tools/shiva/shiva_pack.py`.
