# Rio's CSS portrait (fkind 0x61)

Rio has no portrait of his own, so his entry in `kRemixCssPortraitOffset` (`port/remix/remix_css_data.h`)
now points at a 24x24 portrait appended to the Remix portrait sheet.

## Which file the table indexes

`kRemixCssPortraitOffset` is a byte offset into **`reloc_misc/file_2565`**, the Remix portrait sheet
(file id `0xA05`, `REMIX_CSS_PORTRAITS_FILE_ID`), not into `MNPlayersPortraits` (file 19). Every consumer
passes the sheet: `sMNPlayersVSFiles[8]` (`mnplayersvs.c`), `sMNPlayers1PBonusFiles[11]`,
`sMNPlayers1PTrainingFiles[8]`, `sMNPlayers1PGameFiles[11]`, and `REMIX_CSS_PORTRAITS_FILE_ID` directly in
`sc1premixallstarrestportraits.c`. Verified by parsing the sheet at every table offset: all 43 distinct
offsets are a valid `Sprite` with a chained `Bitmap` and texture, and the stock sheet's block structure
below holds for all 92 of its portraits. `MNPlayersPortraits` (file 19) is the *vanilla* CSS portrait set,
indexed by `llMNPlayersPortraits*Sprite` constants and by `mnPlayersVSGetFighterKind`, not by this table.

## Sheet layout

`.o2r` member = 0x40-byte OTR header (`OLER` magic) + REL O header + payload. The payload is the
decompressed ROM file, N64 big-endian:

```
+0x00  u32 file_id
+0x04  u16 reloc_intern_offset (word offset of the internal chain, here 0x204)
+0x06  u16 reloc_extern_offset (0xFFFF = none)
+0x08  u32 num_extern_file_ids
+0x0C  u32 data_size
```

A pointer field in the data is a chain slot, a u32 word `[31:16] = next slot (word offset)`,
`[15:0] = target (word offset)`, `0xFFFF` ending the chain. At load time the N64 code overwrites the slot
with the target address (`lbRelocLoadAndRelocFile`, `decomp/src/lb/lbreloc.c`); the port overwrites it
with a token (`port/bridge/lbreloc_bridge.cpp`, resolved by `PORT_RESOLVE`).

Every portrait of the stock sheet is one block of `0x860` bytes (`B = 0x8 + i*0x860`, `i = 0..91`):

```
+0x000  RGBA16 texture 32x32 = 0x800 bytes   (TMEM odd-row XOR4 swizzle)
+0x800  Bitmap  16 bytes   width=32 width_img=32 s=0 t=0 buf -> B  actualHeight=32 LUToffset=0
+0x810  Sprite  68 bytes   (see below)       bitmap -> B+0x800
+0x854  12 bytes padding (zero)
```

Sprite fields of a stock portrait: `x=0 y=0 width=32 height=32 scalex=scaley=1.0 expx=expy=0
attr=0x220 zdepth=0x1234 rgba=FFFFFFFF startTLUT=0 nTLUT=0 LUT=0 istart=0 istep=1 nbitmaps=1
ndisplist=36 bmheight=32 bmHreal=32 bmfmt=0 (RGBA) bmsiz=2 (16b) rsp_dl=0 rsp_dl_next=0
frac_s=frac_t=0`. The game adds `MNREMIX_CSS_TOKEN_FLASH_DELTA` (`0x860`, `mnremixcsstoken.h`) to the
offset for the white flash image, so the portrait after each one is its flash.

Verified against all 92 blocks: each `bitmap.buf` chain target equals its block base, each
`sprite.bitmap` chain target equals its `Bitmap`, every texture is exactly `0x800` bytes before its
`Bitmap`, and every sprite has the same fields.

## Struct layouts (from `decomp/include/PR/sp.h`, PORT branch)

`Bitmap`, 16 bytes: `0x00 s16 width`, `0x02 s16 width_img`, `0x04 s16 s`, `0x06 s16 t`,
`0x08 u32 buf` (chain slot), `0x0C s16 actualHeight`, `0x0E s16 LUToffset`.

`Sprite`, 68 bytes: `0x00 s16 x`, `0x02 s16 y`, `0x04 s16 width`, `0x06 s16 height`,
`0x08 f32 scalex`, `0x0C f32 scaley`, `0x10 s16 expx`, `0x12 s16 expy`, `0x14 u16 attr`,
`0x16 s16 zdepth`, `0x18 u8 red`, `0x19 green`, `0x1A blue`, `0x1B alpha`, `0x1C s16 startTLUT`,
`0x1E s16 nTLUT`, `0x20 u32 LUT` (chain slot), `0x24 s16 istart`, `0x26 s16 istep`,
`0x28 s16 nbitmaps`, `0x2A s16 ndisplist`, `0x2C s16 bmheight`, `0x2E s16 bmHreal`,
`0x30 u8 bmfmt`, `0x31 u8 bmsiz`, `0x34 u32 bitmap` (chain slot), `0x38 u32 rsp_dl`,
`0x3C u32 rsp_dl_next`, `0x40 s16 frac_s`, `0x42 s16 frac_t`.

## What was added

Appended after the stock payload (`0x30AA8`), in the same file `reloc_misc/file_2565`:

```
0x30AA8  Rio Sprite 24x24, bitmap -> 0x30AEC
0x30AEC  Bitmap 24x24, buf -> 0x30AFC
0x30AFC  texture 24x24 RGBA16 = 0x480 bytes
0x31308  Rio flash Sprite (0x30AA8 + 0x860), bitmap -> 0x3134C
0x3134C  Bitmap 24x24, buf -> 0x3135C
0x3135C  flash texture (white, same alpha)
0x317E0  end of payload
```

