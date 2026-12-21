/**
 * mnremixcss.c - Smash Remix character select grid shared by the VS, 1P, training and bonus screens
 * (src/CharacterSelect.asm, data from port/remix/remix_css_data.h): 3 rows x 10 columns of 24x24 cells holding the
 * Remix character ids, which equal port fkinds.
 */

#if defined(PORT) && defined(REGION_REMIX)

#include <ssb_types.h>
#include <ft/ftdef.h>
#include "remix/remix_css_data.h"
#include "mn/mnplayers/mnremixcss.h"
#include "mn/mnplayers/mnremixvariants.h"

#define MNREMIX_CSS_GRID_LEFT (REMIX_CSS_START_VISUAL + REMIX_CSS_START_X)
#define MNREMIX_CSS_GRID_TOP (REMIX_CSS_START_VISUAL + REMIX_CSS_START_Y)
#define MNREMIX_CSS_GRID_WIDTH (REMIX_CSS_PORTRAIT_WIDTH * REMIX_CSS_NUM_COLUMNS)
#define MNREMIX_CSS_GRID_HEIGHT (REMIX_CSS_PORTRAIT_HEIGHT * REMIX_CSS_NUM_ROWS)

sb32 mnRemixCssIsExtraRowSlot(s32 slot)
{
    return ((slot >= REMIX_CSS_NUM_GRID_SLOTS) && (slot < REMIX_CSS_NUM_SLOTS)) ? TRUE : FALSE;
}

f32 mnRemixCssCellX(s32 slot)
{
    if (mnRemixCssIsExtraRowSlot(slot) != FALSE)
    {
        return (f32)(REMIX_CSS_EXTRA_ROW_X + (REMIX_CSS_PORTRAIT_WIDTH * (slot - REMIX_CSS_NUM_GRID_SLOTS)));
    }
    return (f32)(MNREMIX_CSS_GRID_LEFT + (REMIX_CSS_PORTRAIT_WIDTH * (slot % REMIX_CSS_NUM_COLUMNS)));
}

f32 mnRemixCssCellY(s32 slot)
{
    if (mnRemixCssIsExtraRowSlot(slot) != FALSE)
    {
        return (f32)REMIX_CSS_EXTRA_ROW_Y;
    }
    return (f32)(MNREMIX_CSS_GRID_TOP + (REMIX_CSS_PORTRAIT_HEIGHT * (slot / REMIX_CSS_NUM_COLUMNS)));
}

/** The slot whose cell contains (pos_x, pos_y), or -1 outside the grid and the extra row. */
s32 mnRemixCssSlotAtPoint(s32 pos_x, s32 pos_y)
{
    s32 col = pos_x - MNREMIX_CSS_GRID_LEFT;
    s32 row = pos_y - MNREMIX_CSS_GRID_TOP;

    if ((pos_y >= REMIX_CSS_EXTRA_ROW_Y) && (pos_y < (REMIX_CSS_EXTRA_ROW_Y + REMIX_CSS_PORTRAIT_HEIGHT)))
    {
        s32 extra_col = pos_x - REMIX_CSS_EXTRA_ROW_X;

        if ((extra_col >= 0) && (extra_col < (REMIX_CSS_PORTRAIT_WIDTH * (REMIX_CSS_NUM_SLOTS - REMIX_CSS_NUM_GRID_SLOTS))))
        {
            return REMIX_CSS_NUM_GRID_SLOTS + (extra_col / REMIX_CSS_PORTRAIT_WIDTH);
        }
        return -1;
    }
    if ((col < 0) || (col >= MNREMIX_CSS_GRID_WIDTH) || (row < 0) || (row >= MNREMIX_CSS_GRID_HEIGHT))
    {
        return -1;
    }
    return ((row / REMIX_CSS_PORTRAIT_HEIGHT) * REMIX_CSS_NUM_COLUMNS) + (col / REMIX_CSS_PORTRAIT_WIDTH);
}

s32 mnRemixCssGetFighterKind(s32 slot)
{
    if ((slot < 0) || (slot >= REMIX_CSS_NUM_SLOTS))
    {
        return nFTKindNull;
    }
    return kRemixCssSlotIds[slot];
}

/** The cell of `fkind`; a D-pad variant maps to the cell of the fighter it varies, any other fkind to slot 0. */
s32 mnRemixCssGetPortrait(s32 fkind)
{
    s32 slot, variant_slot;

    for (slot = 0; slot < REMIX_CSS_NUM_SLOTS; slot++)
    {
        if (kRemixCssSlotIds[slot] == fkind)
        {
            return slot;
        }
    }
    for (slot = 0; slot < REMIX_CSS_NUM_SLOTS; slot++)
    {
        for (variant_slot = 1; variant_slot <= MNREMIX_VARIANT_SLOT_COUNT; variant_slot++)
        {
            if (mnRemixVariantLookup(kRemixCssSlotIds[slot], variant_slot) == fkind)
            {
                return slot;
            }
        }
    }
    return 0;
}

/** Demo status the confirmed fighter plays on the character select (Character.selection_action.table, one entry per id). */
s32 mnRemixCssGetSelectionStatus(s32 fkind)
{
    if (((u32)fkind >= REMIX_CSS_NUM_CHARACTERS) || (kRemixCssSelectionAction[fkind] == 0))
    {
        return nFTDemoStatusWin1;
    }
    return (s32)kRemixCssSelectionAction[fkind];
}

/** Scale of the spotlight under the fighter on the character select (Character.css_circle_size.table). */
f32 mnRemixCssGetSpotlightScale(s32 fkind)
{
    if (((u32)fkind >= REMIX_CSS_NUM_CHARACTERS) || (kRemixCssCircleSize[fkind] <= 0.0F))
    {
        return 1.5F;
    }
    return kRemixCssCircleSize[fkind];
}

#endif
