/**
 * test_detail_rules.c - unit tests of the fighter model detail rules (ft/ftremix/ftremixdetailrules.c): a fighter with no
 * low-detail art of its own stays on the high-detail model (Rio, docs/bugs/remix_rio_low_detail_head_2026-12-24.md).
 */

#include "test_check.h"

#include "ft/ftremix/ftremixdetailrules.h"

/* The game's detail values (decomp/src/ft/ftdef.h FTPartsLevelDetail). */
#define DETAIL_HIGH 1
#define DETAIL_LOW 2

static void testLowDetailIsKeptWhenTheFighterHasLowDetailArt(void)
{
    CHECK_EQ(DETAIL_LOW, ftRemixDetailRulesPick(DETAIL_LOW, 1, DETAIL_HIGH, DETAIL_LOW));
}

static void testLowDetailFallsBackToHighWithoutLowDetailArt(void)
{
    CHECK_EQ(DETAIL_HIGH, ftRemixDetailRulesPick(DETAIL_LOW, 0, DETAIL_HIGH, DETAIL_LOW));
}

static void testHighDetailIsNeverChanged(void)
{
    CHECK_EQ(DETAIL_HIGH, ftRemixDetailRulesPick(DETAIL_HIGH, 1, DETAIL_HIGH, DETAIL_LOW));
    CHECK_EQ(DETAIL_HIGH, ftRemixDetailRulesPick(DETAIL_HIGH, 0, DETAIL_HIGH, DETAIL_LOW));
}

static void testUnknownDetailIsPassedThrough(void)
{
    CHECK_EQ(0, ftRemixDetailRulesPick(0, 0, DETAIL_HIGH, DETAIL_LOW));
    CHECK_EQ(7, ftRemixDetailRulesPick(7, 1, DETAIL_HIGH, DETAIL_LOW));
}

void remixTestDetailRules(void)
{
    printf("fighter model detail rules\n");
    RUN_TEST(testLowDetailIsKeptWhenTheFighterHasLowDetailArt);
    RUN_TEST(testLowDetailFallsBackToHighWithoutLowDetailArt);
    RUN_TEST(testHighDetailIsNeverChanged);
    RUN_TEST(testUnknownDetailIsPassedThrough);
}
