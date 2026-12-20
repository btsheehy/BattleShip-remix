#ifndef _SC1PREMIXMODERULES_H_
#define _SC1PREMIXMODERULES_H_

#if defined(PORT) && defined(REGION_REMIX)

/*
 * Rules of the Remix 1P modes that need no game state (SinglePlayerModes.asm bonus2_css_2_1p), kept apart so the headless
 * unit tests (tests/remix) run them.
 */

/**
 * Whether the Bonus 2 CSS of a Remix 1P mode hands over to the 1P game instead of the bonus stage: Bonus 3, Multi-Man, Cruel
 * Multi-Man and the Home-Run Contest. Remix 1P and All-Star use the 1P CSS and never reach the Bonus 2 CSS; the standard
 * bonus stages keep their own flow.
 *
 * @param mode Mode id (SC1PREMIX_MODE_*).
 * @return Non-zero when the Bonus 2 CSS starts the 1P game.
 */
extern int sc1PRemixModeLeavesBonusCSSFor1P(int mode);

/**
 * Whether the 1P game of the mode runs on the asm screen 0x77 (Global.screen.REMIX_MODES): SinglePlayerModes.asm
 * _initial_screen_set stores it for every Remix 1P mode but Remix 1P, so Bonus 3, Multi-Man, Cruel Multi-Man, All-Star and the
 * Home-Run Contest. The port runs these on the 1P game scene, so a check of that screen becomes the scene plus this rule.
 *
 * @param mode Mode id (SC1PREMIX_MODE_*).
 * @return Non-zero for the modes of the screen 0x77.
 */
extern int sc1PRemixModeRunsOnRemixModesScreen(int mode);

/**
 * Whether the crowd cheer that opens a Bonus stage or a 1P game run stays silent (Training.asm skip_crowd_cheer_._bonus):
 * the "skip start cheer" toggle must be 2 (Training and Bonus), and the run must be Bonus 3, the Home-Run Contest or a
 * Bonus practice entered from the Bonus 1/2 CSS. Runs of the 1P game itself keep the cheer.
 *
 * @param toggle_value Value of the skip start cheer toggle (0 off, 1 Training only, 2 Training and Bonus).
 * @param mode Mode id (SC1PREMIX_MODE_*).
 * @param is_bonus_practice Non-zero when the previous screen was the Bonus 1 or Bonus 2 CSS.
 * @return Non-zero when the cheer is skipped.
 */
extern int sc1PRemixModeSkipsBonusStartCheer(int toggle_value, int mode, int is_bonus_practice);

/**
 * Times the RNG is stepped when a mode leaves the Bonus 2 CSS, so the polygon fighters of the first match differ between runs:
 * one to 64 steps by the frame count of the screen.
 *
 * @param frame_count Frames the CSS ran.
 * @return Steps to run, 1 to 64.
 */
extern unsigned int sc1PRemixModeSeedAdvanceCount(unsigned int frame_count);

/**
 * KOs of a Multi-Man run: the enemy KOs the player scored. The count never stops, because the asm flag read by
 * multiman_ko_count_stop (player_ko) is never written as 1; is_player_ko only records the player KO for diagnostics.
 */
typedef struct SC1PRemixMultimanKos
{
    int kos;
    int is_player_ko;
} SC1PRemixMultimanKos;

/**
 * Whether a battle slot is the Master Hand fight (Practice_1P.asm prevent_masterhand_softlock_): the asm matches the halfword
 * player type + fighter kind against 0x010C (CPU and Boss), so a stale slot of another port type is never taken as the boss.
 *
 * @param pkind Player kind of the slot (nFTPlayerKind*).
 * @param fkind Fighter kind of the slot.
 * @return Non-zero when the slot is a CPU player with the Master Hand fighter kind.
 */
extern int sc1PRemixSlotIsCpuMasterHand(int pkind, int fkind);

/**
 * Whether the defeat of a Master Hand wins the stage (camera, wallpaper and end of the match). Only the enemy of the 1P
 * final stage does; the sequence reads the final stage wallpaper, so any other Master Hand loses a stock instead.
 *
 * @param is_1p_game Non-zero in a 1P Game match.
 * @param is_boss_stage Non-zero on the 1P final stage.
 * @param is_enemy Non-zero when the Master Hand is an enemy of the stage.
 * @return Non-zero when the defeat ends the stage.
 */
extern int sc1PRemixMasterHandEndsStage(int is_1p_game, int is_boss_stage, int is_enemy);

/**
 * Whether the mode is one of the horde modes (Multi-Man and Cruel Multi-Man), which fight endless Fighting Polygons in the
 * Duel Zone with one stock, no items and no team attack.
 *
 * @param mode Mode id (SC1PREMIX_MODE_*).
 */
extern int sc1PRemixModeIsMultiman(int mode);

/**
 * Knockback ratio (the "handicap" of the 1P setup) of the polygons of a horde mode: easy for Multi-Man, very hard for Cruel.
 *
 * @param mode Mode id (SC1PREMIX_MODE_*).
 * @return The ratio, or 0 when the mode keeps the stage value.
 */
extern int sc1PRemixModeEnemyHandicap(int mode);

/**
 * Knockback ratio the player takes: raised in Cruel Multi-Man only.
 *
 * @param mode Mode id (SC1PREMIX_MODE_*).
 * @return The ratio, or 0 when the mode keeps the default.
 */
extern int sc1PRemixModeHumanHandicap(int mode);

/**
 * Whether a horde run that ended starts over: the reset button restarts the run, any other end (the player KO'd) goes back to
 * the character select (_end_match_screen).
 *
 * @param is_reset Non-zero when the run ended by the reset button.
 */
extern int sc1PRemixMultimanRestartsRun(int is_reset);

/** Starts a run with no KOs and the player alive. */
extern void sc1PRemixMultimanKosReset(SC1PRemixMultimanKos *counter);

/** Counts one enemy KO, whether or not the player was KO'd (multiman_ko_count_stop never stops the count). */
extern void sc1PRemixMultimanKosAddEnemy(SC1PRemixMultimanKos *counter);

/** Records that the player was KO'd; it does not stop the KO count. */
extern void sc1PRemixMultimanKosSetPlayerKo(SC1PRemixMultimanKos *counter);

/**
 * Vertical position of the Multi-Man HUD (SinglePlayerModes.asm, draw icons): the polygon icon, the "x" and the counter sit at the
 * top-left; only the Dragon King HUD setting "always" (1) moves them to the bottom, 212 for the "x" and the counter, 214 for the icon.
 *
 * @param dragon_king_hud Toggles.entry_dragon_king_hud.
 * @param polygon_y Receives the Y of the polygon icon.
 * @param cross_y Receives the Y of the "x" sprite.
 * @param counter_y Receives the Y of the counter text.
 */
extern void sc1PRemixMultimanHudY(int dragon_king_hud, float *polygon_y, float *cross_y, float *counter_y);

/**
 * Whether a cursor move on the 1P menu adds the 8 extra frames of repeat wait (SinglePlayerMenus.asm fix_cursor_wrap_ only widens
 * the vanilla compares): going down, when the cursor lands on the last button; going up, when it lands on the first. A wrap to the
 * other end adds nothing.
 *
 * @param step 1 for a move down, -1 for a move up.
 * @param option Button the cursor landed on, after the wrap.
 * @param last Index of the last button of the page.
 * @return Non-zero when the extra wait is added.
 */
extern int sc1PRemixModeMenuAddsEdgeWait(int step, int option, int last);

#endif

#endif
