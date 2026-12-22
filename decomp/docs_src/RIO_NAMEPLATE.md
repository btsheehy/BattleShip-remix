# Rio's CSS nameplate (fkind 0x61)

Rio has no nameplate of his own in the stock Smash Remix ROM, so his entry in `kRemixCssNameOffset`
(`port/remix/remix_css_data.h`) points at a 72x16 IA8 nameplate appended to `MNPlayersCommon`.

## Which file the table indexes

`kRemixCssNameOffset` is a byte offset into **`reloc_menus/MNPlayersCommon`** (`llMNPlayersCommonFileID`,
file id 0x11), the sprite file with every fighter's name plate. Its consumers are
`mnPlayersVSMakeRemixNameAndEmblem` (`mnplayersvs.c`), `mnPlayers1PGameMakeRemixNameAndEmblem`,
`mnPlayers1PTrainingMakeRemixNameAndEmblem` and `mnPlayers1PBonusMakeRemixNameAndEmblem`; each reads it
from the matching file array slot that holds file 0x11 (`sMNPlayersVSFiles[0]`, `sMNPlayers1PGameFiles[0]`,
`sMNPlayers1PTrainingFiles[0]`, `sMNPlayers1PBonusFiles[0]`). A table offset of 0 means "draw nothing".

## Nameplate layout

Stock name plates are `Sprite` -> `Bitmap` -> IA8 texture:

```
Sprite (68 bytes)   width/height = the drawn size (e.g. 47x16 for MARIO), bmheight = height,
                    bmfmt = 3 (G_IM_FMT_IA), bmsiz = 1 (G_IM_SIZ_8b), bitmap = chain slot
Bitmap (16 bytes)   width = the drawn width, width_img = the texture stride (multiple of 8),
                    actualHeight = 16, buf = chain slot
IA8 texture         width_img * height bytes, one byte per texel (4-bit intensity | 4-bit alpha),
                    N64 odd-row TMEM XOR4 swizzle (swap the 4-byte halves of each 8-byte group)
```

The `Sprite` sits `0x10` bytes into its region, the `Bitmap` right after the texture it describes (so
`sprite + 0x44`), and the texture before that. `Bitmap.buf` and `Sprite.bitmap` are reloc-chain slots, a
u32 word `[31:16] = next slot (word offset)`, `[15:0] = target (word offset)`, `0xFFFF` ending the chain.
`lbRelocLoadAndRelocFile` (`decomp/src/lb/lbreloc.c`; the port: `port/bridge/lbreloc_bridge.cpp`)
overwrites each slot with a token that `PORT_RESOLVE` turns back into a pointer.

`lbCommonMakeSObjForGObj` runs `portFixupSprite` / `portFixupBitmapArray` / `portFixupSpriteBitmapData` on
the sprite before drawing it: the last one restores the N64 BE byte order of the texels and undoes the
odd-row swizzle.

## What was added

`tools/apply_rio_nameplate.py` appends after the stock payload (`0x28008`), in the same member:

```
0x28030  Rio Sprite 72x16, bitmap -> 0x28074
0x28074  Bitmap 72x72 (width_img 72), buf -> 0x28088
0x28088  IA8 texture 72x16 = 0x480 bytes (from assets/rio/nameplate_72x16.png)
0x28508  end of payload
```

The internal chain gained two entries: the last stock slot (`0x9FFF`, which ended the chain) keeps its
target and now points at `0x28064` (the Sprite's `bitmap` slot) -> `0x2807C` (the Bitmap's `buf`) ->
`0x28088` (the texture). Every stock chain target is unchanged.

The tool is idempotent (a member already longer than `0x28030` is left alone) and is wired into
`ExtractAssets` next to `apply_rio_portrait.py` in `CMakeLists.txt`, so every re-extraction re-applies it.

`kRemixCssNameOffset[0x61] = 0x28030`.

## The other per-character entries of Rio

| Table | Value | Why |
|---|---|---|
| `kRemixCssLogoOffset` | `0x45D8` (generic Smash emblem) | Rio's `+EXTRA` build renders no `series_logo` for him, so there is no Rio logo to point at; 0x45D8 is the generic emblem most Remix fighters use, not Mario's. |
| `kRemixCssAnnounceFgm` | `0x2BA` | Rio's own `config.yaml` assigns the announcer sound `7FFE`, which comes out as FGM 0x2BA. |
| `kRemixCssCircleSize` | `1.5f` | Link-clone build; LINK is 1.5. |
| `kRemixCssSelectionAction` | `0x10001` | LINK's demo status (the generic stand). |
| `kRemixCssPortraitId` | `0x3` | No consumer in the port; kept in range. |

## Verified

- `frame_200.png` of the VS CSS with the cursor on Rio's slot: the P1 panel shows "RIO" where it showed
  "MARIO", and the emblem is the generic one instead of Mario's.
- `python3 tools/apply_rio_nameplate.py build/BattleShip-Remix.o2r` twice: the second run leaves the member.
- Unit tests: `run_remix_mode_tests`, 8580 checks, 0 failed.
