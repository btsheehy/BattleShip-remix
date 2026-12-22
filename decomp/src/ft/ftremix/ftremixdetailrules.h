#ifndef _FTREMIXDETAILRULES_H_
#define _FTREMIXDETAILRULES_H_

#if defined(PORT) && defined(REGION_REMIX)

/*
 * Pure rules of the fighter model detail pick (Costumes.asm force_hi_lo_poly_), so the headless unit tests
 * (tests/remix) can run them. Only int.
 *
 * The game asks for the low-detail model when three or more fighters are on screen (scVSBattle, scAutoDemo,
 * scExplain). A fighter whose model was authored with a single detail level has no low-detail art: its main file
 * still carries the low-detail part tree of the fighter it was cloned from (Rio, a Link clone built with one
 * model, shipped Link's low-poly head, blonde hair under Rio's helmet). Such a fighter always uses the
 * high-detail model instead.
 */

/** Detail a fighter actually uses: the requested detail, unless it is low and the fighter has no low-detail model. */
extern int ftRemixDetailRulesPick(int detail, int has_low_detail, int detail_high, int detail_low);

#endif

#endif
