# Hovering Rio on the character select showed Mario's D-pad variants

## Symptom

In the VS character select (scene 16), with P1's token held over Rio's portrait (slot 2, top row
second cell, fkind 0x61 = 97), the D-pad under the panel showed four variant icons, all of the
Mario family. Picking one turned Rio into that variant, and the token then followed the variant,
whose cell is Mario's, so Rio could not be hovered again from there.

## Root cause

- The D-pad variant table (`Character.variants.table`, `REMIX_SYM_Character__variants__table` at
  0x8049C9A0) has one 4-byte row per Remix id, 97 rows for ids 0x00..0x60. Rio is id 0x61, past it:
  his row reads the zeros after the table, so `mnRemixVariantLookup` returned 0 (Mario) for all four
  directions, and Mario is pickable, so the D-pad showed four Mario variants.
- `kRemixRoster` (`port/remix/remix_roster_data.h`) has the same 97 entries and was indexed with
  Rio's fkind in `mnremixcssindicators.c` (variant icons, region flag), `scremixvsdemo.c` and
  `mnplayersvs.c` (12-Character Battle flag and random pick), reading one entry past the array.

## Fix

- `REMIX_ID_COUNT` (0x61) next to `kRemixRoster`: the rows of the Remix per-character tables.
  `REMIX_CSS_NUM_CHARACTERS` stays 98 because the CSS data arrays also cover Rio.
- `mnRemixVariantLookup` rejects a fkind without a table row (returns the fkind itself), so Rio has
  no variants: `mnRemixCssHasDpadVariants` is FALSE, no D-pad is drawn, and a D-pad press changes
  nothing.
- New pure rule `mnRemixCssHasRosterEntry(fkind)` (`mnremixcssrules.c`) is the one bounds test, used
  by the lookup and covered by `tests/remix/test_css_rules.c`.
- `mnRemixCssRosterVariantType(fkind)` guards the three `kRemixRoster[fkind]` reads of the
  indicators (REMIX_VARIANT_NA past the array); the `scremixvsdemo.c` and `mnplayersvs.c` reads use
  `ARRAY_COUNT(kRemixRoster)` checks.

## Verified

Frames of `build/agent-shots/vs/fix_*`: Rio hovered in the VS CSS shows no D-pad, D-pad presses
change nothing, moving off and back still hovers Rio, Mario's D-pad still shows his variants, and the
1P (scene 17) and Training (scene 18) CSS behave the same for Rio.
