#ifndef _MNVSRESULTSSPOTRULES_H_
#define _MNVSRESULTSSPOTRULES_H_

#ifdef PORT

/**
 * Row of the results screen position tables for a player (mnVSResultsGetSpot, 0x80133810). Ints only, so the headless unit
 * tests (tests/remix) can run it.
 *
 * The original indexes `aheads` (sp+0x40) with place - ahead_count. In a team battle the players of the losing team share
 * place 1 with two or more players ahead, so the index is negative and the N64 reads the end of `places` (sp+0x2C, five
 * words), which sits right below it. Both tables are one array here so that read stays defined
 * (docs/bugs/vsresults_team_spot_oob_2026-11-30.md).
 *
 * @param place Place of the player, 0 is the winner.
 * @param ahead_count Players with a better place.
 * @param place_count Players that share the place, the player included.
 * @return Row of the position tables.
 */
extern int mnVSResultsSpotRulesGet(int place, int ahead_count, int place_count);

#endif /* PORT */

#endif
