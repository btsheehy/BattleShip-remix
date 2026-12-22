# Hovering Rio on the character select crashed the game (uninitialized synth FTData + empty motion arrays)

## Symptom

In the VS character select (scene 16), moving P1's token onto Rio's portrait (slot 2, top row
second cell, fkind 0x61 = 97) crashed the game. In the Sunshine session
(`battleship-remix-rio`, same binary and archive as `build/`) the log ended in:

```
SSB64: !!!! CRASH SIGSEGV fault_addr=0x55300000003
SSB64: ---- registers ----
SSB64: pc=0x55f4ae3fc0a7 lr=0x0 sp=0x7f9ec08d6ba0 fp=0x100
SSB64: x0=0x55f4dfe4dc60 x1=0x55f4dfe4e1e0 x2=0x0 x3=0x55300000000 x4=0x0 x5=0x55f4dfc99b7e
SSB64: ---- main-thread backtrace (fault context) ----
/mnt/sg-8/game-library/native/battleship-remix-rio/BattleShip-Remix(ftMainUpdateMotionEventsAll+0x167) [0x55f4ae3fc0a7]
SSB64: ---- end backtrace ----
```

The crash is heap-dependent: a normal run often survives because the fresh heap page happens to be
zero. Running the same script with glibc's malloc fill makes it deterministic:

```
MALLOC_PERTURB_=170 .claude/skills/remix-smoke-tests/scripts/css.sh <input> rio_perturb 400
```

```
SSB64: ftManagerMakeFighter - begin fkind=97
SSB64: ftManagerMakeFighter - before parts setup fkind=97 commonparts=0x555d471e9260 setup_parts=0x555d471e8f18
SSB64: !!!! CRASH SIGSEGV fault_addr=0x0
SSB64: ---- registers ----
SSB64: pc=0x555d370480a7 lr=0x0 sp=0x7f5d844f4b10 fp=0x100
SSB64: x0=0x555d4718c510 x1=0x555d471f11c0 x2=0x0 x3=0x5555555555555555 x4=0x0 x5=0x555d46fb052e
SSB64: ---- main-thread backtrace (fault context) ----
./BattleShip-Remix(ftMainUpdateMotionEventsAll+0x167) [0x555d370480a7]
SSB64: ---- end backtrace ----
```

The faulting instruction (`ftMainUpdateMotionEventsAll+0x167`, `movzbl 0x3(%rcx),%ebx`) reads the
opcode of `fp->motion_scripts[0][0].p_script`. `%rcx` (`x3`) is `0x5555555555555555` (the malloc
fill), i.e. a pointer never written by the game.

Reproduction input (VS CSS, P1 cursor from (40,170) to (52,50), which puts the token's hit point
`cursor + (12,-10) + (10,9)` on slot 2, then holds for several seconds):

```
60 89 0 - 0 80
95 97 0 - 80 0
120 700 0 -
```

The same script also crashed the selection path (pressing A at frame 140 to confirm Rio) in both
normal and perturbed runs, this time in `lbCommonAddFighterPartsFigatree+0x21` with `x0=0` and
`fault_addr=0x8`.

## Root cause

`port_fighter_synth_ft_create` (`decomp/src/ft/ftport.c`) builds a synth's `FTData` by copying its
parent's and overriding the fields in the spec. Two defects combined for Rio (a Link clone whose
spec has no motion rows of its own):

1. **`PortSynthFtOwned` was `malloc`'d without being zeroed.** Its `file_slots[9]` array backs
   `p_file_main`, `p_file_mainmotion`, `p_file_submotion`, `p_file_model`, ... Rio's
   `file_mainmotion_id` / `file_submotion_id` are 0, so `ftManagerSetupFilesKind` never wrote
   `*p_file_mainmotion` / `*p_file_submotion`. `ftMainSetStatus` for an opening/demo status
   (`status_struct == NULL`, statuses `0x10000..0x1000E`) computes
   `event_file_head = *fp->data->p_file_submotion` and stores `motion_desc->offset + event_file_head`
   in `fp->motion_scripts[0][0].p_script`. With a fresh heap page this happened to be 0; with
   stale heap (the Sunshine session, or `MALLOC_PERTURB_`) it was a garbage pointer such as
   `0x55300000000` or `0x5555555555555555`, and `ftMainUpdateMotionEventsAll` dereferenced it.
   The hover preview runs opening status `0x10000` (`nFTDemoStatusNull`), which is why **hovering**
   Rio crashed.

