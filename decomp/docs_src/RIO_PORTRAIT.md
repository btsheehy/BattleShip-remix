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