The chain gained four entries (186 -> 190): the sheet's last stock entry now continues to
`0x30ADC` (Rio Sprite's `bitmap` slot) -> `0x30AEC+8` (Bitmap `buf`) -> `0x31308+0x34` (flash Sprite's
`bitmap`) -> `0x3134C+8` (flash Bitmap `buf`), ending at `0x3135C`. Only that last entry's `next` word
changed (two bytes); every stock chain target is unchanged.

`kRemixCssPortraitOffset[0x61]` is `0x30AA8`.

## Verified

- Every stock chain target unchanged; stock payload differs in 2 bytes only.
- The new Sprite/Bitmap/texture parse like the stock ones (fields above, `buf`/`bitmap` chain targets).
- The port's pass2 display-list scan (`scan_display_lists` in `lbreloc_byteswap.cpp`) finds the same
  fixup regions (none) in the stock and the extended payload, so the appended texture is left alone
  and the chain walk's texture fixup cannot mistake the new chain words for a `G_SETTIMG`.
- All other `.o2r` members are byte-identical after the rewrite.

## Where the portrait is drawn

Rio is slot 30 of `kRemixCssSlotIds`, the one slot past the 3x10 Remix grid. A 4th grid row is not
possible: row 4 starts at y 116 and the player panel cards start at y 126, 10 units later, while a
cell is 24 units tall and its token needs the whole cell to be hit. So the port adds one extra row
under the grid with a single entry, in the first grid column:

| Constant | Value | Meaning |
|---|---|---|
| `REMIX_CSS_NUM_GRID_SLOTS` | 30 | the 3x10 cells of the Remix asm |
| `REMIX_CSS_EXTRA_ROW_X` | 39 | left edge of the extra row (`START_VISUAL + START_X`) |
| `REMIX_CSS_EXTRA_ROW_Y` | 104 | top edge of the extra row |
| `REMIX_CSS_NUM_SLOTS` | 31 | 30 grid slots + Rio |
| `REMIX_CSS_BOOKEND_BONUS_PORTRAIT` | 32 | `REMIX_CSS_NUM_SLOTS + 1` |
| `REMIX_CSS_BOOKEND_RANDOM_PORTRAIT` | 33 | `REMIX_CSS_NUM_SLOTS + 2` |

The bookend portrait numbers move from 30 and 31 to 32 and 33: with Rio at 30 the old numbers named
her cell, so the two bookends slid to grid columns instead of their own (`mnRemixCssSlideRulesColumn`).
The port keeps the Remix asm's numbering in `MNREMIX_CSS_BONUS_BOOKEND_SLOT` /
`MNREMIX_CSS_RANDOM_BOOKEND_SLOT` and `MNREMIX_CSS_TOKEN_BONUS_SLOT` /
`MNREMIX_CSS_TOKEN_RANDOM_SLOT`, all updated to the new numbers.

The extra row is port-only: every function that reads it is in a file guarded by
`#if defined(PORT) && defined(REGION_REMIX)` (`mnremixcss.c`, `mnremixcsstokenrules.c`,
`mnremixcsssliderules.c`, `mnplayersvs.c`), and with `REGION_REMIX` unset the N64 path still draws
slots 0..29 only.

## Verification

Frames of the VS character select (scene 16) on `DISPLAY=:99`, captured by the smoke-test harness
and inspected as images:

- `build/agent-shots/vs/grid_before/frame_100.png`, `frame_160.png`, `frame_195.png` (before the
  change): 3 rows of 10 portraits at (39, 44), the bonus and Random bookends tall at the left and
  right, the four player cards from y 126. No 4th row.
- `build/agent-shots/vs/css1p_before/frame_120.png` (1P CSS, scene 17) and
  `build/agent-shots/vs/training_before/frame_120.png` (Training CSS, scene 18): the same 3x10 grid,
  which the extra row also applies to since they share `mnRemixCssCellX/Y`.
- `build/agent-shots/vs/rio_check/frame_120.png`..`frame_500.png` (an earlier session): the VS CSS
  with the Remix panels; the bookends were drawn inside the grid area, the bug the renumbering fixes.
- `build/agent-shots/vs/final_460.png` (after the change): the grid is unchanged cell by cell except
  for the idle animation phase of the portraits (e.g. Ness, `slot 12`), the bookends sit at their own
  x (24 and 279), and the extra row occupies the band between the grid (ends at y 116) and the panel
  cards (start at y 126).

What the frames do **not** show: Rio's portrait. The archive the build runs against
(`build/BattleShip-Remix.o2r`, staged by the POST_BUILD step from the ROM extraction) holds
`reloc_misc/file_2565` with a payload of exactly `0x30AA8` bytes, so the sprite table entry at
`0x30AA8` is past its end: the Rio portrait GObj is created at (39, 104) but its sprite has no bitmap
(the port resolves the `bitmap` token to NULL), so nothing is drawn. The `BattleShip-Remix.o2r` in the
repository root does carry the appended portrait (payload `0x317E0` bytes, Rio's Sprite at `0x30AA8`
parsing as 24x24 with `bitmap` -> `0x30AEC` and `buf` -> `0x30AFC`), but it is a runtime copy that the
build overwrites and the constraints of this task forbid editing archives. The cell is in place and
will show the portrait as soon as the sheet with Rio's entry is the one the game loads.
