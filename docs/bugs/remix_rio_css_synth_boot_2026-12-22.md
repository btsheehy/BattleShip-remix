# Rio on the character select: boot crash of a synth fighter past the Remix roster

## Symptom

With Rio (a Link clone, fkind 0x61, registered by `registerRioFighter` in
`port/remix/remix_roster.cpp`) in a CSS slot, booting the VS character select crashed with a
SIGSEGV right after `before parts setup fkind=97`. The crash moved from one consumer to the next as
each was fixed, each one indexing a table with Rio's fkind or reading a NULL motion array:

1. `ftRemixSonicClassicSwapMenuMotion` / the anim file lookup in `ftMainSetStatus`:
   `fp->data->submotion` was NULL and the opening status read `submotion[motion_id]`.
2. `ftMainSetStatus`'s special-status branch: `port_fighter_special_descs(0x61)` was NULL, and the
   branch indexes the table.
3. `ftRemixMainGetAnimFileID` (`ft/ftremix/ftremixmain.c`): a captured GObj whose struct reads as
   Marina sent Rio's fkind into the Marina thrown-file switch.
4. `ftRemixTwelveCBDefeatedSwapMotion` (`ft/ftremix/ftremixtwelvecbdefeated.c`): the
   `defeated_array` row lookup is a Remix RAM table with rows for ids 0..0x60, and it also indexed
   the pose array by player -1 (a CSS preview fighter has no port).

## Root cause

Rio is past the Remix roster (0x00..0x60). Every table the Remix code indexes by character id, and
every motion/file table of the Remix blob, has no row for 0x61, and the clone's `FTData` pointed at
Link's arrays while its own motion counts were 0.

## Fix

- `decomp/src/ft/ftport.c` (`ftPortSetSynthFields`): a synth with no main or menu motion array of
  its own no longer dereferences NULL in `ftMainSetStatus`. (The first fix gave it an owned empty
  array; that left motion ids from 1 up reading past the array and crashed on hover/confirm, see
  `remix_rio_css_hover_crash_2026-12-22.md`. A spec with no rows now keeps the parent's arrays and
  counts.)
- `decomp/src/ft/ftremix/ftremixmain.c`: the Marina thrown-file hook runs only for a roster victim.
- `decomp/src/ft/ftremix/ftremixtwelvecbdefeated.c`: no row and no port means no defeated pose.
- `decomp/src/mn/mnplayers/mnplayersvs.c`: `kRemixRoster` is only read for a roster id.
- `port/remix/remix_roster.cpp`: Rio's descriptor carries Link's special descs (he uses Link's
  special routines) instead of NULL.
- `decomp/src/ft/fttypes.h`: `FT_REMIX_LAST_ROSTER_ID` (0x60) names the roster bound for these checks.

## Verified

VS CSS (scene 16) with Rio in slot 2, three consecutive runs of 900 frames: no CRASH line, the
"before parts setup fkind=97" line present, 18 Rio log lines per run
(`build/agent-shots/vs/rio_css*`). The portrait itself is still missing: see
`decomp/docs_src/RIO_PORTRAIT.md`.
