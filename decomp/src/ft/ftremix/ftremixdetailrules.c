/**
 * ftremixdetailrules.c - pure rules of the fighter model detail pick, see ftremixdetailrules.h.
 */

#if defined(PORT) && defined(REGION_REMIX)

#include "ft/ftremix/ftremixdetailrules.h"

/** Detail a fighter actually uses: the requested detail, unless it is low and the fighter has no low-detail model. */
int ftRemixDetailRulesPick(int detail, int has_low_detail, int detail_high, int detail_low)
{
    if ((detail == detail_low) && !has_low_detail)
    {
        return detail_high;
    }
    return detail;
}

#endif
