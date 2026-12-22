/**
 * sc1premixintro.c - per-fighter data of the 1P title card, see sc1premixintro.h.
 */

#if defined(PORT) && defined(REGION_REMIX)

#include "remix/remix_css_data.h"
#include "remix/remix_ram_image.h"
#include "remix/remix_roster_data.h"
#include "remix/remix_symbols.h"
#include "sc/sc1pmode/sc1premixintro.h"
#include "sc/sc1pmode/sc1pintrorules.h"

/* fighter_registry.h is a C++ header of the port (port/fighter_registry.h), so its C accessor is declared here. */
extern int port_fighter_parent_fkind(int fkind);

#define SC1PREMIX_INTRO_NAME_HEADER 0x10
#define SC1PREMIX_INTRO_NAME_WIDTH_MARINA 0x2A
#define SC1PREMIX_INTRO_NAME_WIDTH_BANJO 0x22
#define SC1PREMIX_INTRO_NAME_WIDTH_CRASH 0x23

/**
 * Row of the Remix per-fighter tables that a fighter reads: its own for a Remix id (0x00..0x60), its parent's for a
 * fighter past them (Rio, 0x61, a Link clone). The tables have no row for Rio, so indexing them with his kind would
 * read past their end.
 */
static s32 sc1PRemixIntroTableFkind(s32 fkind)
{
    return sc1PIntroRulesTableFkind(fkind, port_fighter_parent_fkind(fkind), REMIX_ID_COUNT);
}

/**
 * Name texture offset of a fighter that has no row in the Remix name table (Rio), or -1 to read the table.
 * kRemixIntroNameOffset holds the Sprite offsets appended to the names file by tools/apply_rio_name.py.
 */
static s32 sc1PRemixIntroExtraNameOffset(s32 fkind)
{
    s32 index = sc1PIntroRulesExtraNameIndex(fkind, REMIX_INTRO_NAME_OFFSET_FIRST, REMIX_INTRO_NAME_OFFSET_COUNT);

    return (index < 0) ? -1 : (s32)kRemixIntroNameOffset[index];
}

s32 sc1PRemixIntroPreviewKind(s32 fkind)
{
    return (s32)remix_ram_image_read_word(REMIX_SYM_Character__singleplayer_vs_preview__table + (sc1PRemixIntroTableFkind(fkind) * 4));
}

intptr_t sc1PRemixIntroNameOffset(s32 fkind)
{
    s32 extra_offset = sc1PRemixIntroExtraNameOffset(fkind);

    if (extra_offset >= 0)
    {
        return (intptr_t)extra_offset + SC1PREMIX_INTRO_NAME_HEADER;
    }
    return (intptr_t)remix_ram_image_read_word(REMIX_SYM_SinglePlayer__name_texture_table + (sc1PRemixIntroTableFkind(fkind) * 4)) + SC1PREMIX_INTRO_NAME_HEADER;
}

sb32 sc1PRemixIntroNameIsInCardFile(s32 fkind)
{
    return ((fkind == REMIX_ID_METAL) || (fkind == REMIX_ID_GDONKEY) || (fkind == REMIX_ID_BOSS)) ? TRUE : FALSE;
}

s32 sc1PRemixIntroNameWidth(s32 fkind)
{
    switch (fkind)
    {
    case REMIX_ID_MARINA:
        return SC1PREMIX_INTRO_NAME_WIDTH_MARINA;

    case REMIX_ID_BANJO:
        return SC1PREMIX_INTRO_NAME_WIDTH_BANJO;

    case REMIX_ID_CRASH:
        return SC1PREMIX_INTRO_NAME_WIDTH_CRASH;

    default:
        return 0;
    }
}

u32 sc1PRemixIntroAnnounceCall(s32 fkind)
{
    return remix_ram_image_read_half(REMIX_SYM_CharacterSelect__fgm_table + (sc1PRemixIntroTableFkind(fkind) * 2));
}

u32 sc1PRemixIntroNameDelay(s32 fkind)
{
    return remix_ram_image_read_word(REMIX_SYM_SinglePlayer__name_delay_table + (sc1PRemixIntroTableFkind(fkind) * 4));
}

#endif
