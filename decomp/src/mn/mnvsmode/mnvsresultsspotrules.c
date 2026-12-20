#ifdef PORT

#include "mn/mnvsmode/mnvsresultsspotrules.h"

#define MNVSRESULTS_SPOT_PLACES_NUM 5

int mnVSResultsSpotRulesGet(int place, int ahead_count, int place_count)
{
    /* The N64 stack order: places, then aheads */
    static const int words[] = { 0, 0, 1, 1, 1, 0, 0, 1, 1 };

    return place + words[MNVSRESULTS_SPOT_PLACES_NUM + place - ahead_count] + words[place_count];
}

#endif /* PORT */