2. **`ftPortSetSynthFields` gave a spec with zero motion counts an owned one-row zeroed
   `mainmotion`/`submotion` array with count 0.** `ftMainSetStatus` indexes those arrays with the
   status' motion id:
   - hover status `0x10000` has motion 0, reads the zeroed row and then the uninitialized
     `p_file_submotion` (defect 1);
   - confirming Rio (A) plays `kRemixCssSelectionAction[0x61] = 0x10003` (`nFTDemoStatusWin3`),
     motion id 3, which read `submotion[3]`, three rows past the one-row array. The heap bytes
     there decoded as `anim_file_id = 1128738098` (`0x43472D32`), `anim_desc = 0x61`, taking the
     figatree path into `lbCommonAddFighterPartsFigatree` with garbage data.

   It also made `ftManagerPortSetupSynthFileSizes` compute `file_anim_size = 0` for Rio (no rows to
   size), so his per-fighter figatree heap was 0 and the `ftMainSetStatus` overflow check had
   nothing to compare against.

3. While verifying with a cold `reloc_sizes.cache`, the size recursion
   (`lbRelocGetExternBytesNum` in `port/bridge/lbreloc_bridge.cpp`) did not apply the Rio extern
   file-id remap (6891 -> 5455, 6893 -> 5457) that the real load path already applied: every boot
   logged 81 `lbReloc bridge: invalid file_id 6893/6891` errors and cached `lbRelocGetFileSize(5456)`
   as `33024` instead of `168336`, so Rio's figatree heap was sized too small.

## Fix

- `decomp/src/ft/ftport.c`:
  - `port_fighter_synth_ft_create` zeroes the allocated `PortSynthFtOwned` before copying the parent
    `FTData`, so unused `file_slots[]` are NULL instead of heap garbage.
  - `ftPortSetSynthFields` only installs an owned motion array when the spec has rows for it.
    With no rows, the parent's `mainmotion`/`submotion`, counts and count pointer (already copied
    by `owned->data = *parent`) stay, so Rio runs Link's motion rows like any other Link clone.
    Empty owning arrays (count 0) are no longer created.
  - `port_fighter_synth_fill_parent_files` also copies the parent's `file_mainmotion_id` (Link's
    `0xE0`), matching the Remix `define_character` row of the Link-family clones.
- `decomp/src/ft/ftmain.c` (`ftMainSetStatus`, PORT only):
  - the synth motion-array fallback now covers an empty `submotion` array as well as an empty
    `mainmotion` array, bounds-checks the parent's counts, and sets `motion_id = -1` when neither
    parent array has the row, instead of indexing past the array. This keeps any future synth with
    empty arrays safe. It does not run for Rio any more (his FTData now has Link's arrays).
- `port/bridge/lbreloc_bridge.cpp` (`lbRelocGetExternBytesNum`): apply `portRelocRemapFileId` to
  extern dependency ids in the sizing path too, as the real load path already does.

## Verification

All runs on `DISPLAY=:99` with `SDL_VIDEODRIVER=x11` from `build/`, with the extended portrait sheet
in `build/BattleShip-Remix.o2r` (5487 entries, `reloc_misc/file_2565` 0x31830 bytes, data_size
0x317E0):

- Before the fix, with `MALLOC_PERTURB_=170`, the hover input crashed at frame 91 in
  `ftMainUpdateMotionEventsAll+0x167` (`x3=0x5555555555555555`). The A-confirm input crashed at
  frame ~125 in `lbCommonAddFighterPartsFigatree+0x21` (`x0=0`).
- After the fix:
  - Hover script, `MALLOC_PERTURB_=170`, cold size cache: `rc=0`, 0 CRASH lines, 0
    `invalid file_id` lines, 0 `figatree overflow` lines; `ftManagerMakeFighter - begin fkind=97`
    followed by `return fkind=97` and frames 90..500 captured showing Rio in P1's preview panel.
  - A-confirm script (A at 140, START at 180, A at 260), with and without `MALLOC_PERTURB_=170`:
    `rc=0`, 0 CRASH, Rio plays his demo animation in the P1 panel.
  - 30-cell sweep script hovering every grid slot (0..29) under `MALLOC_PERTURB_=170`: `rc=0`,
    0 CRASH, all 30 previews drawn (Marina, Rio, Luigi, Mario, DK, Link, Samus, Captain Falcon,
    GND, Sonic, Sheik, Falco, Jigglypuff, Pikachu, Fox, Kirby, Yoshi, Ness, Young Link, Dedede,
    Goemon, Crash, Wario, Peach, Bowser, Wolf, Conker, Mewtwo, Marth, Banjo), 32 fighters created,
    0 `invalid file_id`, 0 `figatree overflow`.
  - Normal run hover held 900 frames: `rc=0`, 0 CRASH, 0 invalid, 0 overflow.
  - VS match with Rio (`vs.sh 97,0 none.txt rio_match4 360`): `rc=0`, 0 CRASH, frames show Rio on
    Dream Land.
  - `cmake --build build --target run_remix_mode_tests -j 4`: `8580 checks, 0 failed`.

## Related

- `docs/bugs/remix_rio_css_synth_boot_2026-12-22.md` (the boot crashes fixed before this one).
- `decomp/docs_src/RIO_PORTRAIT.md` (the extended portrait sheet).
