# Rio's Break the Targets / Board the Platforms stage: Peach's Castle with no targets

## Symptom

Rio (fkind 0x61, the port fighter past the Remix roster) on the Bonus 1 (Break the Targets) or Bonus 2 (Board the
Platforms) practice CSS played Peach's Castle with no targets or platforms. The 1P game put him there too.

## Root cause

The bonus stage of a fighter comes from `Character.BTT_TABLE` / `BTP_TABLE` (`sc1PBonusRemixGetDefaultStageId`,
read from the Remix RAM image) and from `REMIX_BTT_TABLE` / `REMIX_BTP_TABLE` in the Remix 1P path
(`sc1PBonusRemixGetBattleGkind`). Those tables have one row per Remix id, `REMIX_ID_COUNT` (0x61) rows, 0x00..0x60.
Rio's row 0x61 is past them, and the bytes there are 0. A stage id of 0 is a real stage (Peach's Castle), not the
0xFF "no stage" marker, so `sc1PBonusRemixGetBattleGkind` returned 0 and `sc1PBonusStageGetGkind` used it as the
battle gkind. `sc1PBonusStageGetTarget` then indexed the vanilla target table with `gkind - nGRKindBonus1Start` =
0 - 18, a negative index, and made no targets. The same read hit the `[0 - 19]` row of the bumper table for Board
the Platforms.

`SinglePlayerModes.icon_offset_table` has the same 0x61 rows: Rio's entry read the next word of the image
(0x27BDFF98, a code word) as an icon offset.

## Fix

- `sc1pbonusremixrules.c`: new rule `sc1PBonusRemixDefaultStageOfFighter(table_value, fkind, remix_id_count,
  is_platforms)`. A fighter at or past `remix_id_count` gets `SC1PBONUS_REMIX_ADDED_FIGHTER_BTT_STAGE` (82,
  BTT_STG1) or `..._BTP_STAGE` (102, BTP_POLY), the generic added-fighter stages, which are the rows 0x5A and 0x60
  of the tables; a fighter with a row keeps its table value.
- `sc1pbonusremix.c`: `sc1PBonusRemixGetDefaultStageId` and the Remix 1P branch of `sc1PBonusRemixGetBattleGkind`
  go through that rule with `REMIX_ID_COUNT`; `sc1PBonusRemixGetIconOffset` returns 0 for a fkind without a row.
- `sc1pbonusstage.c`: `sc1PBonusStageGetTarget` and `sc1PBonusStageGetBumperOffsets` no longer index the vanilla
  tables outside their ranges (the target one returns NULL outside every bonus range, and `sc1PBonusStageMakeTargets`
  skips the stage; the bumper one returns FALSE and `sc1PBonusStageMakeBumpers` skips it).
- `sc1PBonusRemixGetRecord` already bounds-checks `fkind` against `GMCOMMON_FIGHTERS_SAVE_NUM` (97), and
  `sc1PBonusStageWriteBackup` / `mnPlayers1PBonusGetBestTime` / `mnPlayers1PBonusGetBestTaskCount` /
  `mnPlayers1PBonusCheckBonusComplete` return early for Rio, so the save records needed no change.

## Verification

- `run_remix_mode_tests`: 8593 checks, 0 failed (13 new checks of the rule).
- Bonus 1 practice CSS, Rio picked: before the fix `[ground] InitGroundData scene=53 gkind=0` (Peach's Castle),
  after it `gkind=82` (BTT_STG1) with the target-test stage and its 10 targets drawn.
- Bonus 2 practice CSS, Rio picked: before `gkind=0`, after `gkind=102` (BTP_POLY) with its platforms.
- 1P path (`SSB64_START_SCENE=52 SSB64_SPGAME_STAGE=3 SSB64_SPGAME_FKIND=97`): the bonus stage loads `gkind=82`;
  after the bonus the chain goes to Peach's Castle, exactly like the same run with Link (the normal 1P order).
