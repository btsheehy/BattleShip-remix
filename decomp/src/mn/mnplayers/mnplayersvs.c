
#include <ft/fighter.h>
#include <if/interface.h>
#include <mn/menu.h>
#include <sc/scene.h>
#include <sys/video.h>
#include <sys/rdp.h>
#include <reloc_data.h>
#include <mn/mncommon/mnremixtimeouts.h>
#include <sys/audio.h>
extern void *func_800269C0_275C0(u16 id);
extern void func_80026738_27338(void *arg0);
extern void func_800266A0_272A0(void);
#ifdef PORT
extern char *getenv(const char *name);
extern int atoi(const char *str);
extern float port_widescreen_clip_x_scale(void);
#include "fighter_registry.h"
#endif
#ifdef REGION_REMIX
#include "remix/remix_css_data.h"
#include "remix/remix_roster_data.h"
#include "gm/gmremixmenumusic.h"
#include "mn/mnplayers/mnremixsonicclassic.h"
#include "mn/mnplayers/mnremixteams.h"
#include "mn/mnplayers/mnremixteamsrules.h"
#include "gm/gmremixmode.h"
#include "gm/gmremixspawnsetup.h"
#include "gm/gmremixstamina.h"
#include "gm/gmremixtwelvecb.h"
#include "gm/gmremixtwelvecbhud.h"
#include "gm/gmremixtoggle.h"
#include "gm/gmremixstockmode.h"
#include "gm/gmremixstockmoderules.h"
#include "gm/gmremixpanel.h"
#include "mn/mnplayers/mnremixcostumes.h"
#include "mn/mnplayers/mnremixcssbonus.h"
#include "ft/ftremix/ftremixdpadmenu.h"
#include "mn/mnplayers/mnremixcssindicators.h"
#include "sc/sc1pmode/sc1ptrainingremix.h"
#include "mn/mnplayers/mnremixcssmode.h"
#include "mn/mnplayers/mnremixtagteamcss.h"
#include "mn/mnmaps/mnremixstagerandom.h"
#include "mn/mnplayers/mnremixcssrandom.h"
#include "mn/mnplayers/mnremixcssslide.h"
#include "mn/mnplayers/mnremixcsstoken.h"
#include "mn/mnplayers/mnremixcssafk.h"
#include "mn/mnplayers/mnremixcsstokenrules.h"
#include "mn/mnplayers/mnremixstockrangerules.h"
#include "mn/mnplayers/mnremixcssrules.h"
#include "mn/mnplayers/mnremixcpulevel.h"
#include "mn/mnplayers/mnremixcpulevelrules.h"
#include "mn/mnplayers/mnremixgoalpicker.h"
#include "mn/mnplayers/mnremixgoalrules.h"
#include "mn/mnplayers/mnremixvariants.h"
#include "mn/mnplayers/mnremixtwelvecbcustom.h"
#include "mn/mnplayers/mnremixtwelvecbcustomlegend.h"
#include "mn/mnplayers/mnremixtwelvecbdkmode.h"
#include "mn/mnplayers/mnremixtwelvecblayout.h"
#include "mn/mnplayers/mnremixtwelvecbstockmanual.h"
#include "ft/ftremix/ftremixtwelvecbdefeated.h"
#include "ft/ftremix/ftremixpartimage.h"
#include "mn/mnplayers/mnremixcsspanelmenu.h"
#include "mn/mnplayers/mnremixcsstextlayers.h"
#include "if/ifremixsprite.h"
#include <string.h>
#include "remix/remix_debug.h"
#include "remix/remix_hud_text.h"
#include "mn/mnplayers/mnremixcss.h"
#include "mn/mnvsmode/mnremixvsstamina.h"
#include "mn/mnvsmode/mnremixvsmode.h"
#define MNPLAYERSVS_GET_TEAM_COSTUME(player, fkind, team) mnRemixSonicClassicGetTeamCostume(player, fkind, team)
#define MNPLAYERSVS_TEAM_COLOR(team) mnRemixTeamsGetColor(team)
#define MNPLAYERSVS_TEAM_NEXT(team) mnRemixTeamsRulesNextTeam(team)
#define MNPLAYERSVS_TEAM_PORT_COLOR(team) mnRemixTeamsGetColor(team)
#define MNPLAYERSVS_TEAM_BUTTON_OFFSET(offsets, team) mnRemixTeamsGetButtonOffset(team, offsets)
/* CharacterSelectDebugMenu.asm:2076, 2102: the team button sits 5 pixels right of the vanilla one */
#define MNPLAYERSVS_TEAM_BUTTON_X 39
#else
#define MNPLAYERSVS_GET_TEAM_COSTUME(player, fkind, team) ftParamGetCostumeTeamID(fkind, team)
#define MNPLAYERSVS_TEAM_COLOR(team) (((team) == nSCBattleTeamIDGreen) ? 3 : (team))
#define MNPLAYERSVS_TEAM_NEXT(team) (((team) == nSCBattleTeamIDGreen) ? 0 : (team) + 1)
#define MNPLAYERSVS_TEAM_PORT_COLOR(team) dIFCommonPlayerTeamColorIDs[team]
#define MNPLAYERSVS_TEAM_BUTTON_OFFSET(offsets, team) ((offsets)[team])
#define MNPLAYERSVS_TEAM_BUTTON_X 34
#endif


// // // // // // // // // // // //
//                               //
//       INITIALIZED DATA        //
//                               //
// // // // // // // // // // // //

// 0x8013B3A0
u32 dMNPlayersVSFileIDs[/* */] =
{
	llMNPlayersCommonFileID,
	llMNCommonFileID,
	llFTEmblemSpritesFileID,
	llMNSelectCommonFileID,
	llMNPlayersGameModesFileID,
	llMNPlayersPortraitsFileID,
	llMNPlayersSpotlightFileID
#ifdef PORT
	/* [7] Classic Co-op: difficulty text sprites for the classic-context
	 * selector (same file the 1P CSS loads as its slot 6). */
	, llMNPlayersDifficultyFileID
#endif
#ifdef REGION_REMIX
	/* [8] Remix portrait sheet; the 30 grid portraits are sliced from it. */
	, REMIX_CSS_PORTRAITS_FILE_ID
	/* [9] Results sprites (the 12-Character Battle winner crown), [10] interface digits (its stock cross) */
	, llMNVSResultsFileID
	, llIFCommonDigitsFileID
	/* [11] Remix CSS images (the variant flags and the polygon icon of the 12-Character Battle portraits) */
	, REMIX_CSS_IMAGES_FILE_ID
#endif
};

// 0x8013B3BC
Lights1 dMNPlayersVSLights11 = gdSPDefLights1(0x20, 0x20, 0x20, 0xFF, 0xFF, 0xFF, 0x14, 0x14, 0x14);

// 0x8013B3D8
Lights1 dMNPlayersVSLights12 = gdSPDefLights1(0x20, 0x20, 0x20, 0xFF, 0xFF, 0xFF, 0x00, 0xEC, 0x00);

// // // // // // // // // // // //
//                               //
//   GLOBAL / STATIC VARIABLES   //
//                               //
// // // // // // // // // // // //

#if defined(PORT) && defined(REGION_REMIX)
/** Offset of the header sprite in the game modes file (0x12): the Free-for-all or Team Battle one, or the one of the Remix mode (hook 0x80134430). */
static intptr_t mnPlayersVSGetModeHeaderOffset(intptr_t vanilla_offset)
{
	return mnRemixCssModeTitleOffset(vanilla_offset);
}

/**
 * Panel position of a player (TwelveCharBattle.asm change_2p_panel_position_): in the 12-Character Battle the second player's
 * panel takes the place of the fourth, 3 panels (69 units each) to the right of the first.
 */
static s32 mnPlayersVSGetPanelIndex(s32 player)
{
	if ((player == 1) && (gmRemixTwelveCBIsActive() != FALSE))
	{
		return 3;
	}
	return player;
}
#else
#define mnPlayersVSGetPanelIndex(player) (player)
#endif

#if defined(PORT) && defined(REGION_REMIX)
static void mnPlayersVSTagTeamWriteSlot(s32 player);
static void mnPlayersVSTagTeamRefreshQueue(s32 player);
static s32 mnPlayersVSGetTagTeamStockCount(s32 player);
#endif

// 0x8013BA80
s32 sMNPlayersVSPad0x8013BA80;

// 0x8013BA88
MNPlayersSlotVS sMNPlayersVSSlots[GMCOMMON_PLAYERS_MAX];

// 0x8013BD78 - stock/time select
GObj *sMNPlayersVSGameRuleGObj;

// 0x8013BD7C
s32 sMNPlayersVSTimeValue;

// 0x8013BD80
s32 sMNPlayersVSStockValue;

// 0x8013BD84
s32 sMNPlayersVSPad0x8013BD84[2];

// 0x8013BD90 - -1 if no controller plugged in; due to a bug, random positive value if plugged in
s32 sMNPlayersVSControllerOrders[GMCOMMON_PLAYERS_MAX];

// 0x8013BDA0 when start is pressed when ready to fight, timer counts down to delay leaving CSS
s32 sMNPlayersVSStartProceedWait;

// 0x8013BDA4;
sb32 sMNPlayersVSIsStart;

// 0x8013BDA8
sb32 sMNPlayersVSIsTeamBattle;

// 0x8013BDAC
sb32 sMNPlayersVSGameRule;

// 0x8013BDB0 title gobj
GObj *sMNPlayersVSGameModeGObj;

// 0x8013BDB4
s32 sMNPlayersVSPuckGlowColor;

// 0x8013BDB8
sb32 sMNPlayersVSIsPuckGlowIncreasing;

// 0x8013BDBC
u16 sMNPlayersVSFighterMask;

// 0x8013BDC0
s32 sMNPlayersVSPad0x8013BDC0;

// 0x8013BDC4 looping timer that helps determine blink rate of Press Start (and Ready to Fight?)
s32 sMNPlayersVSReadyBlinkWait;

// 0x8013BDC8 - run mnPlayersVSInitPlayers if FALSE; otherwise run mnPlayersVSResetPlayers if TRUE
sb32 sMNPlayersVSIsResetPlayers;

// 0x8013BDCC frames elapsed on CSS
s32 sMNPlayersVSTotalTimeTics;

// 0x8013BDD0 frames to wait until exiting the CSS
s32 sMNPlayersVSReturnTic;

// 0x8013BDD4
s32 sMNPlayersVSPad0x8013BDD4[180];

// 0x8013C0A8
/* Bumped from 7 in vanilla. CE-registered synthetic fighters (Crash via
 * TestCharacterCrash) add per-character anim loads on top of vanilla
 * preview loads; the small vanilla cap was overflowing once the user
 * cycled past one synth + a few vanilla previews, tripping the
 * "Force Status Buffer is full !!" panic loop. */
LBFileNode sMNPlayersVSForceStatusBuffer[64];

// 0x8013C0E0
/* Bumped from 120 in vanilla. CE-registered synthetic fighters (Crash)
 * add file_main + extern-deps loads on top of the 12 vanilla previews;
 * the original cap was sized to fit only vanilla content. */
LBFileNode sMNPlayersVSStatusBuffer[256];

// 0x8013C4A0
void *sMNPlayersVSFiles[ARRAY_COUNT(dMNPlayersVSFileIDs)];

// // // // // // // // // // // //
//                               //
//           FUNCTIONS           //
//                               //
// // // // // // // // // // // //

// 0x80131B20
void mnPlayersVSFuncLights(Gfx **dls)
{
	gSPSetGeometryMode(dls[0]++, G_LIGHTING);
	ftDisplayLightsDrawReflect(dls, scSubsysFighterGetLightAngleX(), scSubsysFighterGetLightAngleY());
}

// 0x80131B78
s32 mnPlayersVSGetShade(s32 player)
{
	sb32 is_shade_used[GMCOMMON_PLAYERS_MAX];
	s32 i;

	if (sMNPlayersVSIsTeamBattle == FALSE)
	{
		return 0;
	}
	for (i = 0; i < ARRAY_COUNT(is_shade_used); i++)
	{
		is_shade_used[i] = FALSE;
	}
	if (sMNPlayersVSIsTeamBattle == TRUE)
	{
		for (i = 0; i < ARRAY_COUNT(sMNPlayersVSSlots); i++)
		{
			if (player != i)
			{
				if ((sMNPlayersVSSlots[player].fkind == sMNPlayersVSSlots[i].fkind) && (sMNPlayersVSSlots[player].team == sMNPlayersVSSlots[i].team))
				{
					is_shade_used[sMNPlayersVSSlots[i].shade] = TRUE;
				}
			}
		}
		for (i = 0; i < ARRAY_COUNT(is_shade_used); i++)
		{
			if (is_shade_used[i] == FALSE)
			{
				return i;
			}
		}
	}
	// WARNING: Undefined behavior. If sMNPlayersVSIsTeamBattle is FALSE, returned value is indeterminate.
#if defined(AVOID_UB) || defined(PORT)
	else return 0;
#endif
	/* PORT: also covers the case where TeamBattle is TRUE but every shade
	 * slot is already taken — the original would fall off with an
	 * indeterminate return. */
	return 0;
}

/* ftport.c points costume_row at dFTParamCostumeIDs[fkind], which is past the end of the table for
 * synthetic fkinds (>= nFTKindEnumCount), so they always take costume 0 instead of reading it. Under REGION_REMIX the
 * ids come from Character.default_costume.table. */
s32 mnPlayersVSGetCostumeCommonID(s32 fkind, s32 color)
{
#ifndef REGION_REMIX
	if (fkind >= nFTKindEnumCount)
	{
		return 0;
	}
#endif
	return ftParamGetCostumeCommonID(fkind, color);
}

// 0x80131C74
void mnPlayersVSSelectFighterPuck(s32 player, s32 select_button)
{
	s32 held_player = sMNPlayersVSSlots[player].held_player, costume;

	if (select_button != nMNPlayersSelectButtonA)
	{
		costume = mnPlayersVSGetCostumeCommonID(sMNPlayersVSSlots[held_player].fkind, select_button);

#ifndef REGION_REMIX
		if (mnPlayersVSCheckCostumeUsed(sMNPlayersVSSlots[held_player].fkind, held_player, costume))
		{
			func_800269C0_275C0(nSYAudioFGMMenuDenied);
			return;
		}
#endif
		sMNPlayersVSSlots[held_player].shade = mnPlayersVSGetShade(held_player);
		sMNPlayersVSSlots[held_player].costume = costume;
		ftParamInitAllParts(sMNPlayersVSSlots[held_player].player, costume, sMNPlayersVSSlots[held_player].shade);
	}
	sMNPlayersVSSlots[held_player].is_selected = TRUE;

	mnPlayersVSUpdateCursorPlacementPriorities(player, held_player);

	sMNPlayersVSSlots[held_player].holder_player = GMCOMMON_PLAYERS_MAX;
	sMNPlayersVSSlots[player].cursor_status = nMNPlayersCursorStatusHover;

	mnPlayersVSUpdateCursor(sMNPlayersVSSlots[player].cursor, player, sMNPlayersVSSlots[player].cursor_status);

	sMNPlayersVSSlots[player].held_player = -1;
	sMNPlayersVSSlots[held_player].is_fighter_selected = TRUE;

	mnPlayersVSAnnounceFighter(player, held_player);

	if ((mnPlayersVSCheckHandicap() != FALSE) || (sMNPlayersVSSlots[held_player].pkind == nFTPlayerKindCom))
	{
		mnPlayersVSUpdateHandicapLevel(held_player);
	}
	mnPlayersVSMakePortraitFlash(held_player);
#if defined(PORT) && defined(REGION_REMIX)
	mnPlayersVSTagTeamWriteSlot(held_player);
#endif
}

// 0x80131DC4
f32 mnPlayersVSGetNextPortraitX(s32 portrait, f32 current_pos_x)
{
	f32 portrait_pos_x[/* */] =
	{
		25.0F, 70.0F, 115.0F, 160.0F, 205.0F, 250.0F,
		25.0F, 70.0F, 115.0F, 160.0F, 205.0F, 250.0F
	};

	f32	portrait_vel[/* */] =
	{
		1.9F, 3.9F, 7.8F, -7.8F, -3.8F, -1.8F,
		1.8F, 3.8F, 7.8F, -7.8F, -3.8F, -1.8F
	};

	if (current_pos_x == portrait_pos_x[portrait])
	{
		return -1.0F;
	}
	else if (portrait_pos_x[portrait] < current_pos_x)
	{
		return ((current_pos_x + portrait_vel[portrait]) <= portrait_pos_x[portrait]) ?
		portrait_pos_x[portrait] :
		current_pos_x + portrait_vel[portrait];
	}
	else return ((current_pos_x + portrait_vel[portrait]) >= portrait_pos_x[portrait]) ?
	portrait_pos_x[portrait] :
	current_pos_x + portrait_vel[portrait];
}

// 0x80131ED8
sb32 mnPlayersVSCheckFighterCrossed(s32 fkind)
{
	return FALSE;
}

// 0x80131EE4
void mnPlayersVSPortraitProcUpdate(GObj *gobj)
{
	f32 new_pos_x;
	SObj *sobj = SObjGetStruct(gobj);

	new_pos_x =	mnPlayersVSGetNextPortraitX(gobj->user_data.s, sobj->pos.x);

	if (new_pos_x != -1.0F)
	{
		sobj->pos.x = new_pos_x;

		if (sobj->next != NULL)
		{
			sobj->next->pos.x = SObjGetStruct(gobj)->pos.x;
		}
	}
}

// 0x80131F54
void mnPlayersVSSetPortraitWallpaperPosition(SObj *sobj, s32 portrait)
{
	Vec2f pos[/* */] =
	{
		{ -35.0F, 36.0F }, { -35.0F, 36.0F },
		{ -35.0F, 36.0F }, { 310.0F, 36.0F },
		{ 310.0F, 36.0F }, { 310.0F, 36.0F },
		{ -35.0F, 79.0F }, { -35.0F, 79.0F },
		{ -35.0F, 79.0F }, { 310.0F, 79.0F },
		{ 310.0F, 79.0F }, { 310.0F, 79.0F }
	};

	sobj->pos.x = pos[portrait].x;
	sobj->pos.y = pos[portrait].y;
}

// 0x80131FB0
void mnPlayersVSPortraitAddCross(GObj *gobj, s32 portrait)
{
	SObj *sobj = SObjGetStruct(gobj);
	f32 x = sobj->pos.x;
	f32 y = sobj->pos.y;

	sobj = lbCommonMakeSObjForGObj(gobj, lbRelocGetFileData(Sprite*, sMNPlayersVSFiles[5], llMNPlayersPortraitsCrossSprite));

	sobj->pos.x = x + 4.0F;
	sobj->pos.y = y + 12.0F;
	sobj->sprite.attr &= ~SP_FASTCOPY;
	sobj->sprite.attr |= SP_TRANSPARENT;
	sobj->sprite.red = 0xFF;
	sobj->sprite.green = 0x00;
	sobj->sprite.blue = 0x00;
}

// 0x80132044
sb32 mnPlayersVSCheckFighterLocked(s32 fkind)
{
	switch (fkind)
	{
	case nFTKindNess:
		return (sMNPlayersVSFighterMask & (1 << nFTKindNess)) ? FALSE : TRUE;

	case nFTKindPurin:
		return (sMNPlayersVSFighterMask & (1 << nFTKindPurin)) ? FALSE : TRUE;

	case nFTKindCaptain:
		return (sMNPlayersVSFighterMask & (1 << nFTKindCaptain)) ? FALSE : TRUE;

	case nFTKindLuigi:
		return (sMNPlayersVSFighterMask & (1 << nFTKindLuigi)) ? FALSE : TRUE;

	default:
		return FALSE;
	}
}

// 0x8013B4B0
s32 dMNPlayersVSUnknown0x8013B4B0[/* */] =
{
	0xC55252C5,
	0xA6524294,
	0x595252C5,
	0x00000000,
	0x00000000,
	0x00000000,
	0x00000000,
	0x00000000,
	0x00000000
};

// 0x80132110 - Unused?
void func_ovl26_80132110(void)
{
	return;
}

#ifdef REGION_REMIX
/* Remix CSS grid: 3 rows x 10 columns of 24x24 cells, CharacterSelect.asm:3570-3626. */
#define MN_PLAYERS_VS_REMIX_GRID_LEFT (REMIX_CSS_START_VISUAL + REMIX_CSS_START_X)
#define MN_PLAYERS_VS_REMIX_GRID_TOP (REMIX_CSS_START_VISUAL + REMIX_CSS_START_Y)
#define MN_PLAYERS_VS_REMIX_GRID_WIDTH (REMIX_CSS_PORTRAIT_WIDTH * REMIX_CSS_NUM_COLUMNS)
#define MN_PLAYERS_VS_REMIX_GRID_HEIGHT (REMIX_CSS_PORTRAIT_HEIGHT * REMIX_CSS_NUM_ROWS)

f32 mnPlayersVSRemixCellX(s32 slot)
{
	if (slot == MNREMIX_CSS_BONUS_BOOKEND_SLOT)
	{
		return (f32)MNREMIX_CSS_BOOKEND_X;
	}
	if (slot == MNREMIX_CSS_RANDOM_BOOKEND_SLOT)
	{
		return (f32)MNREMIX_CSS_RANDOM_BOOKEND_X;
	}
	return (f32)(MN_PLAYERS_VS_REMIX_GRID_LEFT + (REMIX_CSS_PORTRAIT_WIDTH * (slot % REMIX_CSS_NUM_COLUMNS)));
}

f32 mnPlayersVSRemixCellY(s32 slot)
{
	if ((slot == MNREMIX_CSS_BONUS_BOOKEND_SLOT) || (slot == MNREMIX_CSS_RANDOM_BOOKEND_SLOT))
	{
		return (f32)MNREMIX_CSS_BOOKEND_Y;
	}
	return (f32)(MN_PLAYERS_VS_REMIX_GRID_TOP + (REMIX_CSS_PORTRAIT_HEIGHT * (slot / REMIX_CSS_NUM_COLUMNS)));
}

/* Returns the slot whose cell contains (pos_x, pos_y), or -1 outside the grid. */
s32 mnPlayersVSRemixSlotAtPoint(s32 pos_x, s32 pos_y)
{
	s32 col = pos_x - MN_PLAYERS_VS_REMIX_GRID_LEFT;
	s32 row = pos_y - MN_PLAYERS_VS_REMIX_GRID_TOP;

	if ((col < 0) || (col >= MN_PLAYERS_VS_REMIX_GRID_WIDTH) || (row < 0) || (row >= MN_PLAYERS_VS_REMIX_GRID_HEIGHT))
	{
		return -1;
	}
	return ((row / REMIX_CSS_PORTRAIT_HEIGHT) * REMIX_CSS_NUM_COLUMNS) + (col / REMIX_CSS_PORTRAIT_WIDTH);
}

/* Remix slots store Remix character ids, which equal port fkinds. */
s32 mnPlayersVSRemixGetFighterKind(s32 slot)
{
	if ((slot < 0) || (slot >= REMIX_CSS_NUM_SLOTS))
	{
		return nFTKindNull;
	}
	return kRemixCssSlotIds[slot];
}

/* Inverse of mnPlayersVSRemixGetFighterKind. A D-pad variant maps to the cell of the fighter it varies, a bonus fighter to
 * the bonus bookend (portrait_id_table override BOOKEND_BONUS_PORTRAIT), RANDOM to the Random bookend (BOOKEND_RANDOM_PORTRAIT);
 * other fkinds without a grid cell map to slot 0. */
s32 mnPlayersVSRemixGetPortrait(s32 fkind)
{
	s32 slot, variant_slot;

	if (fkind == REMIX_ID_RANDOM)
	{
		return MNREMIX_CSS_RANDOM_BOOKEND_SLOT;
	}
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
	for (slot = 0; slot < REMIX_CSS_NUM_BONUS_CHARS; slot++)
	{
		if (kRemixCssBonusIds[slot] == fkind)
		{
			return MNREMIX_CSS_BONUS_BOOKEND_SLOT;
		}
	}
	return 0;
}

void mnPlayersVSMakeRemixPortrait(s32 slot)
{
	GObj *gobj;
	SObj *sobj;
	s32 fkind = mnPlayersVSRemixGetFighterKind(slot);

	gobj = gcMakeGObjSPAfter(0, NULL, 18, GOBJ_PRIORITY_DEFAULT);
	gcAddGObjDisplay(gobj, lbCommonDrawSObjAttr, 27, GOBJ_PRIORITY_DEFAULT, ~0);
	gobj->user_data.s = slot;

	sobj = lbCommonMakeSObjForGObj(gobj, lbRelocGetFileData(Sprite*, sMNPlayersVSFiles[8], kRemixCssPortraitOffset[fkind]));
	sobj->pos.x = mnPlayersVSRemixCellX(slot);
	sobj->pos.y = mnPlayersVSRemixCellY(slot);
	sobj->sprite.scalex = REMIX_CSS_PORTRAIT_SCALE;
	sobj->sprite.scaley = REMIX_CSS_PORTRAIT_SCALE;
	sobj->sprite.attr &= ~SP_FASTCOPY;
	sobj->sprite.attr |= SP_TRANSPARENT;
	mnRemixCssSlideAttach(gobj, slot);
}

/* 12-Character Battle CSS (TwelveCharBattle.asm): the character set (0 Default .. 3 Remix) each player shows in his half, and the
 * slot of the portrait each player's token sits on, MNREMIX_TCB_NO_SLOT when none. */
static GObj *sMNPlayersVSTwelveCBPortraitGObjs[MNREMIX_TCB_SLOTS];
static GObj *sMNPlayersVSTwelveCBDefeatedGObjs[MNREMIX_TCB_SLOTS];
static GObj *sMNPlayersVSTwelveCBSetArrowGObjs[4];
static GObj *sMNPlayersVSTwelveCBResetGObj;
static GObj *sMNPlayersVSTwelveCBCrownGObj;
static GObj *sMNPlayersVSTwelveCBCrossGObjs[GMCOMMON_PLAYERS_MAX];
static s32 sMNPlayersVSTwelveCBPortrait[2] = { MNREMIX_TCB_NO_SLOT, MNREMIX_TCB_NO_SLOT };
static s32 sMNPlayersVSTwelveCBStartPortrait[2] = { MNREMIX_TCB_NO_SLOT, MNREMIX_TCB_NO_SLOT };

/** Fighter kind shown by a slot, in the character set of the player that owns it. */
static s32 mnPlayersVSTwelveCBSlotFkind(s32 slot)
{
	s32 owner = mnRemixTwelveCBLayoutOwner(slot);

	return (owner < 0) ? nFTKindNull : mnRemixTwelveCBLayoutFkind(gmRemixTwelveCBGetCssSet(owner), slot);
}

/** Slot the player's token sits on when it holds the fighter, else the player's own portrait of that fighter. */
static s32 mnPlayersVSTwelveCBGetPortrait(s32 player, s32 fkind)
{
	s32 slot = sMNPlayersVSTwelveCBPortrait[player];

	if ((slot != MNREMIX_TCB_NO_SLOT) && (mnPlayersVSTwelveCBSlotFkind(slot) == fkind))
	{
		return slot;
	}
	slot = mnRemixTwelveCBLayoutSlotOfFkind(gmRemixTwelveCBGetCssSet(player), player, fkind);

	return (slot == MNREMIX_TCB_NO_SLOT) ? ((player == 0) ? 0 : MNREMIX_TCB_HALF_COLUMNS) : slot;
}

/** Slide-in of a 12-Character Battle portrait (the asm routine at 0x80131EE4, run by the portrait objects). */
void mnPlayersVSTwelveCBPortraitProcUpdate(GObj *gobj)
{
	SObj *sobj = SObjGetStruct(gobj);

	sobj->pos.x = mnRemixTwelveCBLayoutNextX(gobj->user_data.s, sobj->pos.x);

	if (sobj->next != NULL)
	{
		sobj->next->pos.x = sobj->pos.x; /* the variant indicator rides on the corner of the portrait */
	}
}

/* TwelveCharBattle.asm update_portrait_variant_indicator_ (2237-2346): the Japanese and European flags and the polygon icon
 * (file 0xA06, offsets 0x558, 0x3B8 and 0x13A8) sit on the upper left corner of the portrait; other characters have none. */
#define MNPLAYERSVS_TWELVECB_FLAG_J_OFFSET 0x558
#define MNPLAYERSVS_TWELVECB_FLAG_E_OFFSET 0x3B8
#define MNPLAYERSVS_TWELVECB_ICON_POLYGON_OFFSET 0x13A8
#define MNPLAYERSVS_TWELVECB_FLAG_SCALE 0.5625F

static void mnPlayersVSMakeTwelveCBVariantIndicator(GObj *portrait_gobj, s32 fkind, SObj *portrait_sobj)
{
	u32 offset;
	f32 scale = MNPLAYERSVS_TWELVECB_FLAG_SCALE;
	SObj *sobj;

	switch (((u32)fkind < ARRAY_COUNT(kRemixRoster)) ? kRemixRoster[fkind].variant_type : REMIX_VARIANT_NA)
	{
	case REMIX_VARIANT_J:
		offset = MNPLAYERSVS_TWELVECB_FLAG_J_OFFSET;
		break;

	case REMIX_VARIANT_E:
		offset = MNPLAYERSVS_TWELVECB_FLAG_E_OFFSET;
		break;

	case REMIX_VARIANT_POLYGON:
		offset = MNPLAYERSVS_TWELVECB_ICON_POLYGON_OFFSET;
		scale = 1.0F;
		break;

	default:
		return;
	}
	sobj = lbCommonMakeSObjForGObj(portrait_gobj, lbRelocGetFileData(Sprite*, sMNPlayersVSFiles[11], offset));
	sobj->sprite.attr &= ~SP_FASTCOPY;
	sobj->sprite.attr |= SP_TRANSPARENT;
	sobj->sprite.scalex = scale;
	sobj->sprite.scaley = scale;
	sobj->pos.x = portrait_sobj->pos.x;
	sobj->pos.y = portrait_sobj->pos.y;
}

static void mnPlayersVSMakeTwelveCBPortrait(s32 slot, sb32 is_sliding)
{
	GObj *gobj;
	SObj *sobj;
	s32 fkind = mnPlayersVSTwelveCBSlotFkind(slot);

	gobj = gcMakeGObjSPAfter(0, NULL, 18, GOBJ_PRIORITY_DEFAULT);
	gcAddGObjDisplay(gobj, lbCommonDrawSObjAttr, 27, GOBJ_PRIORITY_DEFAULT, ~0);
	gcAddGObjProcess(gobj, mnPlayersVSTwelveCBPortraitProcUpdate, nGCProcessKindFunc, 1);
	gobj->user_data.s = slot;
	sMNPlayersVSTwelveCBPortraitGObjs[slot] = gobj;

	sobj = lbCommonMakeSObjForGObj(gobj, lbRelocGetFileData(Sprite*, sMNPlayersVSFiles[8], kRemixCssPortraitOffset[fkind]));
	sobj->pos.x = (is_sliding != FALSE) ? mnRemixTwelveCBLayoutStartX(slot) : mnRemixTwelveCBLayoutCellX(slot);
	sobj->pos.y = mnRemixTwelveCBLayoutCellY(slot);
	sobj->sprite.attr &= ~SP_FASTCOPY;
	sobj->sprite.attr |= SP_TRANSPARENT;
	mnPlayersVSMakeTwelveCBVariantIndicator(gobj, fkind, sobj);
}

/* TwelveCharBattle.asm 2788-2855: a defeated portrait is covered by a black rectangle of alpha 0xA0 that follows its slide. */
#define MNPLAYERSVS_TWELVECB_DEFEATED_ALPHA 0xA0

static void mnPlayersVSTwelveCBDefeatedProcDisplay(GObj *gobj)
{
	GObj *portrait_gobj = sMNPlayersVSTwelveCBPortraitGObjs[gobj->user_data.s];
	SObj *portrait_sobj;
	s32 x;
	s32 y;

	if (portrait_gobj == NULL)
	{
		return;
	}
	portrait_sobj = SObjGetStruct(portrait_gobj);
	x = (s32)portrait_sobj->pos.x;
	y = (s32)portrait_sobj->pos.y;

	gDPPipeSync(gSYTaskmanDLHeads[0]++);
	gDPSetCycleType(gSYTaskmanDLHeads[0]++, G_CYC_1CYCLE);
	gDPSetPrimColor(gSYTaskmanDLHeads[0]++, 0, 0, 0x00, 0x00, 0x00, MNPLAYERSVS_TWELVECB_DEFEATED_ALPHA);
	gDPSetCombineLERP(gSYTaskmanDLHeads[0]++, 0, 0, 0, PRIMITIVE, 0, 0, 0, PRIMITIVE, 0, 0, 0, PRIMITIVE, 0, 0, 0, PRIMITIVE);
	gDPSetRenderMode(gSYTaskmanDLHeads[0]++, G_RM_AA_XLU_SURF, G_RM_AA_XLU_SURF2);
	gDPFillRectangle(gSYTaskmanDLHeads[0]++, x, y, x + MNREMIX_TCB_CELL_SIZE, y + MNREMIX_TCB_CELL_SIZE);
	gDPPipeSync(gSYTaskmanDLHeads[0]++);
	lbCommonClearExternSpriteParams();
}

/** Covers the portraits of the characters that have no stocks left. */
static void mnPlayersVSMakeTwelveCBDefeatedMarks(void)
{
	const GMRemixTwelveCBState *state = gmRemixTwelveCBGetState();
	s32 slot;

	if (state == NULL)
	{
		return;
	}
	for (slot = 0; slot < MNREMIX_TCB_SLOTS; slot++)
	{
		GObj *gobj;

		if (gmRemixTwelveCBGetPortraitStocks(state, slot) > 0)
		{
			continue;
		}
		gobj = gcMakeGObjSPAfter(0, NULL, 18, GOBJ_PRIORITY_DEFAULT);
		gcAddGObjDisplay(gobj, mnPlayersVSTwelveCBDefeatedProcDisplay, 27, GOBJ_PRIORITY_DEFAULT, ~0);
		gobj->user_data.s = slot;
		sMNPlayersVSTwelveCBDefeatedGObjs[slot] = gobj;
	}
}

/** Makes the portraits of a player's half again after his character set changed (no slide-in). */
static void mnPlayersVSTwelveCBRebuildHalf(s32 player)
{
	s32 slot;

	for (slot = 0; slot < MNREMIX_TCB_SLOTS; slot++)
	{
		if (mnRemixTwelveCBLayoutOwner(slot) != player)
		{
			continue;
		}
		if (sMNPlayersVSTwelveCBPortraitGObjs[slot] != NULL)
		{
			gcEjectGObj(sMNPlayersVSTwelveCBPortraitGObjs[slot]);
		}
		mnPlayersVSMakeTwelveCBPortrait(slot, FALSE);
	}
}

/* TwelveCharBattle.asm setup_ (5101-5104): the set arrows, files 0x11 Remix tint 0xFF0000FF over 0x303030FF at scale 0.625. */
#define MNPLAYERSVS_TWELVECB_ARROW_Y 175.5F
#define MNPLAYERSVS_TWELVECB_ARROW_TINT 0xFF0000FF
#define MNPLAYERSVS_TWELVECB_ARROW_PALETTE 0x303030FF
#define MNPLAYERSVS_TWELVECB_ARROW_SCALE 0.625F
/* Hit zones of the arrow card of each player: the left half goes to the previous set, the right half to the next
 * (TwelveCharBattle.asm check_image_press_ of the card, x 91.5 / 123.5 and 159 / 191, y 172, 14 high). */
#define MNPLAYERSVS_TWELVECB_ZONE_Y 172.0F
#define MNPLAYERSVS_TWELVECB_ZONE_HEIGHT 14.0F
#define MNPLAYERSVS_TWELVECB_SETS_SELECTABLE (MNREMIX_TCB_CUSTOM_SET + 1)

static const f32 sMNPlayersVSTwelveCBZoneX[2] = { 91.5F, 159.0F };
static const f32 sMNPlayersVSTwelveCBRightArrowX[2] = { 153.0F, 221.0F };

/** Makes the arrows of the character set selector, only while the battle has not started. */
static void mnPlayersVSMakeTwelveCBSetArrows(void)
{
	const GMRemixTwelveCBState *state = gmRemixTwelveCBGetState();
	s32 player;

	if ((state == NULL) || (state->status != GMREMIX_TWELVECB_STATUS_NOT_STARTED))
	{
		return;
	}
	for (player = 0; player < 2; player++)
	{
		f32 left_x = sMNPlayersVSTwelveCBZoneX[player];
		f32 right_x = sMNPlayersVSTwelveCBRightArrowX[player];

		sMNPlayersVSTwelveCBSetArrowGObjs[player * 2] = ifRemixSpriteMakeFromFile(sMNPlayersVSFiles[0], llMNPlayersCommonArrowLSprite, 25, 26, left_x,
		                          MNPLAYERSVS_TWELVECB_ARROW_Y, MNPLAYERSVS_TWELVECB_ARROW_TINT, MNPLAYERSVS_TWELVECB_ARROW_PALETTE,
		                          MNPLAYERSVS_TWELVECB_ARROW_SCALE);
		sMNPlayersVSTwelveCBSetArrowGObjs[(player * 2) + 1] = ifRemixSpriteMakeFromFile(sMNPlayersVSFiles[0], llMNPlayersCommonArrowRSprite, 25, 26,
		                          right_x, MNPLAYERSVS_TWELVECB_ARROW_Y, MNPLAYERSVS_TWELVECB_ARROW_TINT, MNPLAYERSVS_TWELVECB_ARROW_PALETTE,
		                          MNPLAYERSVS_TWELVECB_ARROW_SCALE);
	}
}

/* TwelveCharBattle.asm 5124 and 5142-5150: the RESET button once the battle started (file 0x11 offset 0x187A8, at 136, 206), and
 * the crown of the winner when it ended (arquivo 0x22, scale 0.625, at 84, 136 or 208, 136 when player 1 has no stocks). */
#define MNPLAYERSVS_TWELVECB_RESET_OFFSET 0x187A8
#define MNPLAYERSVS_TWELVECB_RESET_X 136.0F
#define MNPLAYERSVS_TWELVECB_RESET_Y 206.0F
#define MNPLAYERSVS_TWELVECB_CROWN_SCALE 0.625F
#define MNPLAYERSVS_TWELVECB_CROWN_Y 136.0F
#define MNPLAYERSVS_TWELVECB_CROWN_P1_X 84.0F
#define MNPLAYERSVS_TWELVECB_CROWN_P2_X 208.0F
#define MNPLAYERSVS_TWELVECB_FGM_RESET 0xA4

static void mnPlayersVSMakeTwelveCBResetAndCrown(void)
{
	const GMRemixTwelveCBState *state = gmRemixTwelveCBGetState();

	if ((state == NULL) || (state->status == GMREMIX_TWELVECB_STATUS_NOT_STARTED))
	{
		return;
	}
	sMNPlayersVSTwelveCBResetGObj = ifRemixSpriteMakeFromFile(sMNPlayersVSFiles[0], MNPLAYERSVS_TWELVECB_RESET_OFFSET, 25, 26,
	                                  MNPLAYERSVS_TWELVECB_RESET_X, MNPLAYERSVS_TWELVECB_RESET_Y, 0xFFFFFFFF, 0x000000FF, 1.0F);
	if (state->status == GMREMIX_TWELVECB_STATUS_COMPLETE)
	{
		f32 crown_x = (state->players[0].stocks_remaining == 0) ? MNPLAYERSVS_TWELVECB_CROWN_P2_X : MNPLAYERSVS_TWELVECB_CROWN_P1_X;

		sMNPlayersVSTwelveCBCrownGObj = ifRemixSpriteMakeFromFile(sMNPlayersVSFiles[9], llMNVSResultsWinnerSprite, 25, 26, crown_x,
		                                  MNPLAYERSVS_TWELVECB_CROWN_Y, 0xFFFFFFFF, 0x000000FF, MNPLAYERSVS_TWELVECB_CROWN_SCALE);
	}
}

/** The RESET button: the battle starts over, the CSS shows its first state again (handle_reset_). */
static void mnPlayersVSTwelveCBResetBattle(void)
{
	s32 slot;

	gmRemixTwelveCBReset();
	mnPlayersVSTwelveCBRebuildHalf(0);
	mnPlayersVSTwelveCBRebuildHalf(1);

	for (slot = 0; slot < MNREMIX_TCB_SLOTS; slot++)
	{
		if (sMNPlayersVSTwelveCBDefeatedGObjs[slot] != NULL)
		{
			gcEjectGObj(sMNPlayersVSTwelveCBDefeatedGObjs[slot]);
			sMNPlayersVSTwelveCBDefeatedGObjs[slot] = NULL;
		}
	}
	if (sMNPlayersVSTwelveCBResetGObj != NULL)
	{
		gcEjectGObj(sMNPlayersVSTwelveCBResetGObj);
		sMNPlayersVSTwelveCBResetGObj = NULL;
	}
	if (sMNPlayersVSTwelveCBCrownGObj != NULL)
	{
		gcEjectGObj(sMNPlayersVSTwelveCBCrownGObj);
		sMNPlayersVSTwelveCBCrownGObj = NULL;
	}
	mnPlayersVSMakeTwelveCBSetArrows();
	gmRemixTwelveCBTrySetStocks(sMNPlayersVSStockValue);
	func_800269C0_275C0(MNPLAYERSVS_TWELVECB_FGM_RESET);
}

/** Steps the stocks of a portrait of the Manual stock mode and refreshes the portraits of that half (update_remaining_stocks_). */
static void mnPlayersVSTwelveCBStepManualStocks(s32 player, s32 slot, s32 delta)
{
	gmRemixTwelveCBStepStocks(player, slot, delta);
	mnPlayersVSTwelveCBRebuildHalf(player);
	func_800269C0_275C0(nSYAudioFGMMenuScroll2);
}

static void mnPlayersVSTwelveCBRefreshFighterAfterSetChange(s32 player);

/**
 * A press of the cursor on the 12-Character Battle controls: the set arrows of each player, and the stock arrows (the count
 * is locked once the battle started). Returns TRUE when the press was one of them.
 */
static sb32 mnPlayersVSCheckTwelveCBPress(GObj *cursor_gobj)
{
	const GMRemixTwelveCBState *state = gmRemixTwelveCBGetState();
	SObj *sobj = SObjGetStruct(cursor_gobj);
	f32 hot_x = sobj->pos.x + 20.0F;
	f32 hot_y = sobj->pos.y + 3.0F;
	s32 player;

	if (state == NULL)
	{
		return FALSE;
	}
	if ((sMNPlayersVSTwelveCBResetGObj != NULL) && (hot_x >= MNPLAYERSVS_TWELVECB_RESET_X) && (hot_y >= MNPLAYERSVS_TWELVECB_RESET_Y))
	{
		Sprite *reset = &SObjGetStruct(sMNPlayersVSTwelveCBResetGObj)->sprite;

		if ((hot_x < (MNPLAYERSVS_TWELVECB_RESET_X + reset->width)) && (hot_y < (MNPLAYERSVS_TWELVECB_RESET_Y + reset->height)))
		{
			mnPlayersVSTwelveCBResetBattle();
			return TRUE;
		}
	}
	if ((state->status == GMREMIX_TWELVECB_STATUS_NOT_STARTED) && (hot_y >= MNPLAYERSVS_TWELVECB_ZONE_Y) &&
	    (hot_y <= MNPLAYERSVS_TWELVECB_ZONE_Y + MNPLAYERSVS_TWELVECB_ZONE_HEIGHT))
	{
		for (player = 0; player < 2; player++)
		{
			s32 set = gmRemixTwelveCBGetCssSet(player);
			s32 arrow = mnRemixTwelveCBLayoutSetArrowAt(sMNPlayersVSTwelveCBZoneX[player], hot_x);

			if (arrow == 0)
			{
				continue;
			}
			set = (set + arrow + MNPLAYERSVS_TWELVECB_SETS_SELECTABLE) % MNPLAYERSVS_TWELVECB_SETS_SELECTABLE;
			gmRemixTwelveCBSetCssSet(player, set);
			mnPlayersVSTwelveCBRebuildHalf(player);
			mnPlayersVSTwelveCBRefreshFighterAfterSetChange(player);
			func_800269C0_275C0(nSYAudioFGMMenuScroll2);
			return TRUE;
		}
	}
	for (player = 0; player < 2; player++)
	{
		s32 direction = mnRemixTwelveCBStockManualArrowAt(player, hot_x, hot_y);

		if (direction != 0)
		{
			mnPlayersVSTwelveCBStepManualStocks(player, mnPlayersVSTwelveCBGetPortrait(player, sMNPlayersVSSlots[player].fkind), direction);
			return TRUE;
		}
	}
	if (mnPlayersVSCheckTimeArrowRInRange(cursor_gobj) || mnPlayersVSCheckTimeArrowLInRange(cursor_gobj))
	{
		s32 next = mnPlayersVSCheckTimeArrowRInRange(cursor_gobj) ? sMNPlayersVSStockValue + 1 : sMNPlayersVSStockValue - 1;

		next = (next > 98) ? 0 : ((next < 0) ? 98 : next);

		if (gmRemixTwelveCBTrySetStocks(next) == FALSE)
		{
			func_800269C0_275C0(nSYAudioFGMMenuDenied);
			return TRUE;
		}
		sMNPlayersVSStockValue = next;
		mnPlayersVSMakeStockSelect(sMNPlayersVSStockValue);
		func_800269C0_275C0(nSYAudioFGMMenuScroll2);
		return TRUE;
	}
	return FALSE;
}

/* TwelveCharBattle.asm check_input_ (4056-4464): the Custom set is edited with the token held over one of the player's portraits. The
 * characters Z and R cycle through come from the Training menu list (Training.entry_id_to_char_id), minus the Sandbag. */
#define MNPLAYERSVS_TWELVECB_SANDBAG 60
#define MNPLAYERSVS_TWELVECB_ROSTER_MAX 128

static const struct { s32 fkind; const char *name; } sMNPlayersVSTwelveCBRosterEntries[] =
{
#include "remix/remix_training_characters_data.inc"
};

static s32 sMNPlayersVSTwelveCBRoster[MNPLAYERSVS_TWELVECB_ROSTER_MAX];
static s32 sMNPlayersVSTwelveCBRosterCount;
static s32 sMNPlayersVSTwelveCBCycleTimer[2] = { MNREMIX_TCB_CUSTOM_REPEAT_IDLE, MNREMIX_TCB_CUSTOM_REPEAT_IDLE };
static s32 sMNPlayersVSTwelveCBCopyTimer[2];
static s32 sMNPlayersVSTwelveCBLegendSide[2] = { -1, -1 };

static s32 mnPlayersVSTwelveCBGetRosterCount(void)
{
	s32 index;

	if (sMNPlayersVSTwelveCBRosterCount == 0)
	{
		for (index = 0; index < (s32)(sizeof(sMNPlayersVSTwelveCBRosterEntries) / sizeof(sMNPlayersVSTwelveCBRosterEntries[0])); index++)
		{
			sMNPlayersVSTwelveCBRoster[index] = sMNPlayersVSTwelveCBRosterEntries[index].fkind;
			sMNPlayersVSTwelveCBRosterCount++;
		}
		sMNPlayersVSTwelveCBRoster[sMNPlayersVSTwelveCBRosterCount++] = REMIX_ID_RANDOM; /* entry_id_to_char_id ends with the Random placeholder */
	}
	return sMNPlayersVSTwelveCBRosterCount;
}

/**
 * One portrait of the Custom set randomize (TwelveCharBattle.asm get_random_char_id_): a roll over every character id with
 * Global.get_random_int_safe_ (game RNG mixed with the frame counter); the clock-based roll gives twelve near-equal ids within one frame.
 */
static int mnPlayersVSTwelveCBPickRandomFkind(void)
{
	s32 fkind;

	do
	{
		fkind = mnRemixRandomIntSafe(REMIX_CSS_NUM_CHARACTERS);
	}
	while (mnRemixTwelveCBCustomRandomIsKept(fkind, gmRemixToggle(variant_random), ((u32)fkind < ARRAY_COUNT(kRemixRoster)) ? kRemixRoster[fkind].variant_type : REMIX_VARIANT_NA) == 0);

	return fkind;
}

/**
 * Slot of the token player's own half that the token hovers, MNREMIX_TCB_NO_SLOT when it hovers none. The test reads the raw sprite
 * position: CharacterSelect.asm get_character_id_ (509-521) undoes its own adjustment before TwelveCharBattle.get_character_id_, and
 * the vanilla +13 / +12 sit after the hook and never run.
 */
static s32 mnPlayersVSTwelveCBGetHoveredSlot(s32 token_player)
{
	SObj *sobj = SObjGetStruct(sMNPlayersVSSlots[token_player].puck);

	return mnRemixTwelveCBLayoutSlotAtPoint(token_player, (s32)sobj->pos.x, (s32)sobj->pos.y);
}

/**
 * TwelveCharBattle.asm update_character_set_ (2515-2549): after a set change the panel of a player that has a fighter takes the
 * character now under his token (a random one when the token is over none or over a character he cannot take), is rebuilt, and
 * announces it unless the player still holds the token.
 *
 * @param player Player (0 or 1) whose character set changed.
 */
static void mnPlayersVSTwelveCBRefreshFighterAfterSetChange(s32 player)
{
	s32 slot;
	s32 fkind;

	if (sMNPlayersVSSlots[player].fkind == nFTKindNull)
	{
		return;
	}
	slot = mnPlayersVSTwelveCBGetHoveredSlot(player);
	fkind = (slot == MNREMIX_TCB_NO_SLOT) ? nFTKindNull : mnPlayersVSTwelveCBSlotFkind(slot);

	if ((fkind == nFTKindNull) || (mnPlayersVSCheckFighterCrossed(fkind) != FALSE) || (mnPlayersVSCheckFighterLocked(fkind) != FALSE))
	{
		fkind = mnPlayersVSRandFighterKind(sMNPlayersVSSlots[player].puck);
	}
	else sMNPlayersVSTwelveCBPortrait[player] = slot;

	sMNPlayersVSSlots[player].fkind = fkind;
	mnPlayersVSUpdateFighter(player);
	mnPlayersVSUpdateNameAndEmblem(player);

	if (sMNPlayersVSSlots[player].holder_player == GMCOMMON_PLAYERS_MAX)
	{
		mnPlayersVSAnnounceFighter(player, player);
	}
}

/** TRUE when the cursor edits the Custom set: it holds a token over a portrait of a Custom set before the battle started. */
static sb32 mnPlayersVSTwelveCBIsEditingCustom(s32 token_player, s32 *slot)
{
	const GMRemixTwelveCBState *state = gmRemixTwelveCBGetState();

	if ((token_player < 0) || (token_player > 1) || (state == NULL) || (state->status != GMREMIX_TWELVECB_STATUS_NOT_STARTED) ||
	    (gmRemixTwelveCBGetCssSet(token_player) != MNREMIX_TCB_CUSTOM_SET))
	{
		return FALSE;
	}
	*slot = mnPlayersVSTwelveCBGetHoveredSlot(token_player);

	return (*slot != MNREMIX_TCB_NO_SLOT) ? TRUE : FALSE;
}

/** Applies the Custom set change of the buttons of this frame; returns TRUE when a portrait changed. */
static sb32 mnPlayersVSTwelveCBApplyCustomInput(s32 cursor, s32 token_player, s32 slot)
{
	u16 held = gSYControllerDevices[cursor].button_hold;
	u16 released = gSYControllerDevices[cursor].button_release;
	u16 tapped = gSYControllerDevices[cursor].button_tap;
	sb32 is_z_or_r_held = ((held & (Z_TRIG | R_TRIG)) != 0) ? TRUE : FALSE;
	s32 direction = ((held & Z_TRIG) != 0) ? -1 : 1;

	if (mnRemixTwelveCBCustomRepeat(&sMNPlayersVSTwelveCBCycleTimer[cursor], is_z_or_r_held) != 0)
	{
		return mnRemixTwelveCBCustomCycle(slot, direction, sMNPlayersVSTwelveCBRoster, mnPlayersVSTwelveCBGetRosterCount(),
		                                  MNPLAYERSVS_TWELVECB_SANDBAG) != 0;
	}
	if (is_z_or_r_held != FALSE)
	{
		return FALSE;
	}
	if ((released & L_TRIG) != 0)
	{
		mnRemixTwelveCBCustomApplyAll(token_player, mnRemixTwelveCBCustomFkind(slot));
		return TRUE;
	}
	if ((tapped & D_JPAD) != 0)
	{
		mnRemixTwelveCBCustomRandomize(token_player, mnPlayersVSTwelveCBPickRandomFkind);
		return TRUE;
	}
	switch (mnRemixTwelveCBCustomDpadUp(&sMNPlayersVSTwelveCBCopyTimer[token_player], (held & U_JPAD) != 0, (released & U_JPAD) != 0))
	{
	case MNREMIX_TCB_CUSTOM_DPAD_UP_PRESET:
		mnRemixTwelveCBCustomPreset(token_player);
		return TRUE;

	case MNREMIX_TCB_CUSTOM_DPAD_UP_COPY:
		mnRemixTwelveCBCustomCopyOpponent(token_player);
		return TRUE;

	default:
		return FALSE;
	}
}

/** Edits the Custom set of the token the cursor holds and shows its legend (check_input_, draw_custom_portrait_indicators_). */
static void mnPlayersVSTwelveCBUpdateCustom(s32 cursor)
{
	s32 token_player = sMNPlayersVSSlots[cursor].held_player;
	s32 slot = MNREMIX_TCB_NO_SLOT;
	sb32 is_editing = (cursor < 2) ? mnPlayersVSTwelveCBIsEditingCustom(token_player, &slot) : FALSE;

	if ((sMNPlayersVSTwelveCBLegendSide[cursor] >= 0) && ((is_editing == FALSE) || (sMNPlayersVSTwelveCBLegendSide[cursor] != token_player)))
	{
		mnRemixTwelveCBCustomLegendUpdate(sMNPlayersVSTwelveCBLegendSide[cursor], FALSE, sMNPlayersVSFiles[0]);
		sMNPlayersVSTwelveCBLegendSide[cursor] = -1;
	}
	if (is_editing == FALSE)
	{
		return;
	}
	/* set_panel_display_ hides the legend of a panel while the menu of the token holder is open */
	mnRemixTwelveCBCustomLegendUpdate(token_player, (mnRemixPanelMenuIsOpen(token_player) == FALSE) ? TRUE : FALSE, sMNPlayersVSFiles[0]);
	sMNPlayersVSTwelveCBLegendSide[cursor] = token_player;

	if ((gSYControllerDevices[cursor].button_tap & (A_BUTTON | U_CBUTTONS | D_CBUTTONS | L_CBUTTONS | R_CBUTTONS)) != 0)
	{
		return;
	}
	if (mnPlayersVSTwelveCBApplyCustomInput(cursor, token_player, slot) != FALSE)
	{
		mnRemixTwelveCBDKModeUpdate();
		mnPlayersVSTwelveCBRebuildHalf(token_player);
		func_800269C0_275C0(nSYAudioFGMMenuScroll2);
	}
}

/** D-pad left and right on a portrait the token hovers change its stocks in the Manual stock mode (TwelveCharBattle.asm check_input_ 4098-4141). */
static void mnPlayersVSTwelveCBUpdateManualStocks(s32 cursor)
{
	s32 token_player = (cursor < 2) ? sMNPlayersVSSlots[cursor].held_player : -1;
	u16 tapped = gSYControllerDevices[cursor].button_tap;
	s32 slot;

	if ((token_player < 0) || (token_player > 1) || ((tapped & (L_JPAD | R_JPAD)) == 0) ||
	    ((tapped & (A_BUTTON | U_CBUTTONS | D_CBUTTONS | L_CBUTTONS | R_CBUTTONS)) != 0))
	{
		return;
	}
	slot = mnPlayersVSTwelveCBGetHoveredSlot(token_player);

	if ((slot == MNREMIX_TCB_NO_SLOT) || (gmRemixTwelveCBCanEditStocks(token_player, slot) == FALSE))
	{
		return;
	}
	mnPlayersVSTwelveCBStepManualStocks(token_player, slot, ((tapped & L_JPAD) != 0) ? -1 : 1);
}

/* CharacterSelect.asm update_stock_icon_and_count_indicators_ (5499-5915), always shown in the 12-Character Battle: the stocks left
 * of the portrait a player's token sits on, as "<icon> x N" against the right edge of the panel card. The number is Kabel text
 * (text slots 47 and 48), the cross is text too (the asm draws a sprite of the interface digits file, not loaded here). The VS
 * screen draws the same indicator under each of its four panels for Stock Mode Last and Manual (text slots 47 to 50). */
#define MNPLAYERSVS_TWELVECB_STOCK_Y 191.0F
#define MNPLAYERSVS_TWELVECB_STOCK_SCALE 0.90625F
#define MNPLAYERSVS_TWELVECB_STOCK_ICON_GAP 18.0F
#define MNPLAYERSVS_TWELVECB_STOCK_CROSS_GAP 9.0F
#define MNPLAYERSVS_TWELVECB_STOCK_CROSS_Y 192.0F
#define MNPLAYERSVS_TWELVECB_STOCK_NUMBER_SLOT 47
/* FGM.asm menu.TOGGLE, the sound of a Manual stock arrow (update_remaining_stocks_ _play_fgm), at most once every 3 frames while A
 * is held (hold_a_handler_ FGM_BUFFER). */
#define MNPLAYERSVS_STOCKMODE_FGM_TOGGLE 163
#define MNPLAYERSVS_STOCKMODE_FGM_BUFFER 3

static GObj *sMNPlayersVSTwelveCBStockIcons[GMCOMMON_PLAYERS_MAX];
static s32 sMNPlayersVSStockModeFgmBuffer;

static void mnPlayersVSTwelveCBHideStockIndicator(s32 player)
{
	remix_hud_text_hide(MNPLAYERSVS_TWELVECB_STOCK_NUMBER_SLOT + player);
	if (sMNPlayersVSTwelveCBCrossGObjs[player] != NULL)
	{
		sMNPlayersVSTwelveCBCrossGObjs[player]->flags = GOBJ_FLAG_HIDDEN;
	}

	if (sMNPlayersVSTwelveCBStockIcons[player] != NULL)
	{
		sMNPlayersVSTwelveCBStockIcons[player]->flags = GOBJ_FLAG_HIDDEN;
	}
}

/** Stock icon sprite of the fighter shown in a panel, drawn at (x, y); created on first use. */
static void mnPlayersVSTwelveCBPlaceStockIcon(s32 player, FTStruct *fp, f32 x, f32 y)
{
	GObj *gobj = sMNPlayersVSTwelveCBStockIcons[player];
	FTSprites *sprites = (FTSprites*)PORT_RESOLVE(fp->attr->sprites);
	u32 *luts = (u32*)PORT_RESOLVE(sprites->stock_luts);
	SObj *sobj;

	if (gobj == NULL)
	{
		sMNPlayersVSTwelveCBStockIcons[player] = gobj = gcMakeGObjSPAfter(0, NULL, 22, GOBJ_PRIORITY_DEFAULT);
		gcAddGObjDisplay(gobj, lbCommonDrawSObjAttr, 28, GOBJ_PRIORITY_DEFAULT, ~0);
		sobj = lbCommonMakeSObjForGObj(gobj, (Sprite*)PORT_RESOLVE(sprites->stock_sprite));
	}
	else sobj = SObjGetStruct(gobj);

	/* the stock sprite of a fighter file is stored hidden and big-endian; the battle HUD prepares it the same way */
	ifCommonPlayerStockPrepareSprite((Sprite*)PORT_RESOLVE(sprites->stock_sprite));
	sobj->sprite = *(Sprite*)PORT_RESOLVE(sprites->stock_sprite);
	sobj->sprite.LUT = luts[fp->costume];
	sobj->pos.x = x;
	sobj->pos.y = y;
	gobj->flags = GOBJ_FLAG_NONE;
}

/** The "x" of the stock indicator: the cross sprite of the interface digits file (asm llIFCommonDigitsCrossSprite). */
static void mnPlayersVSTwelveCBPlaceStockCross(s32 player, f32 x)
{
	GObj *gobj = sMNPlayersVSTwelveCBCrossGObjs[player];

	if (gobj == NULL)
	{
		sMNPlayersVSTwelveCBCrossGObjs[player] = gobj = ifRemixSpriteMakeFromFile(sMNPlayersVSFiles[10], llIFCommonDigitsCrossSprite, 22, 28, x,
		                                                MNPLAYERSVS_TWELVECB_STOCK_CROSS_Y, 0xFFFFFFFF, 0x000000FF, 0.875F);
	}
	if (gobj != NULL)
	{
		SObjGetStruct(gobj)->pos.x = x;
		gobj->flags = GOBJ_FLAG_NONE;
	}
}

/** Which Manual stock mode controls the panel of a player shows for the portrait he looks at. */
static MNRemixTwelveCBStockControls mnPlayersVSGetTwelveCBStockControls(s32 player, s32 slot)
{
	if (gmRemixTwelveCBCanEditStocks(player, slot) == FALSE)
	{
		return MNREMIX_TCB_STOCK_CONTROLS_NONE;
	}
	return (sMNPlayersVSSlots[player].is_selected != FALSE) ? MNREMIX_TCB_STOCK_CONTROLS_ARROWS : MNREMIX_TCB_STOCK_CONTROLS_DPAD;
}

/**
 * Draws "<icon> x N" against the right edge of the panel card of a player, with the Manual stock mode controls.
 *
 * @param player Player of the panel, whose fighter model exists.
 * @param stocks Number shown.
 * @param controls Which Manual stock mode controls the panel shows.
 */
static void mnPlayersVSDrawStockIndicator(s32 player, s32 stocks, MNRemixTwelveCBStockControls controls)
{
	Sprite *card = lbRelocGetFileData(Sprite*, sMNPlayersVSFiles[0], llMNPlayersCommonRedCardSprite);
	f32 panel_x = (mnPlayersVSGetPanelIndex(player) * 69) + 22;
	f32 right_edge = panel_x + card->width + mnRemixTwelveCBLayoutStockPadding((controls == MNREMIX_TCB_STOCK_CONTROLS_ARROWS) ? 1 : 0, stocks);
	f32 digits_x = right_edge - remix_hud_text_measure((stocks > 9) ? "00" : "0", MNPLAYERSVS_TWELVECB_STOCK_SCALE);

	remix_hud_text_putf(MNPLAYERSVS_TWELVECB_STOCK_NUMBER_SLOT + player, right_edge, MNPLAYERSVS_TWELVECB_STOCK_Y, 0xFFFFFFFF,
	                    MNPLAYERSVS_TWELVECB_STOCK_SCALE, REMIX_HUD_ALIGN_RIGHT, "%d", (int)stocks);
	mnPlayersVSTwelveCBPlaceStockCross(player, digits_x - MNPLAYERSVS_TWELVECB_STOCK_CROSS_GAP);
	mnPlayersVSTwelveCBPlaceStockIcon(player, ftGetStruct(sMNPlayersVSSlots[player].player), digits_x - MNPLAYERSVS_TWELVECB_STOCK_ICON_GAP,
	                                  MNPLAYERSVS_TWELVECB_STOCK_Y);
	mnRemixTwelveCBStockManualUpdate(player, controls, panel_x, card->width, digits_x, sMNPlayersVSFiles[0]);
}

static void mnPlayersVSUpdateTwelveCBStockIndicator(s32 player)
{
	const GMRemixTwelveCBState *state = gmRemixTwelveCBGetState();
	s32 slot = (sMNPlayersVSSlots[player].fkind == nFTKindNull) ? MNREMIX_TCB_NO_SLOT : mnPlayersVSTwelveCBGetPortrait(player, sMNPlayersVSSlots[player].fkind);
	GObj *fighter_gobj = sMNPlayersVSSlots[player].player;

	if ((state == NULL) || (slot == MNREMIX_TCB_NO_SLOT) || (fighter_gobj == NULL) ||
	    (sMNPlayersVSSlots[player].fkind == nFTKindNull) || (mnPlayersVSTwelveCBSlotFkind(slot) != sMNPlayersVSSlots[player].fkind) ||
	    (mnRemixPanelMenuIsOpen(player) != FALSE))
	{
		mnPlayersVSTwelveCBHideStockIndicator(player);
		mnRemixTwelveCBStockManualUpdate(player, MNREMIX_TCB_STOCK_CONTROLS_NONE, 0.0F, 0.0F, 0.0F, NULL);
		return;
	}
	mnPlayersVSDrawStockIndicator(player, gmRemixTwelveCBGetPortraitStocks(state, slot), mnPlayersVSGetTwelveCBStockControls(player, slot));
}

/**
 * 0-based stock count the VS panel of a player shows under Stock Mode Last or Manual (update_stock_icon_and_count_indicators_, VS
 * branch, CharacterSelect.asm 5625-5652). The asm writes the Manual count back lowered to the rules (`sb t8, 0x0000(a2)`).
 */
static s32 mnPlayersVSGetStockModeCount(s32 player)
{
	sb32 is_tug_of_war = gmRemixModeIs(MNREMIX_VSMODE_TUG_OF_WAR);
	s32 manual_count;
	s32 count;

	if (gmRemixStockModeIsManual(player) == FALSE)
	{
		return gmRemixStockModeRulesCssCount(gmRemixStockModeGetLastCount(player), sMNPlayersVSStockValue, is_tug_of_war);
	}
	manual_count = gmRemixPanel(STOCK_COUNT, player);
	count = gmRemixStockModeRulesCssCount(manual_count, sMNPlayersVSStockValue, is_tug_of_war);

	if (count != manual_count)
	{
		remix_panel_set(REMIX_PANEL_STOCK_COUNT, player, count);
	}
	return count;
}

/**
 * VS screen (not the 12-Character Battle): the stock counter under the panel of a player whose Stock Mode is Last or Manual, for the
 * fighter the panel shows; a selected fighter in Manual also gets the two blinking arrows that step the count
 * (update_stock_icon_and_count_indicators_ VS branch, _draw_arrows and _update_display).
 */
static void mnPlayersVSUpdateStockModeIndicator(s32 player)
{
	sb32 is_manual = gmRemixStockModeIsManual(player);
	MNRemixTwelveCBStockControls controls;

	if (((is_manual == FALSE) && (gmRemixStockModeIsLast(player) == FALSE)) || (sMNPlayersVSSlots[player].fkind == nFTKindNull) ||
	    (sMNPlayersVSSlots[player].player == NULL) || (mnRemixPanelMenuIsOpen(player) != FALSE))
	{
		mnPlayersVSTwelveCBHideStockIndicator(player);
		mnRemixTwelveCBStockManualUpdate(player, MNREMIX_TCB_STOCK_CONTROLS_NONE, 0.0F, 0.0F, 0.0F, NULL);
		return;
	}
	controls = ((is_manual != FALSE) && (sMNPlayersVSSlots[player].is_selected != FALSE)) ? MNREMIX_TCB_STOCK_CONTROLS_ARROWS : MNREMIX_TCB_STOCK_CONTROLS_NONE;

	mnPlayersVSDrawStockIndicator(player, mnPlayersVSGetStockModeCount(player) + 1, controls);
}

/** Per-frame work of the Stock Mode indicators of the VS screen; the 12-Character Battle draws its own. */
static void mnPlayersVSStockModeFrameUpdate(void)
{
	s32 player;

	if (gmRemixTwelveCBIsActive() != FALSE)
	{
		return;
	}
	for (player = 0; player < GMCOMMON_PLAYERS_MAX; player++)
	{
		mnPlayersVSUpdateStockModeIndicator(player);
	}
	mnRemixTwelveCBStockManualTick();

	if (sMNPlayersVSStockModeFgmBuffer > 0)
	{
		sMNPlayersVSStockModeFgmBuffer--;
	}
}

/**
 * A press of the cursor on a Manual stock arrow of the VS screen (check_manual_stock_arrow_press_ and update_remaining_stocks_, VS
 * path): the count of that panel steps and wraps between 0 and the rules count; in Tag Team a queue past the new count is cut.
 * Returns TRUE when the press was on an arrow.
 */
static sb32 mnPlayersVSCheckStockModeArrowPress(GObj *cursor_gobj)
{
	SObj *sobj = SObjGetStruct(cursor_gobj);
	s32 player;

	for (player = 0; player < GMCOMMON_PLAYERS_MAX; player++)
	{
		s32 direction = mnRemixTwelveCBStockManualArrowAt(player, sobj->pos.x + MNREMIX_CSS_PRESS_OFFSET_X, sobj->pos.y + MNREMIX_CSS_PRESS_OFFSET_Y);
		s32 count;

		if (direction == 0)
		{
			continue;
		}
		count = gmRemixStockModeRulesStepManualCount(gmRemixPanel(STOCK_COUNT, player), direction, sMNPlayersVSStockValue);
		remix_panel_set(REMIX_PANEL_STOCK_COUNT, player, count);

		if (sMNPlayersVSStockModeFgmBuffer == 0)
		{
			sMNPlayersVSStockModeFgmBuffer = MNPLAYERSVS_STOCKMODE_FGM_BUFFER;
			func_800269C0_275C0(MNPLAYERSVS_STOCKMODE_FGM_TOGGLE);
		}
		if (mnRemixTagTeamCssPortStocksChanged(player, mnPlayersVSGetTagTeamStockCount(player)) != FALSE)
		{
			mnPlayersVSUpdateFighter(player);
		}
		return TRUE;
	}
	return FALSE;
}

/**
 * The Stock option of a CSS panel changed (StockMode.asm onchange_handler). The Reset button also puts the Manual and Last counts of
 * the port back to -1 (_check_reset, _tag_team); in Tag Team the count is read again, the queue past it is cut and the fighter display
 * is synced (_icon_refresh, update_remaining_stocks_ with delta 0).
 */
void mnPlayersVSStockOptionChanged(s32 player, sb32 is_reset)
{
	if (is_reset != FALSE)
	{
		gmRemixStockModeResetPort(player);
	}
	if (mnRemixTagTeamCssPortStocksChanged(player, mnPlayersVSGetTagTeamStockCount(player)) != FALSE)
	{
		mnPlayersVSUpdateFighter(player);
	}
}

/** Player (0 or 1) whose token is the GObj, 0 when it is none of them. */
static s32 mnPlayersVSTwelveCBPlayerOfPuck(GObj *puck_gobj)
{
	return (sMNPlayersVSSlots[1].puck == puck_gobj) ? 1 : 0;
}

/** Portrait slot of a player's fighter: the 12-Character Battle slot of his half, else the Remix CSS slot of the fighter. */
static s32 mnPlayersVSGetPortraitOfPlayer(s32 player, s32 fkind)
{
	if ((gmRemixTwelveCBIsActive() != FALSE) && (player < 2))
	{
		return mnPlayersVSTwelveCBGetPortrait(player, fkind);
	}
	return mnPlayersVSGetPortrait(fkind);
}
#endif

#ifndef REGION_REMIX
#define mnPlayersVSGetPortraitOfPlayer(player, fkind) mnPlayersVSGetPortrait(fkind)
#endif

// 0x80132118
s32 mnPlayersVSGetFighterKind(s32 portrait)
{
#ifdef REGION_REMIX
	return mnPlayersVSRemixGetFighterKind(portrait);
#else
	s32 fkinds[/* */] =
	{
		nFTKindLuigi, nFTKindMario, nFTKindDonkey, nFTKindLink, nFTKindSamus,   nFTKindCaptain,
		nFTKindNess,  nFTKindYoshi, nFTKindKirby,  nFTKindFox,  nFTKindPikachu, nFTKindPurin
	};

	return fkinds[portrait];
#endif
}

// 0x80132168
s32 mnPlayersVSGetPortrait(s32 fkind)
{
#ifdef REGION_REMIX
	return mnPlayersVSRemixGetPortrait(fkind);
#else
	s32 portraits[/* */] =
	{
		1, 9, 2, 4, 0, 3,
		7, 5, 8, 10, 11, 6
	};

#ifdef PORT
	/* fkind comes from sMNPlayersVSSlots[player].fkind which can be a non-playable
	   kind (nFTKindNull=28, nFTKindBoss=12, polygon variants, etc.) when the slot
	   is unselected or transitioning. ASan caught a stack-OOB read here when an
	   out-of-range fkind landed past the 12-entry portraits[]. Clamp to slot 0
	   (Mario portrait); on N64 the OOB bytes happened to be benign stack residue
	   so this stayed silent. Tracked separately at call sites where appropriate. */
	if ((u32)fkind >= ARRAY_COUNT(portraits))
	{
		return 0;
	}
#endif
	return portraits[fkind];
#endif
}

// 0x801321B8
void mnPlayersVSPortraitProcDisplay(GObj *gobj)
{
	gDPPipeSync(gSYTaskmanDLHeads[0]++);
	gDPSetCycleType(gSYTaskmanDLHeads[0]++, G_CYC_1CYCLE);
	gDPSetPrimColor(gSYTaskmanDLHeads[0]++, 0, 0, 0x30, 0x30, 0x30, 0xFF);
	gDPSetCombineLERP(gSYTaskmanDLHeads[0]++, NOISE, TEXEL0, PRIMITIVE, TEXEL0, 0, 0, 0, TEXEL0, NOISE, TEXEL0, PRIMITIVE, TEXEL0, 0, 0, 0, TEXEL0);
	gDPSetRenderMode(gSYTaskmanDLHeads[0]++, G_RM_AA_XLU_SURF, G_RM_AA_XLU_SURF2);

	lbCommonDrawSObjNoAttr(gobj);
}

// 0x80132278
void mnPlayersVSMakePortraitShadow(s32 portrait)
{
	GObj *gobj;
	SObj *sobj;
	intptr_t offsets[/* */] =
	{
		0x0, 									0x0,
		0x0, 									0x0,
		llMNPlayersPortraitsLuigiShadowSprite, 0x0,
		0x0, 									llMNPlayersPortraitsCaptainShadowSprite,
		0x0, 									0x0,
		llMNPlayersPortraitsPurinShadowSprite, llMNPlayersPortraitsNessShadowSprite
	};

	gobj = gcMakeGObjSPAfter(0, NULL, 18, GOBJ_PRIORITY_DEFAULT);
	gcAddGObjDisplay(gobj, lbCommonDrawSObjAttr, 27, GOBJ_PRIORITY_DEFAULT, ~0);
	gcAddGObjProcess(gobj, mnPlayersVSPortraitProcUpdate, nGCProcessKindFunc, 1);

	sobj = lbCommonMakeSObjForGObj(gobj, lbRelocGetFileData(Sprite*, sMNPlayersVSFiles[5], llMNPlayersPortraitsPortraitFireBgSprite));
	sobj->pos.x = (((portrait >= 6) ? portrait - 6 : portrait) * 45) + 25;
	sobj->pos.y = (((portrait >= 6) ? 1 : 0) * 43) + 36;

	mnPlayersVSSetPortraitWallpaperPosition(sobj, portrait);
	gobj->user_data.s = portrait;

	gobj = gcMakeGObjSPAfter(0, NULL, 18, GOBJ_PRIORITY_DEFAULT);
	gcAddGObjDisplay(gobj, mnPlayersVSPortraitProcDisplay, 27, GOBJ_PRIORITY_DEFAULT, ~0);
	gcAddGObjProcess(gobj, mnPlayersVSPortraitProcUpdate, nGCProcessKindFunc, 1);

	sobj = lbCommonMakeSObjForGObj(gobj, lbRelocGetFileData(Sprite*, sMNPlayersVSFiles[5], offsets[mnPlayersVSGetFighterKind(portrait)]));
	sobj->sprite.attr &= ~SP_FASTCOPY;
	sobj->sprite.attr |= SP_TRANSPARENT;

	gobj->user_data.s = portrait;
	mnPlayersVSSetPortraitWallpaperPosition(sobj, portrait);

	gobj = gcMakeGObjSPAfter(0, NULL, 18, GOBJ_PRIORITY_DEFAULT);
	gcAddGObjDisplay(gobj, lbCommonDrawSObjAttr, 27, GOBJ_PRIORITY_DEFAULT, ~0);
	gcAddGObjProcess(gobj, mnPlayersVSPortraitProcUpdate, nGCProcessKindFunc, 1);

	sobj = lbCommonMakeSObjForGObj(gobj, lbRelocGetFileData(Sprite*, sMNPlayersVSFiles[5], llMNPlayersPortraitsPortraitQuestionMarkSprite));
	sobj->sprite.attr &= ~SP_FASTCOPY;
	sobj->sprite.attr |= SP_TRANSPARENT;
	sobj->envcolor.r = 0x5B;
	sobj->envcolor.g = 0x41;
	sobj->envcolor.b = 0x33;
	sobj->sprite.red = 0xC4;
	sobj->sprite.green = 0xB9;
	sobj->sprite.blue = 0xA9;

	gobj->user_data.s = portrait;
	mnPlayersVSSetPortraitWallpaperPosition(sobj, portrait);
}

// 0x80132520
void mnPlayersVSMakePortrait(s32 portrait)
{
	GObj *portrait_gobj, *wallpaper_gobj;
	SObj *sobj;
	intptr_t offsets[/* */] =
	{
		llMNPlayersPortraitsMarioSprite,   llMNPlayersPortraitsFoxSprite,
		llMNPlayersPortraitsDonkeySprite,  llMNPlayersPortraitsSamusSprite,
		llMNPlayersPortraitsLuigiSprite,   llMNPlayersPortraitsLinkSprite,
		llMNPlayersPortraitsYoshiSprite,   llMNPlayersPortraitsCaptainSprite,
		llMNPlayersPortraitsKirbySprite,   llMNPlayersPortraitsPikachuSprite,
		llMNPlayersPortraitsPurinSprite,   llMNPlayersPortraitsNessSprite
	};

	if (mnPlayersVSCheckFighterLocked(mnPlayersVSGetFighterKind(portrait)) != FALSE)
	{
		mnPlayersVSMakePortraitShadow(portrait);
	}
	else
	{
		wallpaper_gobj = gcMakeGObjSPAfter(0, NULL, 29, GOBJ_PRIORITY_DEFAULT);
		gcAddGObjDisplay(wallpaper_gobj, lbCommonDrawSObjAttr, 36, GOBJ_PRIORITY_DEFAULT, ~0);
		wallpaper_gobj->user_data.s = portrait;
		gcAddGObjProcess(wallpaper_gobj, mnPlayersVSPortraitProcUpdate, nGCProcessKindFunc, 1);

		sobj = lbCommonMakeSObjForGObj(wallpaper_gobj, lbRelocGetFileData(Sprite*, sMNPlayersVSFiles[5], llMNPlayersPortraitsPortraitFireBgSprite));

		mnPlayersVSSetPortraitWallpaperPosition(sobj, portrait);

		portrait_gobj = gcMakeGObjSPAfter(0, NULL, 18, GOBJ_PRIORITY_DEFAULT);
		gcAddGObjDisplay(portrait_gobj, lbCommonDrawSObjAttr, 27, GOBJ_PRIORITY_DEFAULT, ~0);
		gcAddGObjProcess(portrait_gobj, mnPlayersVSPortraitProcUpdate, nGCProcessKindFunc, 1);

		sobj = lbCommonMakeSObjForGObj(portrait_gobj, lbRelocGetFileData(Sprite*, sMNPlayersVSFiles[5], offsets[mnPlayersVSGetFighterKind(portrait)]));
		sobj->sprite.attr &= ~SP_FASTCOPY;
		sobj->sprite.attr |= SP_TRANSPARENT;
		portrait_gobj->user_data.s = portrait;

		if (mnPlayersVSCheckFighterCrossed(mnPlayersVSGetFighterKind(portrait)) != FALSE)
		{
			mnPlayersVSPortraitAddCross(portrait_gobj, portrait);
		}
		mnPlayersVSSetPortraitWallpaperPosition(sobj, portrait);
	}
}

// 0x801326DC
void mnPlayersVSMakePortraitAll(void)
{
#ifdef REGION_REMIX
	s32 slot;

	/* the GObjs of the previous CSS visit are gone with their scene */
	memset(sMNPlayersVSTwelveCBStockIcons, 0, sizeof(sMNPlayersVSTwelveCBStockIcons));
	memset(sMNPlayersVSTwelveCBCrossGObjs, 0, sizeof(sMNPlayersVSTwelveCBCrossGObjs));
	mnRemixTwelveCBStockManualReset();
	sMNPlayersVSStockModeFgmBuffer = 0;

	if (gmRemixTwelveCBIsActive() != FALSE)
	{
		for (slot = 0; slot < MNREMIX_TCB_SLOTS; slot++)
		{
			sMNPlayersVSTwelveCBPortraitGObjs[slot] = NULL;
		}
		memset(sMNPlayersVSTwelveCBDefeatedGObjs, 0, sizeof(sMNPlayersVSTwelveCBDefeatedGObjs));
		memset(sMNPlayersVSTwelveCBSetArrowGObjs, 0, sizeof(sMNPlayersVSTwelveCBSetArrowGObjs));
		sMNPlayersVSTwelveCBResetGObj = NULL;
		sMNPlayersVSTwelveCBCrownGObj = NULL;
		sMNPlayersVSTwelveCBPortrait[0] = sMNPlayersVSTwelveCBStartPortrait[0];
		sMNPlayersVSTwelveCBPortrait[1] = sMNPlayersVSTwelveCBStartPortrait[1];
		sMNPlayersVSTwelveCBLegendSide[0] = -1;
		sMNPlayersVSTwelveCBLegendSide[1] = -1;
		mnRemixTwelveCBCustomLegendReset();
		mnRemixCssIndicatorsReset();

		for (slot = 0; slot < MNREMIX_TCB_SLOTS; slot++)
		{
			mnPlayersVSMakeTwelveCBPortrait(slot, TRUE);
		}
		return;
	}
	mnRemixCssBonusReset();
	mnRemixCssIndicatorsReset();

	for (slot = 0; slot < REMIX_CSS_NUM_SLOTS; slot++)
	{
		mnPlayersVSMakeRemixPortrait(slot);
	}
	mnRemixCssBonusMakeBookend(sMNPlayersVSFiles[11], 18, 27);
	mnRemixCssRandomMakeBookend(sMNPlayersVSFiles[11], 18, 27);
#else
	s32 i;

	for (i = nFTKindPlayableStart; i <= nFTKindPlayableEnd; i++)
	{
		mnPlayersVSMakePortrait(i);
	}
#endif
}

// 0x8013271C
void mnPlayersVSMakeTeamSelect(s32 team, s32 player)
{
	GObj *gobj;
	SObj *sobj;

	intptr_t offsets[/* */] =
	{
		llMNPlayersCommonRedLabelSprite,
		llMNPlayersCommonBlueLabelSprite,
		llMNPlayersCommonGreenLabelSprite
	};

	gobj = sMNPlayersVSSlots[player].team_color_button = gcMakeGObjSPAfter(0, NULL, 27, GOBJ_PRIORITY_DEFAULT);
	gcAddGObjDisplay(gobj, lbCommonDrawSObjAttr, 34, GOBJ_PRIORITY_DEFAULT, ~0);

	sobj = lbCommonMakeSObjForGObj(gobj, lbRelocGetFileData(Sprite*, sMNPlayersVSFiles[0], MNPLAYERSVS_TEAM_BUTTON_OFFSET(offsets, team)));
	sobj->pos.x = (mnPlayersVSGetPanelIndex(player) * 69) + MNPLAYERSVS_TEAM_BUTTON_X;
	sobj->pos.y = 131.0F;
	sobj->sprite.attr &= ~SP_FASTCOPY;
	sobj->sprite.attr |= SP_TRANSPARENT;
}

// 0x80132824
void mnPlayersVSDestroyTeamSelect(s32 player)
{
	if (sMNPlayersVSSlots[player].team_color_button != NULL)
	{
		gcEjectGObj(sMNPlayersVSSlots[player].team_color_button);
		sMNPlayersVSSlots[player].team_color_button = NULL;
	}
}

// 0x80132878
void mnPlayersVSUpdateTeamSelect(s32 team, s32 player)
{
	mnPlayersVSDestroyTeamSelect(player);
	mnPlayersVSMakeTeamSelect(team, player);
}

// 0x801328AC
void mnPlayersVSDestroyTeamSelectAll(void)
{
	s32 player;

	for (player = 0; player < ARRAY_COUNT(sMNPlayersVSSlots); player++)
	{
		if (sMNPlayersVSSlots[player].team_color_button != NULL)
		{
			gcEjectGObj(sMNPlayersVSSlots[player].team_color_button);
			sMNPlayersVSSlots[player].team_color_button = NULL;
		}
	}
}

// 0x80132904
void mnPlayersVSMakeTeamSelectAll(void)
{
	s32 player;

	mnPlayersVSDestroyTeamSelectAll();

	for (player = 0; player < ARRAY_COUNT(sMNPlayersVSSlots); player++)
	{
		mnPlayersVSMakeTeamSelect(sMNPlayersVSSlots[player].team, player);
	}
}

// 0x8013295C
void mnPlayersVSUpdatePlayerKindSelect(GObj *gobj, s32 player, s32 pkind)
{
	SObj *sobj;
	f32 x = (mnPlayersVSGetPanelIndex(player) * 69) + 64;
	f32 y = 131.0F;

	intptr_t offsets[/* */] =
	{
		llMNPlayersCommonHmnLabelSprite,
		llMNPlayersCommonCPLabelSprite,
		llMNPlayersCommonNALabelSprite
	};

	gcRemoveSObjAll(gobj);

	sobj = lbCommonMakeSObjForGObj(gobj, lbRelocGetFileData(Sprite*, sMNPlayersVSFiles[0], offsets[pkind]));
	sobj->pos.x = x;
	sobj->pos.y = y;
	sobj->sprite.attr &= ~SP_FASTCOPY;
	sobj->sprite.attr |= SP_TRANSPARENT;
}

#ifdef REGION_REMIX
/* A table offset of 0 means the Remix fighter has no VS name or logo texture, so nothing is drawn. */
void mnPlayersVSMakeRemixNameAndEmblem(GObj *gobj, s32 player, s32 fkind)
{
	SObj *sobj;

	if (((u32)fkind >= REMIX_CSS_NUM_CHARACTERS) || (kRemixCssLogoOffset[fkind] == 0) || (kRemixCssNameOffset[fkind] == 0))
	{
		return;
	}
	gcRemoveSObjAll(gobj);

	sobj = lbCommonMakeSObjForGObj(gobj, lbRelocGetFileData(Sprite*, sMNPlayersVSFiles[2], kRemixCssLogoOffset[fkind]));
	sobj->pos.x = (mnPlayersVSGetPanelIndex(player) * 69) + 24;
	sobj->pos.y = 143.0F;
	sobj->sprite.attr &= ~SP_FASTCOPY;
	sobj->sprite.attr |= SP_TRANSPARENT;

	if (sMNPlayersVSSlots[player].pkind == nFTPlayerKindMan)
	{
		sobj->sprite.red = 0x1E;
		sobj->sprite.green = 0x1E;
		sobj->sprite.blue = 0x1E;
	}
	else
	{
		sobj->sprite.red = 0x44;
		sobj->sprite.green = 0x44;
		sobj->sprite.blue = 0x44;
	}
	sobj = lbCommonMakeSObjForGObj(gobj, lbRelocGetFileData(Sprite*, sMNPlayersVSFiles[0], kRemixCssNameOffset[fkind]));
	sobj->pos.x = (mnPlayersVSGetPanelIndex(player) * 69) + 22;
	sobj->pos.y = 201.0F;
	sobj->sprite.attr &= ~SP_FASTCOPY;
	sobj->sprite.attr |= SP_TRANSPARENT;
}
#endif

// 0x80132A14
void mnPlayersVSMakeNameAndEmblem(GObj *gobj, s32 player, s32 fkind)
{
#ifdef REGION_REMIX
	mnPlayersVSMakeRemixNameAndEmblem(gobj, player, fkind);
#else
	SObj *sobj;
	Vec2f pos[/* */] =
	{
		{ 21.0F, 21.0F }, {  7.0F, 25.0F },
		{  6.0F, 24.0F }, { 22.0F, 21.0F },
		{ 21.0F, 21.0F }, { 21.0F, 26.0F },
		{ 27.0F, 21.0F }, {  3.0F, 24.0F },
		{ 23.0F, 20.0F }, { 23.0F, 21.0F },
		{ 23.0F, 21.0F }, { 23.0F, 21.0F }
	};
	intptr_t emblem_offsets[/* */] =
	{
		llFTEmblemSpritesMarioSprite,		llFTEmblemSpritesFoxSprite,
		llFTEmblemSpritesDonkeySprite, 		llFTEmblemSpritesMetroidSprite,
		llFTEmblemSpritesMarioSprite,		llFTEmblemSpritesZeldaSprite,
		llFTEmblemSpritesYoshiSprite,		llFTEmblemSpritesFZeroSprite,
		llFTEmblemSpritesKirbySprite, 		llFTEmblemSpritesPMonstersSprite,
		llFTEmblemSpritesPMonstersSprite,	llFTEmblemSpritesMotherSprite
	};
	intptr_t name_offsets[/* */] =
	{
		llMNPlayersCommonMarioTextSprite,      llMNPlayersCommonFoxTextSprite,
		llMNPlayersCommonDKTextSprite,         llMNPlayersCommonSamusTextSprite,
		llMNPlayersCommonLuigiTextSprite,      llMNPlayersCommonLinkTextSprite,
		llMNPlayersCommonYoshiTextSprite,      llMNPlayersCommonCaptainFalconTextSprite,
		llMNPlayersCommonKirbyTextSprite,      llMNPlayersCommonPikachuTextSprite,
		llMNPlayersCommonJigglypuffTextSprite, llMNPlayersCommonNessTextSprite
	};

	if (fkind != nFTKindNull)
	{
		gcRemoveSObjAll(gobj);

		sobj = lbCommonMakeSObjForGObj(gobj, lbRelocGetFileData(Sprite*, sMNPlayersVSFiles[2], emblem_offsets[fkind]));
		sobj->pos.x = (mnPlayersVSGetPanelIndex(player) * 69) + 24;
		sobj->pos.y = 143.0F;
		sobj->sprite.attr &= ~SP_FASTCOPY;
		sobj->sprite.attr |= SP_TRANSPARENT;

		if (sMNPlayersVSSlots[player].pkind == nFTPlayerKindMan)
		{
			sobj->sprite.red = 0x1E;
			sobj->sprite.green = 0x1E;
			sobj->sprite.blue = 0x1E;
		}
		else
		{
			sobj->sprite.red = 0x44;
			sobj->sprite.green = 0x44;
			sobj->sprite.blue = 0x44;
		}
		sobj = lbCommonMakeSObjForGObj(gobj, lbRelocGetFileData(Sprite*, sMNPlayersVSFiles[0], name_offsets[fkind]));
		sobj->pos.x = (mnPlayersVSGetPanelIndex(player) * 69) + 22;
		sobj->pos.y = 201.0F;
		sobj->sprite.attr &= ~SP_FASTCOPY;
		sobj->sprite.attr |= SP_TRANSPARENT;
	}
#endif
}

// 0x80132BF4
void mnPlayersVSUpdateShutter(s32 player)
{
	// Left door
	SObjGetStruct(sMNPlayersVSSlots[player].panel_doors)->pos.x = ((mnPlayersVSGetPanelIndex(player) * 69) - 19) + sMNPlayersVSSlots[player].door_offset;

	// Right door
	SObjGetStruct(sMNPlayersVSSlots[player].panel_doors)->next->pos.x = ((mnPlayersVSGetPanelIndex(player) * 69) + 88) - sMNPlayersVSSlots[player].door_offset;
}

// 0x80132C6C
void mnPlayersVSShutterProcUpdate(GObj *gobj)
{
	s32 player = gobj->user_data.s;
	s32 delta = 2, max = 41, min = 0;

	if (sMNPlayersVSSlots[player].pkind == nFTPlayerKindNot)
	{
		if (sMNPlayersVSSlots[player].door_offset == delta)
		{
			/* leftover check */
		}
		if (sMNPlayersVSSlots[player].door_offset < max)
		{
			sMNPlayersVSSlots[player].door_offset += delta;

			if (sMNPlayersVSSlots[player].door_offset >= max)
			{
				sMNPlayersVSSlots[player].door_offset = max;
				func_800269C0_275C0(nSYAudioFGMPlayerSlotClose);
			}
			mnPlayersVSUpdateShutter(player);
		}
	}
	else
	{
		if (sMNPlayersVSSlots[player].door_offset == min)
		{
			/* leftover check */
		}
		if (sMNPlayersVSSlots[player].door_offset > min)
		{
			sMNPlayersVSSlots[player].door_offset -= delta;

			if (sMNPlayersVSSlots[player].door_offset < min)
			{
				sMNPlayersVSSlots[player].door_offset = min;
			}
			mnPlayersVSUpdateShutter(player);
		}
	}
}

// 0x80132D1C
void mnPlayersVSMakePortraitCamera(void)
{
	CObj *cobj = CObjGetStruct
	(
		gcMakeCameraGObj
		(
			nGCCommonKindSceneCamera,
			NULL,
			16,
			GOBJ_PRIORITY_DEFAULT,
			lbCommonDrawSprite,
			70,
			COBJ_MASK_DLLINK(27),
			~0,
			FALSE,
			nGCProcessKindFunc,
			NULL,
			1,
			FALSE
		)
	);
	syRdpSetViewport(&cobj->viewport, 10.0F, 10.0F, 310.0F, 230.0F);
}

// 0x80132DBC
void mnPlayersVSMakePortraitWallpaperCamera(void)
{
	CObj *cobj = CObjGetStruct
	(
		gcMakeCameraGObj
		(
			nGCCommonKindSceneCamera,
			NULL,
			16,
			GOBJ_PRIORITY_DEFAULT,
			lbCommonDrawSprite,
			75,
			COBJ_MASK_DLLINK(36),
			~0,
			FALSE,
			nGCProcessKindFunc,
			NULL,
			1,
			FALSE
		)
	);
	syRdpSetViewport(&cobj->viewport, 10.0F, 10.0F, 310.0F, 230.0F);
}

// 0x80132E5C
void mnPlayersVSMakePortraitFlashCamera(void)
{
	CObj *cobj = CObjGetStruct
	(
		gcMakeCameraGObj
		(
			nGCCommonKindSceneCamera,
			NULL,
			16,
			GOBJ_PRIORITY_DEFAULT,
			lbCommonDrawSprite,
			73,
			COBJ_MASK_DLLINK(37),
			~0,
			FALSE,
			nGCProcessKindFunc,
			NULL,
			1,
			FALSE
		)
	);
	syRdpSetViewport(&cobj->viewport, 10.0F, 10.0F, 310.0F, 230.0F);
}

// 0x80132EFC
void mnPlayersVSMakeGateCamera(void)
{
	CObj *cobj = CObjGetStruct
	(
		gcMakeCameraGObj
		(
			nGCCommonKindSceneCamera,
			NULL,
			16,
			GOBJ_PRIORITY_DEFAULT,
			lbCommonDrawSprite,
			40,
			COBJ_MASK_DLLINK(29),
			~0,
			FALSE,
			nGCProcessKindFunc,
			NULL,
			1,
			FALSE
		)
	);
	syRdpSetViewport(&cobj->viewport, 10.0F, 10.0F, 310.0F, 230.0F);
}

// 0x80132F9C
void mnPlayersVSMakePlayerKindSelectCamera(void)
{
	CObj *cobj = CObjGetStruct
	(
		gcMakeCameraGObj
		(
			nGCCommonKindSceneCamera,
			NULL,
			16,
			GOBJ_PRIORITY_DEFAULT,
			lbCommonDrawSprite,
			35,
			COBJ_MASK_DLLINK(30),
			~0,
			FALSE,
			nGCProcessKindFunc,
			NULL,
			1,
			FALSE
		)
	);
	syRdpSetViewport(&cobj->viewport, 10.0F, 10.0F, 310.0F, 230.0F);
}

// 0x8013303C
void mnPlayersVSMakePlayerKindCamera(void)
{
	CObj *cobj = CObjGetStruct
	(
		gcMakeCameraGObj
		(
			nGCCommonKindSceneCamera,
			NULL,
			16,
			GOBJ_PRIORITY_DEFAULT,
			lbCommonDrawSprite,
			50,
			COBJ_MASK_DLLINK(28),
			~0,
			FALSE,
			nGCProcessKindFunc,
			NULL,
			1,
			FALSE
		)
	);
	syRdpSetViewport(&cobj->viewport, 10.0F, 10.0F, 310.0F, 230.0F);
}

// 0x801330DC
void mnPlayersVSMakeTeamSelectCamera(void)
{
	CObj *cobj = CObjGetStruct
	(
		gcMakeCameraGObj
		(
			nGCCommonKindSceneCamera,
			NULL,
			16,
			GOBJ_PRIORITY_DEFAULT,
			lbCommonDrawSprite,
			45,
			COBJ_MASK_DLLINK(34),
			~0,
			FALSE,
			nGCProcessKindFunc,
			NULL,
			1,
			FALSE
		)
	);
	syRdpSetViewport(&cobj->viewport, 10.0F, 10.0F, 310.0F, 230.0F);
}

// 0x8013317C
void mnPlayersVSShutter1PProcDisplay(GObj *gobj)
{
	lbCommonSetSpriteScissor(22, 88, 126, 217);
	lbCommonDrawSObjAttr(gobj);
	lbCommonSetSpriteScissor(10, 310, 10, 230);
}

// 0x801331C8
void mnPlayersVSShutter2PProcDisplay(GObj *gobj)
{
	lbCommonSetSpriteScissor(91, 157, 126, 217);
	lbCommonDrawSObjAttr(gobj);
	lbCommonSetSpriteScissor(10, 310, 10, 230);
}

// 0x80133214
void mnPlayersVSShutter3PProcDisplay(GObj *gobj)
{
	lbCommonSetSpriteScissor(160, 226, 126, 217);
	lbCommonDrawSObjAttr(gobj);
	lbCommonSetSpriteScissor(10, 310, 10, 230);
}

// 0x80133260
void mnPlayersVSShutter4PProcDisplay(GObj *gobj)
{
	lbCommonSetSpriteScissor(229, 295, 126, 217);
	lbCommonDrawSObjAttr(gobj);
	lbCommonSetSpriteScissor(10, 310, 10, 230);
}

// 0x801332AC
void mnPlayersVSSetGateLUT(GObj *gobj, s32 player, s32 pkind)
{
	SObj *sobj;
	intptr_t man_offsets[/* */] =
	{
		llMNPlayersCommonGateMan1PLUT, llMNPlayersCommonGateMan2PLUT,
		llMNPlayersCommonGateMan3PLUT, llMNPlayersCommonGateMan4PLUT
	};
	intptr_t com_offsets[/* */] =
	{
		llMNPlayersCommonGateCom1PLUT, llMNPlayersCommonGateCom2PLUT,
		llMNPlayersCommonGateCom3PLUT, llMNPlayersCommonGateCom4PLUT
	};
	SYColorRGB colors[/* */] =
	{
		{ 0xFF, 0x7E, 0x7E },
		{ 0xB3, 0xB3, 0xFF },
		{ 0xEB, 0xDB, 0x7A },
		{ 0x96, 0xCC, 0x96 }
	};

	sobj = SObjGetStruct(gobj);

	if (pkind == nFTPlayerKindMan)
	{
		SObjGetSprite(sobj)->LUT = PORT_REGISTER(lbRelocGetFileData(void*, sMNPlayersVSFiles[0], man_offsets[player]));
	}
	else SObjGetSprite(sobj)->LUT = PORT_REGISTER(lbRelocGetFileData(void*, sMNPlayersVSFiles[0], com_offsets[player]));
}

// 0x80133378
void mnPlayersVSMakePlayerKindSelect(s32 player)
{
	GObj *gobj;

	intptr_t offsets[/* */] =
	{
		llMNPlayersCommonHmnLabelSprite,
		llMNPlayersCommonCPLabelSprite,
		llMNPlayersCommonNALabelSprite
	};

	sMNPlayersVSSlots[player].type_button = gobj = lbCommonMakeSpriteGObj
	(
		0,
		NULL,
		24,
		GOBJ_PRIORITY_DEFAULT,
		lbCommonDrawSObjAttr,
		30,
		GOBJ_PRIORITY_DEFAULT,
		~0,
		lbRelocGetFileData
		(
			Sprite*,
			sMNPlayersVSFiles[0],
			offsets[sMNPlayersVSSlots[player].pkind]
		),
		nGCProcessKindFunc,
		NULL,
		1
	);
	SObjGetStruct(gobj)->pos.x = (mnPlayersVSGetPanelIndex(player) * 69) + 64;
	SObjGetStruct(gobj)->pos.y = 131.0F;
	SObjGetStruct(gobj)->sprite.attr &= ~SP_FASTCOPY;
	SObjGetStruct(gobj)->sprite.attr |= SP_TRANSPARENT;
}

// 0x801334A8
void mnPlayersVSMakePlayerKind(s32 player)
{
	GObj *gobj;
	SObj *sobj;

	intptr_t offsets[/* */] =
	{
		llMNPlayersCommon1PTextSprite, llMNPlayersCommon2PTextSprite,
		llMNPlayersCommon3PTextSprite, llMNPlayersCommon4PTextSprite
	};
	f32 pos_x[/* */] = { 8.0F, 5.0F, 5.0F, 5.0F };

	sMNPlayersVSSlots[player].type = gobj = gcMakeGObjSPAfter(0, NULL, 22, GOBJ_PRIORITY_DEFAULT);
	gcAddGObjDisplay(gobj, lbCommonDrawSObjAttr, 28, GOBJ_PRIORITY_DEFAULT, ~0);

	if (sMNPlayersVSSlots[player].pkind == nFTPlayerKindCom)
	{
		sobj = lbCommonMakeSObjForGObj(gobj, lbRelocGetFileData(Sprite*, sMNPlayersVSFiles[0], llMNPlayersCommonCPTextSprite));
		sobj->pos.x = ((mnPlayersVSGetPanelIndex(player) * 69) + 26);
	}
	else
	{
		sobj = lbCommonMakeSObjForGObj(gobj, lbRelocGetFileData(Sprite*, sMNPlayersVSFiles[0], offsets[player]));
		sobj->pos.x = pos_x[player] + ((mnPlayersVSGetPanelIndex(player) * 69) + 22);
	}
	sobj->sprite.attr &= ~SP_FASTCOPY;
	sobj->sprite.attr |= SP_TRANSPARENT;
	sobj->sprite.red = 0x00;
	sobj->sprite.green = 0x00;
	sobj->sprite.blue = 0x00;
	sobj->pos.y = 131.0F;
}

// 0x8013365C
void mnPlayersVSMakeGate(s32 player)
{
	GObj *gobj;
	SObj *sobj;

	intptr_t offsets[/* */] =
	{
		llMNPlayersCommon1PTextSprite, llMNPlayersCommon2PTextSprite,
		llMNPlayersCommon3PTextSprite, llMNPlayersCommon4PTextSprite
	};
	f32 pos_x[/* */] = { 8.0F, 5.0F, 5.0F, 5.0F };
	
	void (*proc_displays[/* */])(GObj*) =
	{
		mnPlayersVSShutter1PProcDisplay,
		mnPlayersVSShutter2PProcDisplay,
		mnPlayersVSShutter3PProcDisplay,
		mnPlayersVSShutter4PProcDisplay
	};
	s32 color_ids[/* */] = { 0, 1, 2, 3 };
	s32 start_x;
	s32 panel_index = mnPlayersVSGetPanelIndex(player);

	sMNPlayersVSSlots[player].panel = gobj = lbCommonMakeSpriteGObj
	(
		0,
		NULL,
		22,
		GOBJ_PRIORITY_DEFAULT,
		lbCommonDrawSObjAttr,
		28,
		GOBJ_PRIORITY_DEFAULT,
		~0,
		lbRelocGetFileData
		(
			Sprite*,
			sMNPlayersVSFiles[0],
			llMNPlayersCommonRedCardSprite
		),
		nGCProcessKindFunc,
		NULL,
		1
	);
	start_x = mnPlayersVSGetPanelIndex(player) * 69;

	SObjGetStruct(gobj)->pos.x = start_x + 22;
	SObjGetStruct(gobj)->pos.y = 126.0F;
	SObjGetStruct(gobj)->sprite.attr &= ~SP_FASTCOPY;
	SObjGetStruct(gobj)->sprite.attr |= SP_TRANSPARENT;

	if (sMNPlayersVSIsTeamBattle == FALSE)
	{
		mnPlayersVSSetGateLUT
		(
			gobj,
			color_ids[player],
			sMNPlayersVSSlots[player].pkind
		);
	}
	else mnPlayersVSSetGateLUT
	(
		gobj,
		MNPLAYERSVS_TEAM_COLOR(sMNPlayersVSSlots[player].team),
		sMNPlayersVSSlots[player].pkind
	);

	mnPlayersVSMakePlayerKind(player);

	gobj = lbCommonMakeSpriteGObj
	(
		0,
		NULL,
		23,
		GOBJ_PRIORITY_DEFAULT,
		proc_displays[panel_index],
		29,
		GOBJ_PRIORITY_DEFAULT,
		~0,
		lbRelocGetFileData
		(
			Sprite*,
			sMNPlayersVSFiles[0],
			llMNPlayersCommonSmashLogoCardLeftSprite
		),
		nGCProcessKindFunc,
		mnPlayersVSShutterProcUpdate,
		1
	);
	gobj->user_data.s = player;

	SObjGetStruct(gobj)->pos.x = start_x - 19;
	SObjGetStruct(gobj)->pos.y = 126.0F;
	SObjGetStruct(gobj)->sprite.attr &= ~SP_FASTCOPY;
	SObjGetStruct(gobj)->sprite.attr |= SP_TRANSPARENT;

	sMNPlayersVSSlots[player].panel_doors = gobj;

	sobj = lbCommonMakeSObjForGObj(gobj, lbRelocGetFileData(Sprite*, sMNPlayersVSFiles[0], llMNPlayersCommonSmashLogoCardRightSprite));
	sobj->pos.x = start_x + 88;
	sobj->pos.y = 126.0F;
	sobj->sprite.attr &= ~SP_FASTCOPY;
	sobj->sprite.attr |= SP_TRANSPARENT;

	sMNPlayersVSSlots[player].door_offset = 41;

	mnPlayersVSUpdateShutter(player);
	mnPlayersVSMakePlayerKindSelect(player);

	sMNPlayersVSSlots[player].name_emblem_gobj = gobj = gcMakeGObjSPAfter(0, NULL, 22, GOBJ_PRIORITY_DEFAULT);
#ifdef PORT
	sMNPlayersVSSlots[player].name_emblem_fkind = nFTKindNull;
#endif
	gcAddGObjDisplay(gobj, lbCommonDrawSObjAttr, 28, GOBJ_PRIORITY_DEFAULT, ~0);

	mnPlayersVSUpdateNameAndEmblem(player);

	if ((mnPlayersVSCheckHandicap() != FALSE) || (sMNPlayersVSSlots[player].pkind == nFTPlayerKindCom))
	{
		mnPlayersVSUpdateHandicapLevel(player);
	}
	if (sMNPlayersVSIsTeamBattle == TRUE)
	{
		mnPlayersVSMakeTeamSelect(sMNPlayersVSSlots[player].team, player);
	}
}

// 0x80133A1C
s32 mnPlayersVSGetPowerOf(s32 base, s32 exp)
{
	s32 raised = base;
	s32 i;

	if (exp == 0)
	{
		return 1;
	}
	i = exp;

	while (i > 1)
	{
		i--;
		raised *= base;
	}
	return raised;
}

// 0x80133ABC
void mnPlayersVSSetDigitColors(SObj *sobj, u32 *colors)
{
	sobj->sprite.attr &= ~SP_FASTCOPY;
	sobj->sprite.attr |= SP_TRANSPARENT;
	sobj->envcolor.r = colors[0];
	sobj->envcolor.g = colors[1];
	sobj->envcolor.b = colors[2];
	sobj->sprite.red = colors[3];
	sobj->sprite.green = colors[4];
	sobj->sprite.blue = colors[5];
}

// 0x80133B04
s32 mnPlayersVSGetNumberDigitCount(s32 number, s32 digit_count_max)
{
    s32 digit_count_curr = digit_count_max;

    while (digit_count_curr > 0)
    {
        s32 digit = (mnPlayersVSGetPowerOf(10, digit_count_curr - 1) != 0) ? number / mnPlayersVSGetPowerOf(10, digit_count_curr - 1) : 0;

        if (digit != 0)
        {
            return digit_count_curr;
        }
        else digit_count_curr--;
    }
    return 0;
}

// 0x80133BB0
void mnPlayersVSMakeGameRuleNumber(GObj *gobj, s32 number, f32 x, f32 y, u32 *colors, s32 digit_count_max, sb32 is_fixed_digit_count)
{
	intptr_t offsets[/* */] =
	{
		llMNPlayersCommon0DarkSprite,
		llMNPlayersCommon1DarkSprite,
		llMNPlayersCommon2DarkSprite,
		llMNPlayersCommon3DarkSprite,
		llMNPlayersCommon4DarkSprite,
		llMNPlayersCommon5DarkSprite,
		llMNPlayersCommon6DarkSprite,
		llMNPlayersCommon7DarkSprite,
		llMNPlayersCommon8DarkSprite,
		llMNPlayersCommon9DarkSprite
	};

	SObj *sobj;
	f32 left_x = x;
	s32 i;
	s32 digit;

	if (number < 0)
	{
		number = 0;
	}
	sobj = lbCommonMakeSObjForGObj(gobj, lbRelocGetFileData(Sprite*, sMNPlayersVSFiles[0], offsets[number % 10]));
	mnPlayersVSSetDigitColors(sobj, colors);
	left_x -= sobj->sprite.width;
	sobj->pos.x = left_x;
	sobj->pos.y = y;

	for (i = 1; i < ((is_fixed_digit_count != FALSE) ? digit_count_max : mnPlayersVSGetNumberDigitCount(number, digit_count_max)); i++)
	{
		digit = (mnPlayersVSGetPowerOf(10, i) != 0) ? number / mnPlayersVSGetPowerOf(10, i) : 0;

		sobj = lbCommonMakeSObjForGObj(gobj, lbRelocGetFileData(Sprite*, sMNPlayersVSFiles[0], offsets[digit % 10]));
		mnPlayersVSSetDigitColors(sobj, colors);
		left_x -= sobj->sprite.width;
		sobj->pos.x = left_x;
		sobj->pos.y = y;
	}
}

// 0x80133E28
void mnPlayersVSMakeTimeSetting(s32 number)
{
	u32 colors[/* */] = { 0x32, 0x1C, 0x0E, 0xFF, 0xFF, 0xFF };
	SObj *sobj;

	while (SObjGetStruct(sMNPlayersVSGameRuleGObj)->next != NULL)
	{
		gcEjectSObj(SObjGetStruct(sMNPlayersVSGameRuleGObj)->next);
	}
	if (number == 100)
	{
		sobj = lbCommonMakeSObjForGObj(sMNPlayersVSGameRuleGObj, lbRelocGetFileData(Sprite*, sMNPlayersVSFiles[0], llMNPlayersCommonInfinityDarkSprite));
		sobj->pos.x = 194.0F;
		sobj->pos.y = 24.0F;
		sobj->envcolor.r = colors[0];
		sobj->envcolor.g = colors[1];
		sobj->envcolor.b = colors[2];
		sobj->sprite.red = colors[3];
		sobj->sprite.green = colors[4];
		sobj->sprite.blue = colors[5];
		sobj->sprite.attr &= ~SP_FASTCOPY;
		sobj->sprite.attr |= SP_TRANSPARENT;
	}
	else if (number < 10)
	{
		mnPlayersVSMakeGameRuleNumber(sMNPlayersVSGameRuleGObj, number, 208.0F, 23.0F, colors, 2, FALSE);
	}
#if defined(PORT) && defined(REGION_REMIX)
	else if (mnRemixGoalPickerIsActive() != FALSE)
	{
		mnPlayersVSMakeGameRuleNumber(sMNPlayersVSGameRuleGObj, number, mnRemixGoalPickerNumberX(number), 23.0F, colors, 3, FALSE);
	}
#endif
	else mnPlayersVSMakeGameRuleNumber(sMNPlayersVSGameRuleGObj, number, 212.0F, 23.0F, colors, 2, FALSE);
}

// 0x80133FAC
void mnPlayersVSMakeTimeSelect(s32 number)
{
	GObj *gobj;
#if defined(PORT) && defined(REGION_REMIX)
	/* Computed outside lbRelocGetFileData: MSVC rejects preprocessor directives inside macro arguments. */
	intptr_t selector_offset = mnRemixGoalPickerImageOffset(llMNPlayersCommonTimeSelectorSprite);
#else
	intptr_t selector_offset = llMNPlayersCommonTimeSelectorSprite;
#endif

	if (sMNPlayersVSGameRuleGObj != NULL)
	{
		gcEjectGObj(sMNPlayersVSGameRuleGObj);
		sMNPlayersVSGameRuleGObj = NULL;
	}
	sMNPlayersVSGameRuleGObj = gobj = lbCommonMakeSpriteGObj
	(
		0,
		NULL,
		25,
		GOBJ_PRIORITY_DEFAULT,
		lbCommonDrawSObjAttr,
		26,
		GOBJ_PRIORITY_DEFAULT,
		~0,
		lbRelocGetFileData
		(
			Sprite*,
			sMNPlayersVSFiles[0],
			selector_offset
		),
		nGCProcessKindFunc,
		NULL,
		1
	);
	SObjGetStruct(gobj)->pos.x = 140.0F;
	SObjGetStruct(gobj)->pos.y = 22.0F;
	SObjGetStruct(gobj)->sprite.attr &= ~SP_FASTCOPY;
	SObjGetStruct(gobj)->sprite.attr |= SP_TRANSPARENT;

	mnPlayersVSMakeTimeSetting(sMNPlayersVSTimeValue);
}

// 0x80134094
void mnPlayersVSMakeStockSetting(s32 number)
{
	u32 colors[/* */] = { 0x32, 0x1C, 0x0E, 0xFF, 0xFF, 0xFF };

	while (SObjGetStruct(sMNPlayersVSGameRuleGObj)->next != NULL)
	{
		gcEjectSObj(SObjGetStruct(sMNPlayersVSGameRuleGObj)->next);
	}
#if defined(PORT) && defined(REGION_REMIX)
	if (gGMRemixStaminaRule != FALSE)
	{
		mnRemixVSStaminaMakeCSSValue(sMNPlayersVSGameRuleGObj, gGMRemixStaminaHP, colors);
		return;
	}
#endif
	if (number < 10)
	{
		mnPlayersVSMakeGameRuleNumber(sMNPlayersVSGameRuleGObj, number, 210.0F, 23.0F, colors, 2, FALSE);
	}
 	else mnPlayersVSMakeGameRuleNumber(sMNPlayersVSGameRuleGObj, number, 214.0F, 23.0F, colors, 2, FALSE);
}

// 0x80134198
void mnPlayersVSMakeStockSelect(s32 number)
{
	GObj *gobj;
#if defined(PORT) && defined(REGION_REMIX)
	intptr_t selector_offset = mnRemixVSStaminaCssPickerOffset(llMNPlayersCommonStockSelectorSprite);
	u32 went_down = mnRemixTagTeamCssStocksChanged(number);
	s32 port;

	/* TagTeam.asm css.adjust_current_slot_on_stock_count_change_: a panel whose slot went down shows its fighter again. */
	for (port = 0; port < GMCOMMON_PLAYERS_MAX; port++)
	{
		if (((went_down & (1U << port)) != 0) && (sMNPlayersVSSlots[port].player != NULL))
		{
			mnPlayersVSUpdateFighter(port);
		}
	}
#else
	intptr_t selector_offset = llMNPlayersCommonStockSelectorSprite;
#endif

	if (sMNPlayersVSGameRuleGObj != NULL)
	{
		gcEjectGObj(sMNPlayersVSGameRuleGObj);
		sMNPlayersVSGameRuleGObj = NULL;
	}
	sMNPlayersVSGameRuleGObj = gobj = lbCommonMakeSpriteGObj
	(
		0,
		NULL,
		25,
		GOBJ_PRIORITY_DEFAULT,
		lbCommonDrawSObjAttr,
		26,
		GOBJ_PRIORITY_DEFAULT,
		~0,
		lbRelocGetFileData
		(
			Sprite*,
			sMNPlayersVSFiles[0],
			selector_offset
		),
		nGCProcessKindFunc,
		NULL,
		1
	);
	SObjGetStruct(gobj)->pos.x = 140.0F;
	SObjGetStruct(gobj)->pos.y = 22.0F;
	SObjGetStruct(gobj)->sprite.attr &= ~SP_FASTCOPY;
	SObjGetStruct(gobj)->sprite.attr |= SP_TRANSPARENT;

	mnPlayersVSMakeStockSetting(sMNPlayersVSStockValue + 1);
}

// 0x80134284
void mnPlayersVSMakeWallpaper(void)
{
	GObj *gobj;
	SObj *sobj;

	CObj *cobj = CObjGetStruct
	(
		gcMakeCameraGObj
		(
			nGCCommonKindSceneCamera,
			NULL,
			16,
			GOBJ_PRIORITY_DEFAULT,
			lbCommonDrawSprite,
			80,
			COBJ_MASK_DLLINK(26),
			~0,
			FALSE,
			nGCProcessKindFunc,
			NULL,
			1,
			FALSE
		)
	);
	syRdpSetViewport(&cobj->viewport, 10.0F, 10.0F, 310.0F, 230.0F);

	gobj = gcMakeGObjSPAfter(0, NULL, 17, GOBJ_PRIORITY_DEFAULT);
	gcAddGObjDisplay(gobj, lbCommonDrawSObjAttr, 26, GOBJ_PRIORITY_DEFAULT, ~0);
	sobj = lbCommonMakeSObjForGObj(gobj, lbRelocGetFileData(Sprite*, sMNPlayersVSFiles[3], llMNSelectCommonStoneBackgroundSprite));
	sobj->cms = G_TX_WRAP;
	sobj->cmt = G_TX_WRAP;
	sobj->masks = 6;
	sobj->maskt = 5;
	sobj->lrs = 300;
	sobj->lrt = 220;
	sobj->pos.x = 10.0F;
	sobj->pos.y = 10.0F;
}

#ifdef PORT
/* // // // // // // // // // // // // // // // // // // // // // // // //
 * Classic Co-op — difficulty selector for the classic-context VS CSS.
 * Mirrors mnPlayers1PGameMakeLevel / MakeLevelOption (mnplayers1pgame.c),
 * relocated into the header row where the FFA/Team-Battle toggle normally
 * sits (team battle is forced off in classic context). Text sprites come
 * from dMNPlayersVSFileIDs[7]; arrows from the shared common file [0].
 * // // // // // // // // // // // // // // // // // // // // // // // */

static GObj *sMNPlayersVSClassicLevelGObj;
static s32 sMNPlayersVSClassicLevelValue;

void mnPlayersVSMakeClassicLevel(s32 level)
{
	GObj *gobj;
	SObj *sobj;

	intptr_t offsets[/* */] =
	{
		llMNPlayersDifficultyVeryEasyTextSprite,
		llMNPlayersDifficultyEasyTextSprite,
		llMNPlayersDifficultyNormalTextSprite,
		llMNPlayersDifficultyHardTextSprite,
		llMNPlayersDifficultyVeryHardTextSprite
	};
	/* Same per-glyph centering deltas as the 1P CSS table (x 204..219 around
	 * arrows at 194/269), shifted to arrows at 47/122 in the header row. */
	Vec2f pos[/* */] =
	{
		{ 57.0F, 24.0F },
		{ 72.0F, 24.0F },
		{ 62.0F, 24.0F },
		{ 72.0F, 24.0F },
		{ 58.0F, 24.0F }
	};
	SYColorRGB colors[/* */] =
	{
		{ 0x41, 0x6F, 0xE4 },
		{ 0x8D, 0xBB, 0x5A },
		{ 0xE4, 0xBE, 0x41 },
		{ 0xE4, 0x78, 0x41 },
		{ 0xE4, 0x41, 0x41 }
	};

	if (sMNPlayersVSClassicLevelGObj != NULL)
	{
		gcEjectGObj(sMNPlayersVSClassicLevelGObj);
	}
	sMNPlayersVSClassicLevelGObj = gobj = gcMakeGObjSPAfter(0, NULL, 25, GOBJ_PRIORITY_DEFAULT);
	gcAddGObjDisplay(gobj, lbCommonDrawSObjAttr, 26, GOBJ_PRIORITY_DEFAULT, ~0);

	sobj = lbCommonMakeSObjForGObj(gobj, lbRelocGetFileData(Sprite*, sMNPlayersVSFiles[7], offsets[level]));
	sobj->sprite.attr &= ~SP_FASTCOPY;
	sobj->sprite.attr |= SP_TRANSPARENT;
	sobj->pos.x = pos[level].x;
	sobj->pos.y = pos[level].y;
	sobj->sprite.red = colors[level].r;
	sobj->sprite.green = colors[level].g;
	sobj->sprite.blue = colors[level].b;
}

void mnPlayersVSClassicLevelThreadUpdate(GObj *gobj)
{
	SObj *sobj;
	s32 blink_wait = 10;

	while (TRUE)
	{
		blink_wait--;

		if (blink_wait == 0)
		{
			blink_wait = 10;
			gobj->flags = (gobj->flags == GOBJ_FLAG_HIDDEN) ? GOBJ_FLAG_NONE : GOBJ_FLAG_HIDDEN;
		}
		if (sMNPlayersVSClassicLevelValue == nSC1PGameDifficultyVeryEasy)
		{
			sobj = mnPlayersVSGetArrowSObj(gobj, 0);

			if (sobj != NULL)
			{
				gcEjectSObj(sobj);
			}
		}
		else if (mnPlayersVSGetArrowSObj(gobj, 0) == NULL)
		{
			sobj = lbCommonMakeSObjForGObj(gobj, lbRelocGetFileData(Sprite*, sMNPlayersVSFiles[0], llMNPlayersCommonArrowLSprite));
			sobj->pos.x = 47.0F;
			sobj->pos.y = 23.0F;
			sobj->sprite.attr &= ~SP_FASTCOPY;
			sobj->sprite.attr |= SP_TRANSPARENT;
			sobj->user_data.s = 0;
		}
		if (sMNPlayersVSClassicLevelValue == nSC1PGameDifficultyVeryHard)
		{
			sobj = mnPlayersVSGetArrowSObj(gobj, 1);

			if (sobj != NULL)
			{
				gcEjectSObj(sobj);
			}
		}
		else if (mnPlayersVSGetArrowSObj(gobj, 1) == NULL)
		{
			sobj = lbCommonMakeSObjForGObj(gobj, lbRelocGetFileData(Sprite*, sMNPlayersVSFiles[0], llMNPlayersCommonArrowRSprite));
			sobj->pos.x = 122.0F;
			sobj->pos.y = 23.0F;
			sobj->sprite.attr &= ~SP_FASTCOPY;
			sobj->sprite.attr |= SP_TRANSPARENT;
			sobj->user_data.s = 1;
		}
		gcSleepCurrentGObjThread(1);
	}
}

void mnPlayersVSMakeClassicLevelOption(void)
{
	GObj *gobj = gcMakeGObjSPAfter(0, NULL, 25, GOBJ_PRIORITY_DEFAULT);

	gcAddGObjDisplay(gobj, lbCommonDrawSObjAttr, 26, GOBJ_PRIORITY_DEFAULT, ~0);
	gcAddGObjProcess(gobj, mnPlayersVSClassicLevelThreadUpdate, nGCProcessKindThread, 1);
	mnPlayersVSMakeClassicLevel(sMNPlayersVSClassicLevelValue);
}

/* Hit tests for the classic difficulty arrows, matching the cursor-range
 * convention used by mnPlayersVSCheckTimeArrowL/RInRange (cursor hotspot is
 * sobj->pos + (20, 3); arrow zones are 20px wide). */
sb32 mnPlayersVSCheckClassicLevelArrowLInRange(GObj *gobj)
{
	SObj *sobj = SObjGetStruct(gobj);
	f32 pos_y = sobj->pos.y + 3.0F;
	f32 pos_x = sobj->pos.x + 20.0F;

	if ((pos_y < 12.0F) || (pos_y > 35.0F))
	{
		return FALSE;
	}
	return ((pos_x >= 47.0F) && (pos_x <= 67.0F)) ? TRUE : FALSE;
}

sb32 mnPlayersVSCheckClassicLevelArrowRInRange(GObj *gobj)
{
	SObj *sobj = SObjGetStruct(gobj);
	f32 pos_y = sobj->pos.y + 3.0F;
	f32 pos_x = sobj->pos.x + 20.0F;

	if ((pos_y < 12.0F) || (pos_y > 35.0F))
	{
		return FALSE;
	}
	return ((pos_x >= 122.0F) && (pos_x <= 142.0F)) ? TRUE : FALSE;
}

/* A-press handler for the difficulty arrows. Returns TRUE if consumed. */
sb32 mnPlayersVSCheckClassicLevelArrowPress(GObj *gobj)
{
	extern int port_classic_coop_context(void);

	if (!port_classic_coop_context())
	{
		return FALSE;
	}
	if (mnPlayersVSCheckClassicLevelArrowRInRange(gobj) != FALSE)
	{
		if (sMNPlayersVSClassicLevelValue < nSC1PGameDifficultyVeryHard)
		{
			func_800269C0_275C0(nSYAudioFGMMenuScroll2);
			mnPlayersVSMakeClassicLevel(++sMNPlayersVSClassicLevelValue);
		}
		return TRUE;
	}
	if (mnPlayersVSCheckClassicLevelArrowLInRange(gobj) != FALSE)
	{
		if (sMNPlayersVSClassicLevelValue > nSC1PGameDifficultyVeryEasy)
		{
			func_800269C0_275C0(nSYAudioFGMMenuScroll2);
			mnPlayersVSMakeClassicLevel(--sMNPlayersVSClassicLevelValue);
		}
		return TRUE;
	}
	return FALSE;
}
#endif /* PORT */

// 0x801343B0
void mnPlayersVSMakeLabels(void)
{
	GObj *gobj;
	SObj *sobj;
	s32 unused;

	intptr_t offsets[/* */] =
	{
		llMNPlayersGameModesFreeForAllTextSprite,
		llMNPlayersGameModesTeamBattleTextSprite
	};
	SYColorRGB colors[/* */] =
	{
		{ 0xE3, 0xAC, 0x04 },
		{ 0x61, 0xAD, 0x49 }
	};
#if defined(PORT) && defined(REGION_REMIX)
	/* Computed outside lbRelocGetFileData: MSVC rejects preprocessor directives inside macro arguments. */
	intptr_t header_offset = mnPlayersVSGetModeHeaderOffset(offsets[sMNPlayersVSIsTeamBattle]);
#else
	intptr_t header_offset = offsets[sMNPlayersVSIsTeamBattle];
#endif

#ifdef PORT
	{
		/* Classic Co-op context: the FFA/Team-Battle toggle is meaningless
		 * (team battle forced off), so the difficulty selector takes its
		 * header slot. sMNPlayersVSGameModeGObj stays NULL — the game-mode
		 * hit zone is disabled in mnPlayersVSCursorProcUpdate. */
		extern int port_classic_coop_context(void);
		if (port_classic_coop_context())
		{
			mnPlayersVSMakeClassicLevelOption();
			goto make_rule_selector;
		}
	}
#endif
	gobj = lbCommonMakeSpriteGObj
	(
		0,
		NULL,
		25,
		GOBJ_PRIORITY_DEFAULT,
		lbCommonDrawSObjAttr,
		26,
		GOBJ_PRIORITY_DEFAULT,
		~0,
		lbRelocGetFileData
		(
			Sprite*,
			sMNPlayersVSFiles[4],
			header_offset
		),
		nGCProcessKindFunc,
		NULL,
		1
	);
	SObjGetStruct(gobj)->pos.x = 27.0F;
	SObjGetStruct(gobj)->pos.y = 24.0F;
	SObjGetStruct(gobj)->sprite.attr &= ~SP_FASTCOPY;
	SObjGetStruct(gobj)->sprite.attr |= SP_TRANSPARENT;
	SObjGetStruct(gobj)->sprite.red = colors[sMNPlayersVSIsTeamBattle].r;
	SObjGetStruct(gobj)->sprite.green = colors[sMNPlayersVSIsTeamBattle].g;
	SObjGetStruct(gobj)->sprite.blue = colors[sMNPlayersVSIsTeamBattle].b;
	sMNPlayersVSGameModeGObj = gobj;

#ifdef PORT
make_rule_selector:
#endif
	(sMNPlayersVSGameRule == SCBATTLE_GAMERULE_TIME) ? mnPlayersVSMakeTimeSelect(sMNPlayersVSTimeValue) : mnPlayersVSMakeStockSelect(sMNPlayersVSStockValue);

	gobj = lbCommonMakeSpriteGObj
	(
		0,
		NULL,
		25,
		GOBJ_PRIORITY_DEFAULT,
		lbCommonDrawSObjAttr,
		26,
		GOBJ_PRIORITY_DEFAULT,
		~0,
		lbRelocGetFileData
		(
			Sprite*,
			sMNPlayersVSFiles[0],
			llMNPlayersCommonBackButtonSprite
		),
		nGCProcessKindFunc,
		NULL,
		1
	);
	SObjGetStruct(gobj)->pos.x = 244.0F;
	SObjGetStruct(gobj)->pos.y = 23.0F;
	SObjGetStruct(gobj)->sprite.attr &= ~SP_FASTCOPY;
	SObjGetStruct(gobj)->sprite.attr |= SP_TRANSPARENT;
}

// 0x801345F0 - Unused?
void func_ovl26_801345F0(void)
{
	return;
}

// 0x801345F8 - Unused?
void func_ovl26_801345F8(void)
{
	return;
}

// 0x80134600 - Unused?
void func_ovl26_80134600(void)
{
	return;
}

// 0x80134608
s32 mnPlayersVSGetFighterKindCount(s32 fkind)
{
	s32 count = 0, i;

	for (i = 0; i < GMCOMMON_PLAYERS_MAX; i++)
	{
		if (fkind == sMNPlayersVSSlots[i].fkind)
		{
			count++;
		}
	}
	return (count != 0) ? count - 1 : count;
}

// 0x80134674
sb32 mnPlayersVSCheckCostumeUsed(s32 fkind, s32 player, s32 costume)
{
	s32 i;

	for (i = 0; i < GMCOMMON_PLAYERS_MAX; i++)
	{
		if ((player != i) && (fkind == sMNPlayersVSSlots[i].fkind) && (costume == sMNPlayersVSSlots[i].costume))
		{
			return TRUE;
		}
	}
	return FALSE;
}

// 0x8013473C - Gets the first costume not in use by another port
s32 mnPlayersVSGetFreeCostumeRoyal(s32 fkind, s32 player)
{
	s32 i, j, k, l;
	sb32 is_costume_used[GMCOMMON_PLAYERS_MAX];

	for (i = 0; i < ARRAY_COUNT(is_costume_used); i++)
	{
		is_costume_used[i] = FALSE;
	}
	for (i = 0; i < ARRAY_COUNT(sMNPlayersVSSlots); i++)
	{
		if (i != player)
		{
			if (fkind == sMNPlayersVSSlots[i].fkind)
			{
				for (j = 0; j < ARRAY_COUNT(is_costume_used); j++)
				{
#ifdef REGION_REMIX
					if (mnRemixSonicClassicFudgeCostume(player, fkind, mnPlayersVSGetCostumeCommonID(fkind, j)) == mnRemixSonicClassicFudgeCostume(i, fkind, sMNPlayersVSSlots[i].costume))
#else
					if (mnPlayersVSGetCostumeCommonID(fkind, j) ==sMNPlayersVSSlots[i].costume)
#endif
					{
						is_costume_used[j] = TRUE;
					}
				}
			}
		}
	}
	for (k = 0; k < ARRAY_COUNT(is_costume_used); k++)
	{
		if (is_costume_used[k] == FALSE)
		{
			return k;
		}
	}
	return 0;
}

// 0x8013487C
s32 mnPlayersVSGetFreeCostume(s32 fkind, s32 player)
{
	if (sMNPlayersVSIsTeamBattle == FALSE)
	{
		return mnPlayersVSGetCostumeCommonID(fkind, mnPlayersVSGetFreeCostumeRoyal(fkind, player));
	}
	else if (sMNPlayersVSIsTeamBattle == TRUE)
	{
		return MNPLAYERSVS_GET_TEAM_COSTUME(player, fkind, sMNPlayersVSSlots[player].team);
	}
	return 0;
}

// 0x801348EC
s32 mnPlayersVSGetStatusSelected(s32 fkind)
{
#ifdef REGION_REMIX
	return mnRemixCssGetSelectionStatus(fkind);
#endif
	switch (fkind)
	{
	case nFTKindFox:
	case nFTKindSamus:	
		return nFTDemoStatusWin4;

	case nFTKindDonkey:
	case nFTKindLuigi:
	case nFTKindLink:
	case nFTKindCaptain:
		return nFTDemoStatusWin1;

	case nFTKindYoshi:
	case nFTKindPurin:
	case nFTKindNess:
		return nFTDemoStatusWin2;
		
	case nFTKindMario:
	case nFTKindKirby:
		return nFTDemoStatusWin3;
		
	default:
		return nFTDemoStatusWin1;
	}
}

// 0x8013494C
void mnPlayersVSFighterProcUpdate(GObj *fighter_gobj)
{
	FTStruct *fp = ftGetStruct(fighter_gobj);
	s32 player = fp->player;

	if (sMNPlayersVSSlots[player].is_fighter_selected == TRUE)
	{
		if (DObjGetStruct(fighter_gobj)->rotate.vec.f.y < F_CLC_DTOR32(0.1F))
		{
			if (sMNPlayersVSSlots[player].is_status_selected == FALSE)
			{
				scSubsysFighterSetStatus(sMNPlayersVSSlots[player].player, mnPlayersVSGetStatusSelected(sMNPlayersVSSlots[player].fkind));

				sMNPlayersVSSlots[player].is_status_selected = TRUE;
			}
		}
		else
		{
			DObjGetStruct(fighter_gobj)->rotate.vec.f.y += F_CST_DTOR32(20.0F);

			if (DObjGetStruct(fighter_gobj)->rotate.vec.f.y > F_CLC_DTOR32(360.0F))
			{
				DObjGetStruct(fighter_gobj)->rotate.vec.f.y = 0.0F;

				scSubsysFighterSetStatus(sMNPlayersVSSlots[player].player, mnPlayersVSGetStatusSelected(sMNPlayersVSSlots[player].fkind));

				sMNPlayersVSSlots[player].is_status_selected = TRUE;
			}
		}
	}
	else
	{
		DObjGetStruct(fighter_gobj)->rotate.vec.f.y += F_CST_DTOR32(2.0F);

		if (DObjGetStruct(fighter_gobj)->rotate.vec.f.y > F_CST_DTOR32(360.0F))
		{
			DObjGetStruct(fighter_gobj)->rotate.vec.f.y -= F_CST_DTOR32(360.0F);
		}
	}
}

// 0x80134A8C
void mnPlayersVSMakeFighter(GObj *fighter_gobj, s32 player, s32 fkind, s32 costume)
{
	f32 rot_y;
	FTDesc desc = dFTManagerDefaultFighterDesc;

	if (fkind != nFTKindNull)
	{
		if (fighter_gobj != NULL)
		{
			rot_y = DObjGetStruct(fighter_gobj)->rotate.vec.f.y;
			ftManagerDestroyFighter(fighter_gobj);
		}
		else rot_y = F_CST_DTOR32(0.0F);
		
		desc.fkind = fkind;
		sMNPlayersVSSlots[player].costume = desc.costume = costume;
		desc.shade = sMNPlayersVSSlots[player].shade;
		desc.figatree_heap = sMNPlayersVSSlots[player].figatree_heap;
		desc.player = player;
#ifdef PORT
		desc.is_skip_shadow_setup = TRUE;
		/* FuncStart preloads only the vanilla playables; Remix fighters are
		 * loaded on first hover so 30 roster files do not all sit in the arena. */
		ftManagerSetupFilesAllKind(fkind);
#endif
		fighter_gobj = ftManagerMakeFighter(&desc);

		sMNPlayersVSSlots[player].player = fighter_gobj;

		gcAddGObjProcess(fighter_gobj, mnPlayersVSFighterProcUpdate, nGCProcessKindFunc, 1);

		DObjGetStruct(fighter_gobj)->translate.vec.f.x = (mnPlayersVSGetPanelIndex(player) * 840) - 1250;
		DObjGetStruct(fighter_gobj)->translate.vec.f.y = -850.0F;
#ifdef PORT
		/* Widescreen FOV expansion compresses 3D-vertex clip-x via
		 * libultraship's AdjXForAspectRatio, while the CSS panel UI
		 * draws via 2D TextureRectangle ops that skip AdjX. Pre-divide
		 * the fighter's world-x by the same factor so it lands at the
		 * original 4:3 NDC position relative to its panel. Same pattern
		 * as ifCommonPlayerMagnifyProcDisplay's arrow DObj fixup. */
		{
			f32 scale = port_widescreen_clip_x_scale();
			if (scale > 0.0F && scale < 1.0F)
			{
				DObjGetStruct(fighter_gobj)->translate.vec.f.x /= scale;
			}
		}
#endif

		DObjGetStruct(fighter_gobj)->rotate.vec.f.y = rot_y;

#ifdef PORT
		{
			f32 scale = port_fighter_scale(fkind);
			DObjGetStruct(fighter_gobj)->scale.vec.f.x = scale;
			DObjGetStruct(fighter_gobj)->scale.vec.f.y = scale;
			DObjGetStruct(fighter_gobj)->scale.vec.f.z = scale;
		}
#else
		DObjGetStruct(fighter_gobj)->scale.vec.f.x = dSCSubsysFighterScales[fkind];
		DObjGetStruct(fighter_gobj)->scale.vec.f.y = dSCSubsysFighterScales[fkind];
		DObjGetStruct(fighter_gobj)->scale.vec.f.z = dSCSubsysFighterScales[fkind];
#endif

		if (sMNPlayersVSSlots[player].pkind == nFTPlayerKindCom)
		{
			ftParamCheckSetFighterColAnimID(fighter_gobj, nGMColAnimFighterComPlayer, 0);
		}
	}
}

// 0x80134C64
void mnPlayersVSMakeFighterCamera(void)
{
	CObj *cobj = CObjGetStruct
	(
		gcMakeCameraGObj
		(
			nGCCommonKindSceneCamera,
			NULL,
			16,
			GOBJ_PRIORITY_DEFAULT,
			func_80017EC0,
			30,
			COBJ_MASK_DLLINK(18) | COBJ_MASK_DLLINK(15) |
			COBJ_MASK_DLLINK(10) | COBJ_MASK_DLLINK(9),
			~0,
			TRUE,
			nGCProcessKindFunc,
			NULL,
			1,
			FALSE
		)
	);
	syRdpSetViewport(&cobj->viewport, 10.0F, 10.0F, 310.0F, 230.0F);

	cobj->vec.eye.x = 0.0F;
	cobj->vec.eye.y = 0.0F;
	cobj->vec.eye.z = 5000.0F;

	cobj->flags = COBJ_FLAG_DLBUFFERS;

	cobj->vec.at.x = 0.0F;
	cobj->vec.at.y = 0.0F;
	cobj->vec.at.z = 0.0F;

	cobj->vec.up.x = 0.0F;
	cobj->vec.up.z = 0.0F;
	cobj->vec.up.y = 1.0F;
}

// 0x80134D54
void mnPlayersVSUpdateCursor(GObj *gobj, s32 player, s32 cursor_status)
{
	SObj *sobj;
	f32 start_pos_x, start_pos_y;
	SYColorRGBPair colors[/* */] =
	{
		{ { 0xE0, 0x15, 0x15 }, { 0x5B, 0x00, 0x00 } },
		{ { 0x00, 0x00, 0xFB }, { 0x00, 0x00, 0x52 } },
		{ { 0xCA, 0x94, 0x08 }, { 0x62, 0x3C, 0x00 } },
		{ { 0x00, 0x91, 0x00 }, { 0x00, 0x4F, 0x00 } }
	};
	intptr_t num_offsets[/* */] =
	{
		llMNPlayersCommon1PTextGradientSprite,
		llMNPlayersCommon2PTextGradientSprite,
		llMNPlayersCommon3PTextGradientSprite,
		llMNPlayersCommon4PTextGradientSprite
	};
	intptr_t cursor_offsets[/* */] =
	{
		llMNPlayersCommonCursorHandPointSprite,
		llMNPlayersCommonCursorHandGrabSprite,
		llMNPlayersCommonCursorHandHoverSprite
	};
	Vec2i pos[/* */] =
	{
		{ 7, 15 },
		{ 9, 10 },
		{ 9, 15 }
	};

	start_pos_x = SObjGetStruct(gobj)->pos.x;
	start_pos_y = SObjGetStruct(gobj)->pos.y;

	gcRemoveSObjAll(gobj);

	sobj = lbCommonMakeSObjForGObj(gobj, lbRelocGetFileData(Sprite*, sMNPlayersVSFiles[0], cursor_offsets[cursor_status]));
	sobj->pos.x = start_pos_x;
	sobj->pos.y = start_pos_y;
	sobj->sprite.attr &= ~SP_FASTCOPY;
	sobj->sprite.attr |= SP_TRANSPARENT;

	sobj = lbCommonMakeSObjForGObj(gobj, lbRelocGetFileData(Sprite*, sMNPlayersVSFiles[0], num_offsets[player]));
	sobj->pos.x = sobj->prev->pos.x + pos[cursor_status].x;
	sobj->pos.y = sobj->prev->pos.y + pos[cursor_status].y;
	sobj->sprite.attr &= ~SP_FASTCOPY;
	sobj->sprite.attr |= SP_TRANSPARENT;
	sobj->sprite.red = colors[player].prim.r;
	sobj->sprite.green = colors[player].prim.g;
	sobj->sprite.blue = colors[player].prim.b;
	sobj->envcolor.r = colors[player].env.r;
	sobj->envcolor.g = colors[player].env.g;
	sobj->envcolor.b = colors[player].env.b;
}

// 0x80134F64
sb32 mnPlayersVSCheckTimeArrowRInRange(GObj *gobj)
{
	f32 pos_x, pos_y;
	sb32 is_in_range;
	SObj *sobj;

	sobj = SObjGetStruct(gobj);

	pos_y = sobj->pos.y + 3.0F;

	is_in_range = ((pos_y < 12.0F) || (pos_y > 35.0F)) ? TRUE : FALSE;

	if (is_in_range != FALSE)
	{
		return FALSE;
	}
	pos_x = sobj->pos.x + 20.0F;

	is_in_range = ((pos_x >= 210.0F) && (pos_x <= 230.0F)) ? TRUE : FALSE;

	if (is_in_range != FALSE)
	{
		return TRUE;
	}
	else return FALSE;
}

// 0x8013502C
s32 mnPlayersVSCheckTimeArrowLInRange(GObj *gobj)
{
	f32 pos_x, pos_y;
	sb32 is_in_range;
	SObj *sobj;

	sobj = SObjGetStruct(gobj);

	pos_y = sobj->pos.y + 3.0F;

	is_in_range = ((pos_y < 12.0F) || (pos_y > 35.0F)) ? TRUE : FALSE;

	if (is_in_range != FALSE)
	{
		return FALSE;
	}
	pos_x = sobj->pos.x + 20.0F;

	is_in_range = ((pos_x >= 140.0F) && (pos_x <= 160.0F)) ? TRUE : FALSE;

	if (is_in_range != FALSE)
	{
		return TRUE;
	}
	else return FALSE;
}

// 0x801350F4 - Unused?
void func_ovl26_801350F4(void)
{
	return;
}

// 0x801350FC
void mnPlayersVSUpdateGateAll(void)
{
	s32 i;
	s32 player_ids[/* */] = { 0, 1, 2, 3 };

	if (sMNPlayersVSIsTeamBattle == FALSE)
	{
		for (i = 0; i < (ARRAY_COUNT(sMNPlayersVSSlots) + ARRAY_COUNT(player_ids)) / 2; i++)
		{
			mnPlayersVSSetGateLUT(sMNPlayersVSSlots[i].panel, player_ids[i], sMNPlayersVSSlots[i].pkind);

			if (sMNPlayersVSSlots[i].fkind != nFTKindNull)
			{
				sMNPlayersVSSlots[i].costume = mnPlayersVSGetCostumeCommonID
				(
					sMNPlayersVSSlots[i].fkind,
					mnPlayersVSGetFreeCostumeRoyal(sMNPlayersVSSlots[i].fkind, i)
				);
				sMNPlayersVSSlots[i].shade = mnPlayersVSGetShade(i);
				ftParamInitAllParts(sMNPlayersVSSlots[i].player, sMNPlayersVSSlots[i].costume, sMNPlayersVSSlots[i].shade);
			}
#if defined(PORT) && defined(REGION_REMIX)
			mnPlayersVSTagTeamRefreshQueue(i);
#endif
		}
	}
	if (sMNPlayersVSIsTeamBattle == TRUE)
	{
		for (i = 0; i < ARRAY_COUNT(sMNPlayersVSSlots); i++)
		{
			mnPlayersVSSetGateLUT
			(
				sMNPlayersVSSlots[i].panel,
				MNPLAYERSVS_TEAM_COLOR(sMNPlayersVSSlots[i].team),
				sMNPlayersVSSlots[i].pkind
			);
			if (sMNPlayersVSSlots[i].fkind != nFTKindNull)
			{
				sMNPlayersVSSlots[i].costume = MNPLAYERSVS_GET_TEAM_COSTUME(i, sMNPlayersVSSlots[i].fkind, sMNPlayersVSSlots[i].team);
				sMNPlayersVSSlots[i].shade = mnPlayersVSGetShade(i);
				ftParamInitAllParts(sMNPlayersVSSlots[i].player, sMNPlayersVSSlots[i].costume, sMNPlayersVSSlots[i].shade);
			}
#if defined(PORT) && defined(REGION_REMIX)
			mnPlayersVSTagTeamRefreshQueue(i);
#endif
		}
	}
}

// 0x80135270
sb32 mnPlayersVSCheckGameModeInRange(GObj *gobj)
{
	f32 pos_x, pos_y;
	sb32 is_in_range;
	SObj *sobj;

#if defined(PORT) && defined(REGION_REMIX)
	/* VsRemixMenu.asm (hook 0x80135270): the 12-Character Battle cannot switch to Team Battle. */
	if (gmRemixTwelveCBIsActive() != FALSE)
	{
		return FALSE;
	}
#endif

	sobj = SObjGetStruct(gobj);

	pos_x = sobj->pos.x + 20.0F;
	is_in_range = ((pos_x >= 27.0F) && (pos_x <= 137.0F)) ? TRUE : FALSE;

	if (is_in_range != FALSE)
	{
		pos_y = sobj->pos.y + 3.0F;
		is_in_range = ((pos_y >= 14.0F) && (pos_y <= 35.0F)) ? TRUE : FALSE;

		if (is_in_range != FALSE)
		{
			return TRUE;
		}
	}
	return FALSE;
}

// 0x80135334
void mnPlayersVSUpdateGameMode(void)
{
	GObj *gobj;
	SObj *sobj;
	s32 i;

	intptr_t offsets[/* */] =
	{
		llMNPlayersGameModesFreeForAllTextSprite,
		llMNPlayersGameModesTeamBattleTextSprite
	};
	SYColorRGB colors[/* */] =
	{
		{ 0xE3, 0xAC, 0x04 },
		{ 0x61, 0xAD, 0x49 }
	};

	gobj = sMNPlayersVSGameModeGObj;

#if defined(PORT) && defined(REGION_REMIX)
	/* Smashketball.asm enable_toggling_mode_ (hook 0x8013537C): the button flips the Smashketball type, not the teams. */
	if (mnRemixCssModeIsSmashketball() != FALSE)
	{
		mnRemixCssModeToggleSmashketballType();
	}
	else
#endif
	if (sMNPlayersVSIsTeamBattle == TRUE)
	{
		sMNPlayersVSIsTeamBattle = FALSE;
	}
	else sMNPlayersVSIsTeamBattle = TRUE;

	func_800266A0_272A0();
	func_800269C0_275C0(nSYAudioFGMMenuScroll2);

#if defined(PORT) && defined(REGION_REMIX)
	/* VsRemixMenu.asm update_announcer_on_toggle_: the Remix modes skip the Free-for-all and Team Battle voice. */
	if (mnRemixCssModeKeepsToggleVoice() != FALSE)
	{
#endif
		if (sMNPlayersVSIsTeamBattle == FALSE)
		{
			func_800269C0_275C0(nSYAudioVoiceAnnounceFreeForAll);
		}
		else func_800269C0_275C0(nSYAudioVoiceAnnounceTeamBattle);
#if defined(PORT) && defined(REGION_REMIX)
	}
#endif

	gcRemoveSObjAll(gobj);

#if defined(PORT) && defined(REGION_REMIX)
	sobj = lbCommonMakeSObjForGObj(gobj, lbRelocGetFileData(Sprite*, sMNPlayersVSFiles[4], mnPlayersVSGetModeHeaderOffset(offsets[sMNPlayersVSIsTeamBattle])));
#else
	sobj = lbCommonMakeSObjForGObj(gobj, lbRelocGetFileData(Sprite*, sMNPlayersVSFiles[4], offsets[sMNPlayersVSIsTeamBattle]));
#endif
	sobj->sprite.attr &= ~SP_FASTCOPY;
	sobj->sprite.attr |= SP_TRANSPARENT;
	sobj->pos.x = 27.0F;
	sobj->pos.y = 24.0F;
#if defined(PORT) && defined(REGION_REMIX)
	{
		s32 color_index = mnRemixCssModeGetTitleColorIndex(sMNPlayersVSIsTeamBattle);

		sobj->sprite.red = colors[color_index].r;
		sobj->sprite.green = colors[color_index].g;
		sobj->sprite.blue = colors[color_index].b;
	}
	/* Smashketball.asm enable_toggling_mode_ (hook 0x801354A4): the rest of the routine is skipped once the colour is set. */
	if (mnRemixCssModeIsSmashketball() != FALSE)
	{
		return;
	}
#else
	sobj->sprite.red = colors[sMNPlayersVSIsTeamBattle].r;
	sobj->sprite.green = colors[sMNPlayersVSIsTeamBattle].g;
	sobj->sprite.blue = colors[sMNPlayersVSIsTeamBattle].b;
#endif

	if (sMNPlayersVSIsTeamBattle == TRUE)
	{
		for (i = 0; i < ARRAY_COUNT(sMNPlayersVSSlots); i++)
		{
			if (sMNPlayersVSSlots[i].fkind != nFTKindNull)
			{
				sMNPlayersVSSlots[i].shade = 4;
			}
		}
	}
	mnPlayersVSUpdateGateAll();

	if (sMNPlayersVSIsTeamBattle == FALSE)
	{
		mnPlayersVSDestroyTeamSelectAll();
	}
	else mnPlayersVSMakeTeamSelectAll();
}

// 0x80135554
s32 mnPlayersVSCheckTeamSelectInRange(GObj *gobj, s32 player)
{
	f32 pos_x, pos_y;
	sb32 is_in_range;
	SObj *sobj;

#if defined(PORT) && defined(REGION_REMIX)
	if (mnRemixPanelMenuIsOpen(player) != FALSE)
	{
		return FALSE;
	}
#endif
	sobj = SObjGetStruct(gobj);

	pos_x = sobj->pos.x + 20.0F;

	is_in_range = (pos_x >= (mnPlayersVSGetPanelIndex(player) * 69) + MNPLAYERSVS_TEAM_BUTTON_X) && (pos_x <= (mnPlayersVSGetPanelIndex(player) * 69) + 58) ? TRUE : FALSE;

	if (is_in_range != FALSE)
	{
		pos_y = sobj->pos.y + 3.0F;

		is_in_range = (pos_y >= 131.0F) && (pos_y <= 141.0F) ? TRUE : FALSE;

		if (is_in_range != FALSE)
		{
			return TRUE;
		}
	}
	return FALSE;
}

// 0x80135634
sb32 mnPlayersVSCheckTeamSelectInRangeAll(GObj *gobj, s32 cursor_player)
{
	s32 player;

	s32 color_ids[/* */] = { 0, 1, 3 };
	u32 announce_teams[/* */] =
	{
		nSYAudioVoiceAnnounceRedTeam,
		nSYAudioVoiceAnnounceBlueTeam,
		nSYAudioVoiceAnnounceGreenTeam
	};

	s32 shade;

	if (sMNPlayersVSIsTeamBattle != TRUE)
	{
		return FALSE;
	}
	for (player = 0; player < ARRAY_COUNT(sMNPlayersVSSlots); player++)
	{
		if ((sMNPlayersVSSlots[player].pkind != nFTPlayerKindNot) && (mnPlayersVSCheckTeamSelectInRange(gobj, player) != FALSE))
		{
			sMNPlayersVSSlots[player].team = MNPLAYERSVS_TEAM_NEXT(sMNPlayersVSSlots[player].team);

			mnPlayersVSSetGateLUT(sMNPlayersVSSlots[player].panel, MNPLAYERSVS_TEAM_COLOR(sMNPlayersVSSlots[player].team), sMNPlayersVSSlots[player].pkind);
			mnPlayersVSUpdateTeamSelect(sMNPlayersVSSlots[player].team, player);

			if (sMNPlayersVSSlots[player].fkind != nFTKindNull)
			{
				sMNPlayersVSSlots[player].costume = MNPLAYERSVS_GET_TEAM_COSTUME(player, sMNPlayersVSSlots[player].fkind, sMNPlayersVSSlots[player].team);
				sMNPlayersVSSlots[player].shade = shade = mnPlayersVSGetShade(player);
				ftParamInitAllParts(sMNPlayersVSSlots[player].player, sMNPlayersVSSlots[player].costume, shade);
			}
#if defined(PORT) && defined(REGION_REMIX)
			mnPlayersVSTagTeamRefreshQueue(player);
#endif
			func_800269C0_275C0(nSYAudioFGMTitlePressStart);

			return TRUE;
		}
	}
	return FALSE;
}

// 0x801357A4
sb32 mnPlayersVSCheckHandicapArrowInRangeAll(GObj *gobj, s32 cursor_player)
{
	s32 player;
	s32 *value;

	for (player = 0; player < ARRAY_COUNT(sMNPlayersVSSlots); player++)
	{
		value = (sMNPlayersVSSlots[player].pkind == nFTPlayerKindMan) ? (s32*) &sMNPlayersVSSlots[player].handicap : (s32*) &sMNPlayersVSSlots[player].cpu_level;

		if
		(
			(
				(sMNPlayersVSSlots[player].pkind == nFTPlayerKindCom) ||
				(
					(mnPlayersVSCheckHandicapOn() != FALSE) &&
					(sMNPlayersVSSlots[player].pkind == nFTPlayerKindMan) &&
					(player == cursor_player)
				)
			)
			&&
			(sMNPlayersVSSlots[player].is_fighter_selected != FALSE)
		)
		{
			if (mnPlayersVSCheckHandicapArrowRInRange(gobj, player) != FALSE)
			{
#if defined(PORT) && defined(REGION_REMIX)
				if (mnRemixVSCanRaiseArrowValue(sMNPlayersVSSlots[player].pkind, *value))
#else
				if (*value < 9)
#endif
				{
					func_800269C0_275C0(nSYAudioFGMMenuScroll2);
					*value += 1;
					mnPlayersVSMakeHandicapLevelValue(player);
				}
				return TRUE;
			}
			if (mnPlayersVSCheckHandicapArrowLInRange(gobj, player) != FALSE)
			{
				if (*value > 1)
				{
					func_800269C0_275C0(nSYAudioFGMMenuScroll2);
					*value -= 1;
					mnPlayersVSMakeHandicapLevelValue(player);
				}
				return TRUE;
			}
		}
	}
	return FALSE;
}

// 0x801358F8
sb32 mnPlayersVSCheckHandicapArrowRInRange(GObj *gobj, s32 player)
{
	f32 pos_x, pos_y;
	sb32 is_in_range;
	SObj *sobj;

#if defined(PORT) && defined(REGION_REMIX)
	if (mnRemixPanelMenuIsOpen(player) != FALSE)
	{
		return FALSE;
	}
#endif
	sobj = SObjGetStruct(gobj);

	pos_x = sobj->pos.x + 20.0F;

	is_in_range = ((pos_x >= (mnPlayersVSGetPanelIndex(player) * 69) + 68) && (pos_x <= (mnPlayersVSGetPanelIndex(player) * 69) + 90)) ? TRUE : FALSE;

	if (is_in_range != FALSE)
	{
		pos_y = sobj->pos.y + 3.0F;

		is_in_range = ((pos_y >= 197.0F) && (pos_y <= 216.0F)) ? TRUE : FALSE;

		if (is_in_range != FALSE)
		{
			return TRUE;
		}
	}
	return FALSE;
}

// 0x801359D8
sb32 mnPlayersVSCheckHandicapArrowLInRange(GObj *gobj, s32 player)
{
	f32 pos_x, pos_y;
	sb32 is_in_range;
	SObj *sobj;

#if defined(PORT) && defined(REGION_REMIX)
	if (mnRemixPanelMenuIsOpen(player) != FALSE)
	{
		return FALSE;
	}
#endif
	sobj = SObjGetStruct(gobj);

	pos_x = sobj->pos.x + 20.0F;

	is_in_range = ((pos_x >= (mnPlayersVSGetPanelIndex(player) * 69) + 21) && (pos_x <= (mnPlayersVSGetPanelIndex(player) * 69) + 43)) ? TRUE : FALSE;

	if (is_in_range != FALSE)
	{
		pos_y = sobj->pos.y + 3.0F;

		is_in_range = ((pos_y >= 197.0F) && (pos_y <= 216.0F)) ? TRUE : FALSE;

		if (is_in_range != FALSE)
		{
			return TRUE;
		}
	}
	return FALSE;
}

// 0x80135AB8
s32 mnPlayersVSCheckPlayerKindSelectInRange(GObj *gobj, s32 player)
{
	f32 pos_x, pos_y;
	s32 is_in_range;
	SObj *sobj;

#if defined(PORT) && defined(REGION_REMIX)
	if (mnRemixPanelMenuIsOpen(player) != FALSE)
	{
		return FALSE;
	}
#endif
	sobj = SObjGetStruct(gobj);

	pos_x = sobj->pos.x + 20.0F;

	is_in_range = ((pos_x >= (mnPlayersVSGetPanelIndex(player) * 69) + 60) && (pos_x <= (mnPlayersVSGetPanelIndex(player) * 69) + 88)) ? TRUE : FALSE;

	if (is_in_range != FALSE)
	{
		pos_y = sobj->pos.y + 3.0F;

		is_in_range = ((pos_y >= 127.0F) && (pos_y <= 145.0F)) ? TRUE : FALSE;

		if (is_in_range != FALSE)
		{
			return TRUE;
		}
	}
	return FALSE;
}

// 0x80135B98
sb32 mnPlayersVSCheckPuckInRange(GObj *gobj, s32 cursor_player, s32 player)
{
	f32 pos_x, pos_y;
	sb32 is_in_range;
	SObj *cursor_sobj = SObjGetStruct(gobj);
	SObj *puck_sobj = SObjGetStruct(sMNPlayersVSSlots[player].puck);

	pos_x = cursor_sobj->pos.x + 25.0F;
	is_in_range = ((pos_x >= puck_sobj->pos.x) && (pos_x <= puck_sobj->pos.x + 26.0F)) ? TRUE : FALSE;

	if (is_in_range != FALSE)
	{
		pos_y = cursor_sobj->pos.y + 3.0F;
		is_in_range = ((pos_y >= puck_sobj->pos.y) && (pos_y <= puck_sobj->pos.y + 24.0F)) ? TRUE : FALSE;

		if (is_in_range != FALSE)
		{
			return TRUE;
		}
	}
	return FALSE;
}

// 0x80135C84
void mnPlayersVSUpdatePlayerKind(s32 player)
{
#ifdef PORT
	{
		/* Classic Co-op context: only two players exist in a classic run —
		 * slots 3 and 4 are locked closed and their HMN/CPU/NOT button is
		 * inert. */
		extern int port_classic_coop_context(void);
		sb32 is_closed = port_classic_coop_context() != 0;
#ifdef REGION_REMIX
		if (gmRemixTwelveCBIsActive() != FALSE)
		{
			is_closed = TRUE;
		}
#endif
		if (is_closed && (player >= 2))
		{
			return;
		}
	}
#endif
	switch (sMNPlayersVSSlots[player].pkind)
	{
	case nFTPlayerKindMan:
		if (sMNPlayersVSSlots[player].held_player != -1)
		{
			sMNPlayersVSSlots[sMNPlayersVSSlots[player].held_player].holder_player = GMCOMMON_PLAYERS_MAX;
			sMNPlayersVSSlots[sMNPlayersVSSlots[player].held_player].is_selected = TRUE;
			sMNPlayersVSSlots[sMNPlayersVSSlots[player].held_player].is_fighter_selected = TRUE;

			mnPlayersVSUpdateCursorPlacementPriorities(player, sMNPlayersVSSlots[player].held_player);
			mnPlayersVSUpdateHandicapLevel(sMNPlayersVSSlots[player].held_player);
			mnPlayersVSMakePortraitFlash(sMNPlayersVSSlots[player].held_player);
		}
		sMNPlayersVSSlots[player].is_selected = FALSE;
		sMNPlayersVSSlots[player].fkind = nFTKindNull;
		sMNPlayersVSSlots[player].is_fighter_selected = FALSE;
		sMNPlayersVSSlots[player].holder_player = player;
		sMNPlayersVSSlots[player].held_player = player;

		mnPlayersVSUpdateCursorGrabPriorities(player, player);

		sMNPlayersVSSlots[player].is_cursor_adjusting = FALSE;

		if (sMNPlayersVSSlots[player].type != NULL)
		{
			gcEjectGObj(sMNPlayersVSSlots[player].type);
			mnPlayersVSMakePlayerKind(player);
		}
		if (sMNPlayersVSIsTeamBattle == FALSE)
		{
			mnPlayersVSSetGateLUT(sMNPlayersVSSlots[player].panel, player, sMNPlayersVSSlots[player].pkind);
		}
		else mnPlayersVSSetGateLUT
		(
			sMNPlayersVSSlots[player].panel,
			MNPLAYERSVS_TEAM_COLOR(sMNPlayersVSSlots[player].team),
			sMNPlayersVSSlots[player].pkind
		);
		break;

	case nFTPlayerKindCom:
		if (sMNPlayersVSSlots[player].held_player != -1)
		{
			sMNPlayersVSSlots[sMNPlayersVSSlots[player].held_player].holder_player = GMCOMMON_PLAYERS_MAX;
			sMNPlayersVSSlots[sMNPlayersVSSlots[player].held_player].is_selected = TRUE;
			sMNPlayersVSSlots[sMNPlayersVSSlots[player].held_player].is_fighter_selected = TRUE;

			mnPlayersVSUpdateCursorPlacementPriorities(player, sMNPlayersVSSlots[player].held_player);
			mnPlayersVSUpdateHandicapLevel(sMNPlayersVSSlots[player].held_player);
			mnPlayersVSMakePortraitFlash(sMNPlayersVSSlots[player].held_player);
		}
		sMNPlayersVSSlots[player].is_selected = TRUE;
		sMNPlayersVSSlots[player].holder_player = GMCOMMON_PLAYERS_MAX;
		sMNPlayersVSSlots[player].held_player = -1;

		mnPlayersVSUpdateCursorPlacementPriorities(sMNPlayersVSSlots[player].holder_player, player);

		sMNPlayersVSSlots[player].is_fighter_selected = TRUE;

		if (sMNPlayersVSSlots[player].fkind == nFTKindNull)
		{
			sMNPlayersVSSlots[player].fkind = mnPlayersVSRandFighterKind(sMNPlayersVSSlots[player].puck);
		}
		sMNPlayersVSSlots[player].is_cursor_adjusting = FALSE;

		if (sMNPlayersVSSlots[player].type != NULL)
		{
			gcEjectGObj(sMNPlayersVSSlots[player].type);
			mnPlayersVSMakePlayerKind(player);
		}
		if (sMNPlayersVSIsTeamBattle == FALSE)
		{
			mnPlayersVSSetGateLUT(sMNPlayersVSSlots[player].panel, player, sMNPlayersVSSlots[player].pkind);
		}
		else mnPlayersVSSetGateLUT
		(
			sMNPlayersVSSlots[player].panel,
			MNPLAYERSVS_TEAM_COLOR(sMNPlayersVSSlots[player].team),
			sMNPlayersVSSlots[player].pkind
		);
		break;

	case nFTPlayerKindNot:
		if (sMNPlayersVSSlots[player].holder_player != GMCOMMON_PLAYERS_MAX)
		{
			sMNPlayersVSSlots[sMNPlayersVSSlots[player].holder_player].held_player = -1;
			sMNPlayersVSSlots[sMNPlayersVSSlots[player].holder_player].is_selected = TRUE;
			sMNPlayersVSSlots[sMNPlayersVSSlots[player].holder_player].cursor_status = nMNPlayersCursorStatusHover;

			if (sMNPlayersVSSlots[sMNPlayersVSSlots[player].holder_player].cursor != NULL)
			{
				mnPlayersVSUpdateCursor
				(
					sMNPlayersVSSlots[sMNPlayersVSSlots[player].holder_player].cursor,
					sMNPlayersVSSlots[player].holder_player,
					sMNPlayersVSSlots[sMNPlayersVSSlots[player].holder_player].cursor_status
				);
			}
		}
		if (sMNPlayersVSSlots[player].held_player != -1)
		{
			sMNPlayersVSSlots[sMNPlayersVSSlots[player].held_player].holder_player = GMCOMMON_PLAYERS_MAX;
			sMNPlayersVSSlots[sMNPlayersVSSlots[player].held_player].is_selected = TRUE;
			sMNPlayersVSSlots[sMNPlayersVSSlots[player].held_player].is_fighter_selected = TRUE;

			mnPlayersVSUpdateCursorPlacementPriorities(player, sMNPlayersVSSlots[player].held_player);
			mnPlayersVSUpdateHandicapLevel(sMNPlayersVSSlots[player].held_player);
			mnPlayersVSMakePortraitFlash(sMNPlayersVSSlots[player].held_player);
		}
		sMNPlayersVSSlots[player].is_selected = FALSE;
		sMNPlayersVSSlots[player].held_player = -1;
		sMNPlayersVSSlots[player].fkind = nFTKindNull;
		sMNPlayersVSSlots[player].is_fighter_selected = FALSE;
		sMNPlayersVSSlots[player].is_cursor_adjusting = FALSE;
#ifdef REGION_REMIX
		mnRemixSonicClassicReset(player);
#endif

		if (sMNPlayersVSControllerOrders[player] != -1)
		{
			sMNPlayersVSSlots[player].holder_player = player;
		}
		break;
	}
}

// 0x80136038
void mnPlayersVSUpdatePuckDisplay(GObj *gobj, s32 player)
{
	s32 puck_ids[/* */] = { 0, 1, 2, 3 };

	if ((sMNPlayersVSSlots[player].cursor_status == nMNPlayersCursorStatusPointer) && (sMNPlayersVSSlots[player].is_selected == FALSE))
	{
		gobj->flags = GOBJ_FLAG_HIDDEN;
	}
	else gobj->flags = GOBJ_FLAG_NONE;

	switch (sMNPlayersVSSlots[player].pkind)
	{
	case nFTPlayerKindMan:
		sMNPlayersVSSlots[player].is_selected = FALSE;
		mnPlayersVSUpdatePuck(gobj, puck_ids[player]);
		break;

	case nFTPlayerKindCom:
		mnPlayersVSUpdatePuck(gobj, GMCOMMON_PLAYERS_MAX);
		sMNPlayersVSSlots[player].is_selected = TRUE;
		break;

	case nFTPlayerKindNot:
		gobj->flags = GOBJ_FLAG_HIDDEN;
		break;
	}
	return;
}

#if defined(PORT) && defined(REGION_REMIX)
/** Range of the stock picker arrows of the current mode (TwelveCharBattle.asm handle_stock_count_change_). */
static s32 mnPlayersVSGetStockRange(void)
{
	if (gmRemixModeIs(MNREMIX_VSMODE_TAG_TEAM) != FALSE)
	{
		return MNREMIX_STOCK_RANGE_TAG_TEAM;
	}
	if (gmRemixModeIs(MNREMIX_VSMODE_TUG_OF_WAR) != FALSE)
	{
		return MNREMIX_STOCK_RANGE_TUG_OF_WAR;
	}
	return MNREMIX_STOCK_RANGE_DEFAULT;
}

/* TagTeam.asm css.get_stock_count_: the stock picker, lowered to the Manual stock count of the panel (StockMode option). */
static s32 mnPlayersVSGetTagTeamStockCount(s32 player)
{
	if (gmRemixStockModeIsManual(player) != FALSE)
	{
		return gmRemixStockModeRulesManualCount(gmRemixPanel(STOCK_COUNT, player), sMNPlayersVSStockValue);
	}
	return sMNPlayersVSStockValue;
}

/** TagTeam.asm css.update_slot_: the fighter, costume and shade of the panel go to the current slot of its queue. */
static void mnPlayersVSTagTeamWriteSlot(s32 player)
{
	mnRemixTagTeamCssWrite(player, sMNPlayersVSSlots[player].fkind, sMNPlayersVSSlots[player].costume, sMNPlayersVSSlots[player].shade,
	                       (sMNPlayersVSIsTeamBattle != FALSE) ? TRUE : FALSE);
}

/** TagTeam.asm css.update_queue_ (_toggle_to_ffa, _toggle_to_teams, _toggle_team): update_slot_ for the panel, then update_previous_icons_. */
static void mnPlayersVSTagTeamRefreshQueue(s32 player)
{
	s32 teams[GMCOMMON_PLAYERS_MAX];
	s32 i;

	for (i = 0; i < GMCOMMON_PLAYERS_MAX; i++)
	{
		teams[i] = sMNPlayersVSSlots[i].team;
	}
	mnPlayersVSTagTeamWriteSlot(player);
	mnRemixTagTeamCssRewritePrevious(player, (sMNPlayersVSIsTeamBattle != FALSE) ? TRUE : FALSE, teams);
}

/** What the Tag Team icon row shows of a panel (TagTeam.asm css.slot_icon_update_routine_). */
static void mnPlayersVSGetTagTeamPortInfo(s32 player, MNRemixTagTeamCssPortInfo *info)
{
	info->is_in_play = (sMNPlayersVSSlots[player].pkind != nFTPlayerKindNot) ? TRUE : FALSE;
	info->stock_count = mnPlayersVSGetTagTeamStockCount(player);
	info->panel_x = (f32)(22 + (69 * player));
	info->team = sMNPlayersVSSlots[player].team;
	info->is_team_battle = (sMNPlayersVSIsTeamBattle != FALSE) ? TRUE : FALSE;
	info->fighter_gobj = sMNPlayersVSSlots[player].player;
}

/** TagTeam.asm css.prevent_start_with_empty_slots_: every panel in play has its queue filled. */
static sb32 mnPlayersVSCheckTagTeamQueues(void)
{
	sb32 is_in_play[GMCOMMON_PLAYERS_MAX];
	s32 stock_counts[GMCOMMON_PLAYERS_MAX];
	s32 player;

	for (player = 0; player < GMCOMMON_PLAYERS_MAX; player++)
	{
		is_in_play[player] = (sMNPlayersVSSlots[player].pkind != nFTPlayerKindNot) ? TRUE : FALSE;
		stock_counts[player] = mnPlayersVSGetTagTeamStockCount(player);
	}
	return mnRemixTagTeamCssAllowsStart(is_in_play, stock_counts);
}
#endif

#if defined(PORT) && defined(REGION_REMIX)
static sb32 sMNPlayersVSTwelveCBDefeatedShown[GMCOMMON_PLAYERS_MAX];

/**
 * 12-Character Battle: tells the pose override whether the fighter shown for a port is a character with no stocks left (defeated_action_override_).
 * Returns TRUE when that differs from the last call: the asm builds the panel fighter again on every update, so its pose follows at once.
 */
static sb32 mnPlayersVSTwelveCBMarkDefeatedPose(s32 player)
{
	const GMRemixTwelveCBState *state = gmRemixTwelveCBGetState();
	s32 fkind = sMNPlayersVSSlots[player].fkind;
	sb32 is_defeated = FALSE;
	sb32 is_changed;

	if ((state != NULL) && (player < ARRAY_COUNT(sMNPlayersVSTwelveCBPortrait)) && (fkind != nFTKindNull))
	{
		is_defeated = (gmRemixTwelveCBGetPortraitStocks(state, mnPlayersVSTwelveCBGetPortrait(player, fkind)) == 0) ? TRUE : FALSE;
	}
	is_changed = (is_defeated != sMNPlayersVSTwelveCBDefeatedShown[player]) ? TRUE : FALSE;
	sMNPlayersVSTwelveCBDefeatedShown[player] = is_defeated;
	ftRemixTwelveCBDefeatedSetPose(player, is_defeated);

	return is_changed;
}
#endif

// 0x80136128
void mnPlayersVSUpdateFighter(s32 player)
{
	sb32 is_skip_fighter = FALSE;
	GObj *fighter_gobj = sMNPlayersVSSlots[player].player;
#if defined(PORT) && defined(REGION_REMIX)
	sb32 is_pose_changed = mnPlayersVSTwelveCBMarkDefeatedPose(player);
#endif

	#ifdef PORT
	s32 costume;
#endif
#ifdef PORT
	/* Issue #244: connected NOT slots reactivated after a match have no
	 * fighter GObj yet; still skip rather than indexing fighter tables with
	 * nFTKindNull. */
	if
	(
		(sMNPlayersVSSlots[player].pkind == nFTPlayerKindNot) ||
		((sMNPlayersVSSlots[player].fkind == nFTKindNull) && (sMNPlayersVSSlots[player].is_selected == FALSE))
	)
	{
		if (fighter_gobj != NULL)
		{
			fighter_gobj->flags = GOBJ_FLAG_HIDDEN;
		}
		is_skip_fighter = TRUE;
	}
#else
	if (fighter_gobj != NULL)
	{
		if (sMNPlayersVSSlots[player].pkind == nFTPlayerKindNot)
		{
			fighter_gobj->flags = GOBJ_FLAG_HIDDEN;
			is_skip_fighter = TRUE;
		}
		else if ((sMNPlayersVSSlots[player].fkind == nFTKindNull) && (sMNPlayersVSSlots[player].is_selected == FALSE))
		{
			fighter_gobj->flags = GOBJ_FLAG_HIDDEN;
			is_skip_fighter = TRUE;
		}
	}
#endif
	if (is_skip_fighter == FALSE)
	{
		sMNPlayersVSSlots[player].shade = mnPlayersVSGetShade(player);

		#ifdef PORT
		costume = mnPlayersVSGetFreeCostume(sMNPlayersVSSlots[player].fkind, player);

		if (
#if defined(PORT) && defined(REGION_REMIX)
			(is_pose_changed == FALSE) &&
#endif
			(fighter_gobj != NULL) &&
			(ftGetStruct(fighter_gobj)->fkind == sMNPlayersVSSlots[player].fkind))
		{
			if (sMNPlayersVSSlots[player].costume != costume)
			{
				sMNPlayersVSSlots[player].costume = costume;
				ftParamInitAllParts(fighter_gobj, costume, sMNPlayersVSSlots[player].shade);
			}
			DObjGetStruct(fighter_gobj)->translate.vec.f.x = (mnPlayersVSGetPanelIndex(player) * 840) - 1250;
			DObjGetStruct(fighter_gobj)->translate.vec.f.y = -850.0F;
			{
				f32 scale = port_widescreen_clip_x_scale();
				if (scale > 0.0F && scale < 1.0F)
				{
					DObjGetStruct(fighter_gobj)->translate.vec.f.x /= scale;
				}
			}
			fighter_gobj->flags = GOBJ_FLAG_NONE;
		}
		else
		{
			mnPlayersVSMakeFighter
			(
				sMNPlayersVSSlots[player].player,
				player,
				sMNPlayersVSSlots[player].fkind, costume
			);
		}
#else
		mnPlayersVSMakeFighter
		(
			sMNPlayersVSSlots[player].player,
			player,
			sMNPlayersVSSlots[player].fkind,
			mnPlayersVSGetFreeCostume(sMNPlayersVSSlots[player].fkind, player)
		);
#endif
		sMNPlayersVSSlots[player].is_status_selected = FALSE;
	}
#if defined(PORT) && defined(REGION_REMIX)
	mnPlayersVSTagTeamWriteSlot(player);
#endif
}

// 0x801361F8
void mnPlayersVSUpdateCursorDisplay(GObj *gobj, s32 player)
{
	if (gobj != NULL)
	{
		if ((SObjGetStruct(gobj)->pos.y > 122.0F) || (SObjGetStruct(gobj)->pos.y < 36.0F))
		{
			if (sMNPlayersVSSlots[player].cursor_status != nMNPlayersCursorStatusPointer)
			{
				mnPlayersVSUpdateCursor(gobj, player, nMNPlayersCursorStatusPointer);
				sMNPlayersVSSlots[player].cursor_status = nMNPlayersCursorStatusPointer;
			}
		}
		else if ((sMNPlayersVSSlots[player].is_selected == 1) || (sMNPlayersVSSlots[player].pkind == nFTPlayerKindNot))
		{
			mnPlayersVSUpdateCursor(gobj, player, nMNPlayersCursorStatusHover);
			sMNPlayersVSSlots[player].cursor_status = nMNPlayersCursorStatusHover;
		}
		else if (sMNPlayersVSSlots[player].cursor_status != nMNPlayersCursorStatusGrab)
		{
			mnPlayersVSUpdateCursor(gobj, player, nMNPlayersCursorStatusGrab);
			sMNPlayersVSSlots[player].cursor_status = nMNPlayersCursorStatusGrab;
		}
	}
}

// 0x80136300
void mnPlayersVSUpdateNameAndEmblem(s32 player)
{
	if
	(
		(sMNPlayersVSSlots[player].pkind == nFTPlayerKindNot) ||
		(sMNPlayersVSSlots[player].fkind == nFTKindNull) &&
		(sMNPlayersVSSlots[player].is_selected == FALSE)
	)
	{
		sMNPlayersVSSlots[player].name_emblem_gobj->flags = GOBJ_FLAG_HIDDEN;
	}
	else
	{
		sMNPlayersVSSlots[player].name_emblem_gobj->flags = GOBJ_FLAG_NONE;
#ifdef PORT
		if (sMNPlayersVSSlots[player].name_emblem_fkind != sMNPlayersVSSlots[player].fkind)
		{
			sMNPlayersVSSlots[player].name_emblem_fkind = sMNPlayersVSSlots[player].fkind;
			mnPlayersVSMakeNameAndEmblem(sMNPlayersVSSlots[player].name_emblem_gobj, player, sMNPlayersVSSlots[player].fkind);
		}
#else
		mnPlayersVSMakeNameAndEmblem(sMNPlayersVSSlots[player].name_emblem_gobj, player, sMNPlayersVSSlots[player].fkind);
#endif
	}
}

// 0x80136388
void mnPlayersVSDestroyPortraitFlash(s32 player)
{
	GObj *gobj = sMNPlayersVSSlots[player].flash;

	if (gobj != NULL)
	{
		gcEjectGObj(gobj);
		sMNPlayersVSSlots[player].flash = NULL;
	}
}

// 0x801363DC
void mnPlayersVSPortraitFlashThreadUpdate(GObj *gobj)
{
	s32 length = 16;
	s32 wait_tics = 1;

	while (TRUE)
	{
		length--, wait_tics--;

		if (length == 0)
		{
			mnPlayersVSDestroyPortraitFlash(gobj->user_data.s);
		}
		if (wait_tics == 0)
		{
			wait_tics = 1;
			gobj->flags = (gobj->flags == GOBJ_FLAG_HIDDEN) ? GOBJ_FLAG_NONE : GOBJ_FLAG_HIDDEN;
		}
		gcSleepCurrentGObjThread(1);
	}
}

#ifdef REGION_REMIX
/** White flash of a 12-Character Battle portrait: the flash image of the portrait at its position, scale 1 (set_white_flash_texture). */
static void mnPlayersVSMakeTwelveCBFlash(GObj *gobj, s32 slot)
{
	s32 fkind = mnPlayersVSTwelveCBSlotFkind(slot);
	SObj *sobj;

	if (fkind == nFTKindNull)
	{
		return;
	}
	sobj = lbCommonMakeSObjForGObj(gobj, lbRelocGetFileData(Sprite*, sMNPlayersVSFiles[8], kRemixCssPortraitOffset[fkind] + MNREMIX_CSS_TOKEN_FLASH_DELTA));
	sobj->pos.x = mnRemixTwelveCBLayoutCellX(slot);
	sobj->pos.y = mnRemixTwelveCBLayoutCellY(slot);
	sobj->sprite.attr &= ~SP_FASTCOPY;
	sobj->sprite.attr |= SP_TRANSPARENT;
}
#endif

// 0x8013647C
void mnPlayersVSMakePortraitFlash(s32 player)
{
	GObj *gobj;
#ifndef REGION_REMIX
	SObj *sobj;
#endif
	s32 portrait = mnPlayersVSGetPortraitOfPlayer(player, sMNPlayersVSSlots[player].fkind);

	mnPlayersVSDestroyPortraitFlash(player);
	
	sMNPlayersVSSlots[player].flash = gobj = gcMakeGObjSPAfter(0, NULL, 30, GOBJ_PRIORITY_DEFAULT);
	gcAddGObjDisplay(gobj, lbCommonDrawSObjAttr, 37, GOBJ_PRIORITY_DEFAULT, ~0);
	gobj->user_data.s = player;
	gcAddGObjProcess(gobj, mnPlayersVSPortraitFlashThreadUpdate, nGCProcessKindThread, 1);

#ifdef REGION_REMIX
	if (gmRemixTwelveCBIsActive() != FALSE)
	{
		mnPlayersVSMakeTwelveCBFlash(gobj, portrait);
		return;
	}
	mnRemixCssTokenMakeSlotFlash(gobj, sMNPlayersVSFiles[8], sMNPlayersVSFiles[11], portrait);
#else
	sobj = lbCommonMakeSObjForGObj(gobj, lbRelocGetFileData(Sprite*, sMNPlayersVSFiles[5], llMNPlayersPortraitsWhiteSquareSprite));
	sobj->pos.x = (((portrait >= 6) ? portrait - 6 : portrait) * 45) + 26;
	sobj->pos.y = (((portrait >= 6) ? 1 : 0) * 43) + 37;
#endif
}

// 0x801365D0 - player = player who pressed the button, select_player = player whose button was pressed
sb32 mnPlayersVSCheckPlayerKindSelect(GObj *gobj, s32 player, s32 select_player)
{
	s32 pkind;

	if (mnPlayersVSCheckPlayerKindSelectInRange(gobj, select_player))
	{
		if (sMNPlayersVSControllerOrders[select_player] == -1)
		{
			pkind = (sMNPlayersVSSlots[select_player].pkind + 1);

			sMNPlayersVSSlots[select_player].pkind = (pkind > nFTPlayerKindNot) ? nFTPlayerKindCom : pkind;
		}
		else
		{
			pkind = sMNPlayersVSSlots[select_player].pkind + 1;

			sMNPlayersVSSlots[select_player].pkind = (pkind > nFTPlayerKindNot) ? nFTPlayerKindMan : pkind;
		}
		mnPlayersVSUpdatePlayerKind(select_player);
		mnPlayersVSUpdatePlayerKindSelect(sMNPlayersVSSlots[select_player].type_button, select_player, sMNPlayersVSSlots[select_player].pkind);
		mnPlayersVSUpdatePuckDisplay(sMNPlayersVSSlots[select_player].puck, select_player);
		mnPlayersVSUpdateCursorDisplay(sMNPlayersVSSlots[select_player].cursor, select_player);
		mnPlayersVSUpdateFighter(select_player);
		mnPlayersVSUpdateNameAndEmblem(select_player);

		switch (sMNPlayersVSSlots[select_player].pkind)
		{
		case nFTPlayerKindMan:
			sMNPlayersVSSlots[select_player].holder_player = select_player;
			func_800269C0_275C0(nSYAudioFGMPlayerSlotWhoosh);
			break;

		case nFTPlayerKindCom:
			sMNPlayersVSSlots[select_player].holder_player = GMCOMMON_PLAYERS_MAX;
			mnPlayersVSAnnounceFighter(player, select_player);
			mnPlayersVSUpdateHandicapLevel(select_player);
			mnPlayersVSMakePortraitFlash(select_player);
			break;

		case nFTPlayerKindNot:
			func_800269C0_275C0(nSYAudioFGMPlayerSlotWhoosh);
			break;
		}
		func_800269C0_275C0(nSYAudioFGMTitlePressStart);

		return TRUE;
	}
	return FALSE;
}

// 0x8013676C - check if specific player has pressed any one of the player type buttons
sb32 mnPlayersVSCheckPlayerKindSelectAllPlayer(GObj *gobj, s32 player)
{
	sb32 is_pressed = FALSE;

	if (mnPlayersVSCheckPlayerKindSelect(gobj, player, 0) != FALSE)
	{
		is_pressed = TRUE;
	}
	if (mnPlayersVSCheckPlayerKindSelect(gobj, player, 1) != FALSE)
	{
		is_pressed = TRUE;
	}
	if (mnPlayersVSCheckPlayerKindSelect(gobj, player, 2) != FALSE)
	{
		is_pressed = TRUE;
	}
	if (mnPlayersVSCheckPlayerKindSelect(gobj, player, 3) != FALSE)
	{
		is_pressed = TRUE;
	}
	return is_pressed;
}

// 0x801367F0
void mnPlayersVSAnnounceFighter(s32 player, s32 slot)
{
	u16 announce_names[/* */] =
	{
		nSYAudioVoiceAnnounceMario,
		nSYAudioVoiceAnnounceFox,
		nSYAudioVoiceAnnounceDonkey,
		nSYAudioVoiceAnnounceSamus,
		nSYAudioVoiceAnnounceLuigi,
		nSYAudioVoiceAnnounceLink,
		nSYAudioVoiceAnnounceYoshi,
		nSYAudioVoiceAnnounceCaptain,
		nSYAudioVoiceAnnounceKirby,
		nSYAudioVoiceAnnouncePikachu,
		nSYAudioVoiceAnnouncePurin,
		nSYAudioVoiceAnnounceNess
	};

	func_80026738_27338(sMNPlayersVSSlots[player].p_sfx);
	func_800269C0_275C0(nSYAudioFGMMarioDash);

#ifdef REGION_REMIX
	sMNPlayersVSSlots[player].p_sfx = NULL;
	if (((u32)sMNPlayersVSSlots[slot].fkind < REMIX_CSS_NUM_CHARACTERS) && (kRemixCssAnnounceFgm[sMNPlayersVSSlots[slot].fkind] != 0))
	{
		sMNPlayersVSSlots[player].p_sfx = func_800269C0_275C0(kRemixCssAnnounceFgm[sMNPlayersVSSlots[slot].fkind]);
	}
#else
#ifdef PORT
	/* Synth fkinds OOB the 12-wide announce table. CE's AnnounceFighter hook
	 * plays the synth announcer; this is the backstop when it isn't installed. */
	if ((u32)sMNPlayersVSSlots[slot].fkind >= ARRAY_COUNT(announce_names))
	{
		sMNPlayersVSSlots[player].p_sfx = NULL;
		return;
	}
#endif

	sMNPlayersVSSlots[player].p_sfx = func_800269C0_275C0(announce_names[sMNPlayersVSSlots[slot].fkind]);
#endif

	if (sMNPlayersVSSlots[player].p_sfx != NULL)
	{
		sMNPlayersVSSlots[player].sfx_id = sMNPlayersVSSlots[player].p_sfx->sfx_id;
	}
}

// 0x801368C4
void mnPlayersVSHideFighterName(s32 player)
{
	SObj *sobj = SObjGetStruct(sMNPlayersVSSlots[player].name_emblem_gobj);

	if (sobj != NULL)
	{
		if (sobj->next != NULL)
		{
			sobj->next->sprite.attr |= SP_HIDDEN;
		}
	}
}

// 0x80136910
void mnPlayersVSDestroyHandicapLevel(s32 player)
{
	if (sMNPlayersVSSlots[player].handicap_cpu_level != NULL)
	{
		gcEjectGObj(sMNPlayersVSSlots[player].handicap_cpu_level);
	}
	if (sMNPlayersVSSlots[player].arrows != NULL)
	{
		gcEjectGObj(sMNPlayersVSSlots[player].arrows);
	}
	if (sMNPlayersVSSlots[player].handicap_cpu_level_value != NULL)
	{
		gcEjectGObj(sMNPlayersVSSlots[player].handicap_cpu_level_value);
	}
	sMNPlayersVSSlots[player].handicap_cpu_level = NULL;
	sMNPlayersVSSlots[player].arrows = NULL;
	sMNPlayersVSSlots[player].handicap_cpu_level_value = NULL;
}

// 0x80136998
SObj* mnPlayersVSGetArrowSObj(GObj *gobj, sb32 left_or_right)
{
	if (SObjGetStruct(gobj) != NULL)
	{
		if (left_or_right == SObjGetStruct(gobj)->user_data.s)
		{
			return SObjGetStruct(gobj);
		}
		if ((SObjGetStruct(gobj)->next != NULL) && (left_or_right == SObjGetStruct(gobj)->next->user_data.s))
		{
			return SObjGetStruct(gobj)->next;
		}
	}
	return NULL;
}

// 0x801369E4
void mnPlayersVSArrowThreadUpdate(GObj *gobj)
{
	SObj *sobj;
	s32 player = gobj->user_data.s;
	s32 blink_wait = 10;
	s32 value;

	while (TRUE)
	{
		blink_wait--;

		if (blink_wait == 0)
		{
			blink_wait = 10;
			gobj->flags = (gobj->flags == GOBJ_FLAG_HIDDEN) ? GOBJ_FLAG_NONE : GOBJ_FLAG_HIDDEN;
		}
		value = (sMNPlayersVSSlots[player].pkind == nFTPlayerKindMan) ? sMNPlayersVSSlots[player].handicap : sMNPlayersVSSlots[player].cpu_level;

		if (value == 1)
		{
			sobj = mnPlayersVSGetArrowSObj(gobj, 0);

			if (sobj != NULL)
			{
				gcEjectSObj(sobj);
			}
		}
		else if (mnPlayersVSGetArrowSObj(gobj, 0) == NULL)
		{
			sobj = lbCommonMakeSObjForGObj(gobj, lbRelocGetFileData(Sprite*, sMNPlayersVSFiles[0], llMNPlayersCommonArrowLSprite));
			sobj->pos.x = (mnPlayersVSGetPanelIndex(player) * 69) + 25;
			sobj->pos.y = 201.0F;
			sobj->sprite.attr &= ~SP_FASTCOPY;
			sobj->sprite.attr |= SP_TRANSPARENT;
			sobj->user_data.s = 0;
		}
#if defined(PORT) && defined(REGION_REMIX)
		if (mnRemixVSIsArrowRightLimit(sMNPlayersVSSlots[player].pkind, value))
#else
		if (value == 9)
#endif
		{
			sobj = mnPlayersVSGetArrowSObj(gobj, 1);

			if (sobj != NULL)
			{
				gcEjectSObj(sobj);
			}
		}
		else if (mnPlayersVSGetArrowSObj(gobj, 1) == NULL)
		{
			sobj = lbCommonMakeSObjForGObj(gobj, lbRelocGetFileData(Sprite*, sMNPlayersVSFiles[0], llMNPlayersCommonArrowRSprite));
			sobj->pos.x = (mnPlayersVSGetPanelIndex(player) * 69) + 79;
			sobj->pos.y = 201.0F;
			sobj->sprite.attr &= ~SP_FASTCOPY;
			sobj->sprite.attr |= SP_TRANSPARENT;
			sobj->user_data.s = 1;
		}
		gcSleepCurrentGObjThread(1);
	}
}

// 0x80136C18
void mnPlayersVSHandicapLevelProcUpdate(GObj *gobj)
{
	s32 player = gobj->user_data.s;

	if (sMNPlayersVSSlots[player].is_fighter_selected == FALSE)
	{
		mnPlayersVSDestroyHandicapLevel(player);
	}
	else if (SObjGetStruct(gobj)->user_data.s != sMNPlayersVSSlots[player].pkind)
	{
		mnPlayersVSMakeHandicapLevel(player);
	}
}

// 0x80136C8C
void mnPlayersVSMakeHandicapLevel(s32 player)
{
	GObj *gobj;
	SObj *sobj;

	if (sMNPlayersVSSlots[player].handicap_cpu_level != NULL)
	{
		gcEjectGObj(sMNPlayersVSSlots[player].handicap_cpu_level);
		sMNPlayersVSSlots[player].handicap_cpu_level = NULL;
	}
	sMNPlayersVSSlots[player].handicap_cpu_level = gobj = gcMakeGObjSPAfter(0, NULL, 28, GOBJ_PRIORITY_DEFAULT);
	gcAddGObjDisplay(gobj, lbCommonDrawSObjAttr, 35, GOBJ_PRIORITY_DEFAULT, ~0);
	gobj->user_data.s = player;
	gcAddGObjProcess(gobj, mnPlayersVSHandicapLevelProcUpdate, nGCProcessKindFunc, 1);

	if (sMNPlayersVSSlots[player].pkind == nFTPlayerKindMan)
	{
		sobj = lbCommonMakeSObjForGObj(gobj, lbRelocGetFileData(Sprite*, sMNPlayersVSFiles[0], llMNPlayersCommonHandicapTextSprite));
		sobj->pos.x = (mnPlayersVSGetPanelIndex(player) * 69) + 35;
		sobj->user_data.s = nFTPlayerKindMan;
	}
	else
	{
		sobj = lbCommonMakeSObjForGObj(gobj, lbRelocGetFileData(Sprite*, sMNPlayersVSFiles[0], llMNPlayersCommonCPLevelTextSprite));
		sobj->pos.x = (mnPlayersVSGetPanelIndex(player) * 69) + 34;
		sobj->user_data.s = nFTPlayerKindCom;
	}
	sobj->pos.y = 201.0F;
	sobj->sprite.red = 0xC2;
	sobj->sprite.green = 0xBD;
	sobj->sprite.blue = 0xAD;
	sobj->sprite.attr &= ~SP_FASTCOPY;
	sobj->sprite.attr |= SP_TRANSPARENT;

	sobj = lbCommonMakeSObjForGObj(gobj, lbRelocGetFileData(Sprite*, sMNPlayersVSFiles[1], llMNCommonColonSprite));
	sobj->pos.x = (mnPlayersVSGetPanelIndex(player) * 69) + 61;
	sobj->pos.y = 202.0F;
	sobj->sprite.red = 0xFF;
	sobj->sprite.green = 0xFF;
	sobj->sprite.blue = 0xFF;
	sobj->sprite.attr &= ~SP_FASTCOPY;
	sobj->sprite.attr |= SP_TRANSPARENT;
}

// 0x80136E90
void mnPlayersVSMakeHandicapLevelValue(s32 player)
{
	intptr_t offsets[/* */] =
	{
        llMNCommonDigit0Sprite,
        llMNCommonDigit1Sprite,
        llMNCommonDigit2Sprite,
        llMNCommonDigit3Sprite,
        llMNCommonDigit4Sprite,
        llMNCommonDigit5Sprite,
        llMNCommonDigit6Sprite,
        llMNCommonDigit7Sprite,
        llMNCommonDigit8Sprite,
        llMNCommonDigit9Sprite
    };

	GObj *gobj;
	SObj *sobj;
	s32 value = (sMNPlayersVSSlots[player].pkind == nFTPlayerKindMan) ? sMNPlayersVSSlots[player].handicap : sMNPlayersVSSlots[player].cpu_level;

	if (sMNPlayersVSSlots[player].handicap_cpu_level_value != NULL)
	{
		gcEjectGObj(sMNPlayersVSSlots[player].handicap_cpu_level_value);
		sMNPlayersVSSlots[player].handicap_cpu_level_value = NULL;
	}
	sMNPlayersVSSlots[player].handicap_cpu_level_value = gobj = gcMakeGObjSPAfter(0, NULL, 28, GOBJ_PRIORITY_DEFAULT);
	gcAddGObjDisplay(gobj, lbCommonDrawSObjAttr, 35, GOBJ_PRIORITY_DEFAULT, ~0);

#if defined(PORT) && defined(REGION_REMIX)
	if (mnRemixVSIsCPULevelTens(sMNPlayersVSSlots[player].pkind, value))
	{
		mnRemixVSMakeCPULevelTens(gobj, player, sMNPlayersVSFiles[1]);
		return;
	}
	if ((sMNPlayersVSSlots[player].pkind == nFTPlayerKindMan) && (mnRemixHandicapNeedsIcon(value) != 0))
	{
		mnRemixCssMakeHandicapIcon(gobj, value, (mnPlayersVSGetPanelIndex(player) * 69) + 35, sMNPlayersVSFiles[11], sMNPlayersVSFiles[1]);
		return;
	}
#endif
	sobj = lbCommonMakeSObjForGObj(gobj, lbRelocGetFileData(Sprite*, sMNPlayersVSFiles[1], offsets[value]));
	sobj->pos.x = (mnPlayersVSGetPanelIndex(player) * 69) + 67;
	sobj->pos.y = 200.0F;
	sobj->sprite.red = 0xFF;
	sobj->sprite.green = 0xFF;
	sobj->sprite.blue = 0xFF;
	sobj->sprite.attr &= ~SP_FASTCOPY;
	sobj->sprite.attr |= SP_TRANSPARENT;
}

// 0x80137004
void mnPlayersVSUpdateHandicapLevel(s32 player)
{
	GObj *gobj;

	mnPlayersVSHideFighterName(player);
	mnPlayersVSDestroyHandicapLevel(player);
	mnPlayersVSMakeHandicapLevel(player);

	if ((mnPlayersVSCheckHandicapAuto() == FALSE) || (sMNPlayersVSSlots[player].pkind == nFTPlayerKindCom))
	{
		sMNPlayersVSSlots[player].arrows = gobj = gcMakeGObjSPAfter(0, NULL, 28, GOBJ_PRIORITY_DEFAULT);
		gcAddGObjDisplay(gobj, lbCommonDrawSObjAttr, 35, GOBJ_PRIORITY_DEFAULT, ~0);
		gobj->user_data.s = player;
		gcAddGObjProcess(gobj, mnPlayersVSArrowThreadUpdate, nGCProcessKindThread, 1);
	}
	mnPlayersVSMakeHandicapLevelValue(player);
}

// 0x801370F8
sb32 mnPlayersVSCheckHandicapOn(void)
{
	return (gSCManagerTransferBattleState.handicap == nSCBattleHandicapOn) ? TRUE : FALSE;
}

// 0x80137120
sb32 mnPlayersVSCheckHandicapAuto(void)
{
	return (gSCManagerTransferBattleState.handicap == nSCBattleHandicapAuto) ? TRUE : FALSE;
}

// 0x80137148
sb32 mnPlayersVSCheckHandicap(void)
{
	if ((mnPlayersVSCheckHandicapOn() != FALSE) || (mnPlayersVSCheckHandicapAuto() != FALSE))
	{
		return TRUE;
	}
	else return FALSE;
}

#if defined(PORT) && defined(REGION_REMIX)
static sb32 mnPlayersVSTwelveCBCanSelectHeld(s32 held_player);
#endif

// 0x8013718C
sb32 mnPlayersVSSelectFighter(GObj *gobj, s32 player, s32 unused, s32 select_button)
{
	MNPlayersSlotVS *pslot;

	if (sMNPlayersVSSlots[player].cursor_status != nMNPlayersCursorStatusGrab)
	{
		return FALSE;
	}
	if (sMNPlayersVSSlots[sMNPlayersVSSlots[player].held_player].fkind != nFTKindNull)
	{
#if defined(PORT) && defined(REGION_REMIX)
		if (mnPlayersVSTwelveCBCanSelectHeld(sMNPlayersVSSlots[player].held_player) == FALSE)
		{
			func_800269C0_275C0(nSYAudioFGMMenuDenied);

			return FALSE;
		}
#endif
		mnPlayersVSSelectFighterPuck(player, select_button);
		sMNPlayersVSSlots[player].recall_end_tic = sMNPlayersVSTotalTimeTics + 30;
#if defined(PORT) && defined(REGION_REMIX)
		/* TagTeam.asm css.speed_up_token_pickup_: 2 frames instead of 30 before the token can be taken again. */
		if (mnRemixTagTeamCssIsActive() != FALSE)
		{
			sMNPlayersVSSlots[player].recall_end_tic = sMNPlayersVSTotalTimeTics + 2;
		}
#endif

		return TRUE;
	}
	else func_800269C0_275C0(nSYAudioFGMMenuDenied);

	return FALSE;
}

// 0x80137234
void mnPlayersVSUpdateCursorGrabPriorities(s32 player, s32 puck)
{
	u32 priorities[/* */] = { 6, 4, 2, 0 };
	s32 i, order;

	gcMoveGObjDL(sMNPlayersVSSlots[player].cursor, 32, priorities[ARRAY_COUNT(priorities) - 1]);
	gcMoveGObjDL(sMNPlayersVSSlots[puck].puck, 32, priorities[ARRAY_COUNT(priorities) - 1] + 1);

	for (i = 0, order = ARRAY_COUNT(priorities) - 1; i < ARRAY_COUNT(priorities); i++, order--)
	{
		if (i != player)
		{
			if (sMNPlayersVSSlots[i].cursor != NULL)
			{
				gcMoveGObjDL(sMNPlayersVSSlots[i].cursor, 32, priorities[order]);
			}
			if (sMNPlayersVSSlots[i].held_player != -1)
			{
				gcMoveGObjDL(sMNPlayersVSSlots[sMNPlayersVSSlots[i].held_player].puck, 32, priorities[order] + 1);
			}
		}
	}
}

// 0x80137390
s32 mnPlayersVSUpdateCursorPlacementPriorities(s32 player, s32 puck)
{
	s32 held_priorities[/* */] = { 3, 2, 1, 0 };
	s32	unheld_priorities[/* */] = { 6, 4, 2, 0 };
	s32 unused;
	s32 unheld_id;
	sb32 is_held[GMCOMMON_PLAYERS_MAX];
	s32 i;

	for (i = 0; i < (ARRAY_COUNT(sMNPlayersVSSlots) + ARRAY_COUNT(is_held)) / 2; i++)
	{
		if (sMNPlayersVSSlots[i].held_player == -1)
		{
			is_held[i] = FALSE;
		}
		else is_held[i] = TRUE;
	}
	for (i = 0, unheld_id = ARRAY_COUNT(unheld_priorities) - 1; i < (ARRAY_COUNT(is_held) + ARRAY_COUNT(unheld_priorities)) / 2; i++)
	{
		if ((i != player) && (is_held[i] != FALSE))
		{
			if (sMNPlayersVSSlots[i].cursor != NULL)
			{
				gcMoveGObjDL(sMNPlayersVSSlots[i].cursor, 32, unheld_priorities[unheld_id]);
			}
			gcMoveGObjDL(sMNPlayersVSSlots[sMNPlayersVSSlots[i].held_player].puck, 32, unheld_priorities[unheld_id] + 1);
			unheld_id--;
#ifdef PORT
			if (unheld_id < 0) unheld_id = 0;
#endif
		}
	}
	if (player != GMCOMMON_PLAYERS_MAX)
	{
		gcMoveGObjDL(sMNPlayersVSSlots[player].cursor, 32, unheld_priorities[unheld_id]);
	}
	gcMoveGObjDL(sMNPlayersVSSlots[puck].puck, 33, unheld_priorities[unheld_id] + 1);

	unheld_id--;
#ifdef PORT
	if (unheld_id < 0) unheld_id = 0;
#endif

	for (i = 0; i < (ARRAY_COUNT(is_held) + ARRAY_COUNT(unheld_priorities)) / 2; i++)
	{
		if ((i != player) && (is_held[i] == FALSE))
		{
			if (sMNPlayersVSSlots[i].cursor != NULL)
			{
				gcMoveGObjDL(sMNPlayersVSSlots[i].cursor, 32, unheld_priorities[unheld_id]);
			}
			unheld_id--;
#ifdef PORT
			if (unheld_id < 0) unheld_id = 0;
#endif
		}
	}
	return 0;
}

// 0x801375A8
void mnPlayersVSSetCursorPuckOffset(s32 player)
{
	sMNPlayersVSSlots[player].cursor_pickup_x =
	SObjGetStruct(sMNPlayersVSSlots[sMNPlayersVSSlots[player].held_player].puck)->pos.x - 11.0F;

	sMNPlayersVSSlots[player].cursor_pickup_y =
	SObjGetStruct(sMNPlayersVSSlots[sMNPlayersVSSlots[player].held_player].puck)->pos.y - -14.0F;
}

// 0x8013760C
void mnPlayersVSSetCursorGrab(s32 player, s32 held_player)
{
#if defined(PORT) && defined(REGION_REMIX)
	if (gmRemixTwelveCBTokenIsFree(held_player, (sMNPlayersVSSlots[held_player].pkind == nFTPlayerKindMan) ? TRUE : FALSE) == FALSE)
	{
		func_800269C0_275C0(nSYAudioFGMMenuDenied);

		return;
	}
	/* TagTeam.asm css.move_to_next_slot_on_pickup: taking the token again, not the recall, goes to the next slot. */
	if (sMNPlayersVSSlots[held_player].is_recalling == FALSE)
	{
		mnRemixTagTeamCssNextSlot(held_player, mnPlayersVSGetTagTeamStockCount(held_player));
	}
#endif
	sMNPlayersVSSlots[held_player].holder_player = player;
	sMNPlayersVSSlots[held_player].is_selected = FALSE;

	sMNPlayersVSSlots[player].cursor_status = nMNPlayersCursorStatusGrab;
	sMNPlayersVSSlots[player].held_player = held_player;

	sMNPlayersVSSlots[held_player].is_fighter_selected = FALSE;
#ifdef REGION_REMIX
	mnRemixSonicClassicReset(held_player);
#endif

	mnPlayersVSUpdateFighter(held_player);
	mnPlayersVSUpdateCursorGrabPriorities(player, held_player);
	mnPlayersVSSetCursorPuckOffset(player);
	mnPlayersVSUpdateCursor(sMNPlayersVSSlots[player].cursor, player, sMNPlayersVSSlots[player].cursor_status);

	sMNPlayersVSSlots[player].is_cursor_adjusting = TRUE;

	func_800269C0_275C0(nSYAudioFGMSamusDash);

	mnPlayersVSDestroyHandicapLevel(held_player);
	mnPlayersVSDestroyPortraitFlash(held_player);
	mnPlayersVSUpdateNameAndEmblem(held_player);
}

// 0x801376D0
sb32 mnPlayersVSCheckCursorPuckGrab(GObj *gobj, s32 player)
{
	s32 i;

	if ((sMNPlayersVSTotalTimeTics < sMNPlayersVSSlots[player].recall_end_tic) || (sMNPlayersVSSlots[player].is_recalling != FALSE))
	{
		return FALSE;
	}
	else if (sMNPlayersVSSlots[player].cursor_status != nMNPlayersCursorStatusHover)
	{
		return FALSE;
	}
	else for (i = ARRAY_COUNT(sMNPlayersVSSlots) - 1; i >= 0; i--)
	{
		if (player == i)
		{
			if
			(
				(sMNPlayersVSSlots[i].holder_player == GMCOMMON_PLAYERS_MAX) &&
				(sMNPlayersVSSlots[i].pkind != nFTPlayerKindNot) &&
				(mnPlayersVSCheckPuckInRange(gobj, player, i) != FALSE)
			)
			{
				mnPlayersVSSetCursorGrab(player, i);

				return TRUE;
			}
		}
		else if
		(
			(sMNPlayersVSSlots[i].holder_player == GMCOMMON_PLAYERS_MAX) &&
			(sMNPlayersVSSlots[i].pkind == nFTPlayerKindCom) &&
			(mnPlayersVSCheckPuckInRange(gobj, player, i) != FALSE)
		)
		{
			mnPlayersVSSetCursorGrab(player, i);

			return TRUE;
		}
	}
	return FALSE;
}

#ifdef REGION_REMIX
/**
 * TwelveCharBattle.asm 2860-2929: a defeated portrait cannot be taken into another game, and the winner of the last game can only
 * pick the portrait he won with.
 */
static sb32 mnPlayersVSTwelveCBIsSlotSelectable(s32 player, s32 slot)
{
	const GMRemixTwelveCBState *state = gmRemixTwelveCBGetState();
	s32 winner_slot = gmRemixTwelveCBGetWinnerPortrait(player);

	if (state == NULL)
	{
		return TRUE;
	}
	if (gmRemixTwelveCBGetPortraitStocks(state, slot) == 0)
	{
		return FALSE;
	}
	return ((winner_slot >= 0) && (winner_slot != slot)) ? FALSE : TRUE;
}

/**
 * prevent_defeated_char_select_: whether the portrait the token of a port sits on can be selected. Always TRUE outside the
 * 12-Character Battle.
 */
static sb32 mnPlayersVSTwelveCBCanSelectHeld(s32 held_player)
{
	if ((gmRemixTwelveCBIsActive() == FALSE) || (held_player >= ARRAY_COUNT(sMNPlayersVSTwelveCBPortrait)) ||
	    (sMNPlayersVSTwelveCBPortrait[held_player] == MNREMIX_TCB_NO_SLOT))
	{
		return TRUE;
	}
	return mnPlayersVSTwelveCBIsSlotSelectable(held_player, sMNPlayersVSTwelveCBPortrait[held_player]);
}

/** 12-Character Battle Random: a portrait of the player's half that he may take (CharacterSelect.asm 1155-1228). */
static s32 mnPlayersVSRandTwelveCBFighterKind(GObj *puck_gobj)
{
	s32 player = mnPlayersVSTwelveCBPlayerOfPuck(puck_gobj);
	s32 winner_slot = gmRemixTwelveCBGetWinnerPortrait(player);
	s32 slot;
	s32 attempt;

	for (attempt = 0; attempt < 100; attempt++)
	{
		s32 index = syUtilsRandTimeUCharRange(MNREMIX_TCB_ROWS * MNREMIX_TCB_HALF_COLUMNS);

		slot = (winner_slot >= 0) ? winner_slot :
		       (((index / MNREMIX_TCB_HALF_COLUMNS) * MNREMIX_TCB_COLUMNS) + (index % MNREMIX_TCB_HALF_COLUMNS) + (player * MNREMIX_TCB_HALF_COLUMNS));

		if ((mnPlayersVSTwelveCBIsSlotSelectable(player, slot) != FALSE) &&
		    (mnPlayersVSCheckFighterLocked(mnPlayersVSTwelveCBSlotFkind(slot)) == FALSE))
		{
			break;
		}
	}
	sMNPlayersVSTwelveCBPortrait[player] = slot;

	return mnPlayersVSTwelveCBSlotFkind(slot);
}

/**
 * 12-Character Battle: the fighter under the token of a player, who only reaches the portraits of his own half. A defeated portrait still
 * shows its fighter (in the defeated pose); mnPlayersVSSelectFighter refuses to select it.
 */
static s32 mnPlayersVSGetTwelveCBPuckFighterKind(s32 player)
{
	s32 slot = (player > 1) ? MNREMIX_TCB_NO_SLOT : mnPlayersVSTwelveCBGetHoveredSlot(player);
	s32 fkind;

	if (slot == MNREMIX_TCB_NO_SLOT)
	{
		return nFTKindNull;
	}
	fkind = mnPlayersVSTwelveCBSlotFkind(slot);

	if ((mnPlayersVSCheckFighterCrossed(fkind) != FALSE) || (mnPlayersVSCheckFighterLocked(fkind) != FALSE))
	{
		return nFTKindNull;
	}
	if (sMNPlayersVSSlots[player].is_selected == FALSE)
	{
		sMNPlayersVSTwelveCBPortrait[player] = slot;
	}
	return fkind;
}

s32 mnPlayersVSGetRemixPuckFighterKind(s32 player)
{
	SObj *sobj;
	s32 slot;
	s32 fkind;

	if (gmRemixTwelveCBIsActive() != FALSE)
	{
		return mnPlayersVSGetTwelveCBPuckFighterKind(player);
	}
	sobj = SObjGetStruct(sMNPlayersVSSlots[player].puck);
	slot = mnPlayersVSRemixSlotAtPoint((s32)sobj->pos.x + MNREMIX_CSS_TOKEN_HIT_OFFSET_X, (s32)sobj->pos.y + MNREMIX_CSS_TOKEN_HIT_OFFSET_Y);

	if (slot < 0)
	{
		if (mnRemixCssRandomBookendContains((s32)sobj->pos.x + MNREMIX_CSS_TOKEN_HIT_OFFSET_X, (s32)sobj->pos.y + MNREMIX_CSS_TOKEN_HIT_OFFSET_Y) != FALSE)
		{
			return REMIX_ID_RANDOM;
		}
		if (mnRemixCssBonusBookendContains((s32)sobj->pos.x + MNREMIX_CSS_TOKEN_HIT_OFFSET_X, (s32)sobj->pos.y + MNREMIX_CSS_TOKEN_HIT_OFFSET_Y) == FALSE)
		{
			return nFTKindNull;
		}
		fkind = mnRemixCssBonusGetFighterKind(player);

		return (mnPlayersVSCheckFighterLocked(fkind) != FALSE) ? nFTKindNull : mnRemixVariantGetFighterKind(player, fkind);
	}
	fkind = mnPlayersVSRemixGetFighterKind(slot);

	if ((mnPlayersVSCheckFighterCrossed(fkind) != FALSE) || (mnPlayersVSCheckFighterLocked(fkind) != FALSE))
	{
		return nFTKindNull;
	}
	return mnRemixVariantGetFighterKind(player, fkind);
}
#endif

// 0x8013782C
s32 mnPlayersVSGetPuckFighterKind(s32 player)
{
#ifdef REGION_REMIX
	return mnPlayersVSGetRemixPuckFighterKind(player);
#else
	SObj *sobj = SObjGetStruct(sMNPlayersVSSlots[player].puck);
	s32 pos_x = (s32) sobj->pos.x + 13;
	s32 pos_y = (s32) sobj->pos.y + 12;
	s32 fkind;
	sb32 is_in_range = ((pos_y > 35) && (pos_y < 79)) ? TRUE : FALSE;

	if (is_in_range != FALSE)
	{
		is_in_range = ((pos_x > 24) && (pos_x < 295)) ? TRUE : FALSE;

		if (is_in_range != FALSE)
		{
			fkind = mnPlayersVSGetFighterKind((pos_x - 25) / 45);

			if ((mnPlayersVSCheckFighterCrossed(fkind) != FALSE) || (mnPlayersVSCheckFighterLocked(fkind) != FALSE))
			{
				return nFTKindNull;
			}
			else return fkind;
		}
	}
	is_in_range = ((pos_y > 78) && (pos_y < 122)) ? TRUE : FALSE;

	if (is_in_range != FALSE)
	{
		is_in_range = ((pos_x > 24) && (pos_x < 295)) ? TRUE : FALSE;

		if (is_in_range != FALSE)
		{
			fkind = mnPlayersVSGetFighterKind(((pos_x - 25) / 45) + 6);

			if ((mnPlayersVSCheckFighterCrossed(fkind) != FALSE) || (mnPlayersVSCheckFighterLocked(fkind) != FALSE))
			{
				return nFTKindNull;
			}
			else return fkind;
		}
	}
	return nFTKindNull;
#endif
}

// 0x801379B8
void mnPlayersVSAdjustCursor(GObj *gobj, s32 player)
{
	s32 unused;
	Vec2i pos[/* */] =
	{
		{ 7, 15 },
		{ 9, 10 },
		{ 9, 15 }
	};
	f32 delta;
	sb32 is_in_range;

	if (sMNPlayersVSSlots[player].is_cursor_adjusting != FALSE)
	{
		delta = (sMNPlayersVSSlots[player].cursor_pickup_x - SObjGetStruct(sMNPlayersVSSlots[player].cursor)->pos.x) / 5.0F;
		is_in_range = ((delta >= -1.0F) && (delta <= 1.0F)) ? TRUE : FALSE;

		if (is_in_range != FALSE)
		{
			SObjGetStruct(sMNPlayersVSSlots[player].cursor)->pos.x = sMNPlayersVSSlots[player].cursor_pickup_x;
		}
		else SObjGetStruct(sMNPlayersVSSlots[player].cursor)->pos.x += delta;

		delta = (sMNPlayersVSSlots[player].cursor_pickup_y - SObjGetStruct(sMNPlayersVSSlots[player].cursor)->pos.y) / 5.0F;
		is_in_range = ((delta >= -1.0F) && (delta <= 1.0F)) ? TRUE : FALSE;

		if (is_in_range != FALSE)
		{
			SObjGetStruct(sMNPlayersVSSlots[player].cursor)->pos.y = sMNPlayersVSSlots[player].cursor_pickup_y;
		}
		else SObjGetStruct(sMNPlayersVSSlots[player].cursor)->pos.y += delta;

		if
		(
			(SObjGetStruct(sMNPlayersVSSlots[player].cursor)->pos.x == sMNPlayersVSSlots[player].cursor_pickup_x) &&
			(SObjGetStruct(sMNPlayersVSSlots[player].cursor)->pos.y == sMNPlayersVSSlots[player].cursor_pickup_y)
		)
		{
			sMNPlayersVSSlots[player].is_cursor_adjusting = FALSE;
		}
		SObjGetStruct(gobj)->next->pos.x = SObjGetStruct(gobj)->pos.x + pos[sMNPlayersVSSlots[player].cursor_status].x;
		SObjGetStruct(gobj)->next->pos.y = SObjGetStruct(gobj)->pos.y + pos[sMNPlayersVSSlots[player].cursor_status].y;
	}
	else if (sMNPlayersVSSlots[player].is_recalling == FALSE)
	{
		is_in_range =
		(
			(gSYControllerDevices[player].stick_range.x < -8) ||
			(gSYControllerDevices[player].stick_range.x > 8)
		) ? TRUE : FALSE;

		if (is_in_range != FALSE)
		{
			delta = (gSYControllerDevices[player].stick_range.x / 20.0F) + SObjGetStruct(gobj)->pos.x;
			is_in_range = ((delta >= 0.0F) && (delta <= 280.0F)) ? TRUE : FALSE;

			if (is_in_range != FALSE)
			{
				SObjGetStruct(gobj)->pos.x = delta;
				SObjGetStruct(gobj)->next->pos.x = SObjGetStruct(gobj)->pos.x + pos[sMNPlayersVSSlots[player].cursor_status].x;
			}
		}
		is_in_range =
		(
			(gSYControllerDevices[player].stick_range.y < -8) ||
			(gSYControllerDevices[player].stick_range.y > 8)
		) ? TRUE : FALSE;

		if (is_in_range != FALSE)
		{
			delta = (gSYControllerDevices[player].stick_range.y / -20.0F) + SObjGetStruct(gobj)->pos.y;
#ifdef REGION_REMIX
			is_in_range = ((delta >= 10.0F) && (delta <= MNREMIX_CSS_CURSOR_MAX_Y)) ? TRUE : FALSE;
#else
			is_in_range = ((delta >= 10.0F) && (delta <= 205.0F)) ? TRUE : FALSE;
#endif

			if (is_in_range != FALSE)
			{
				SObjGetStruct(gobj)->pos.y = delta;
				SObjGetStruct(gobj)->next->pos.y = SObjGetStruct(gobj)->pos.y + pos[sMNPlayersVSSlots[player].cursor_status].y;
			}
		}
	}
}

// 0x80137D4C
void mnPlayersVSUpdateCursorNoRecall(GObj *gobj, s32 player)
{
	s32 i;

	if ((SObjGetStruct(gobj)->pos.y > 124.0F) || (SObjGetStruct(gobj)->pos.y < 38.0F))
	{
		if (sMNPlayersVSSlots[player].cursor_status != nMNPlayersCursorStatusPointer)
		{
			mnPlayersVSUpdateCursor(gobj, player, nMNPlayersCursorStatusPointer);
			sMNPlayersVSSlots[player].cursor_status = nMNPlayersCursorStatusPointer;
		}
	}
	else if (sMNPlayersVSSlots[player].held_player == -1)
	{
		if (sMNPlayersVSSlots[player].cursor_status != nMNPlayersCursorStatusHover)
		{
			mnPlayersVSUpdateCursor(gobj, player, nMNPlayersCursorStatusHover);
			sMNPlayersVSSlots[player].cursor_status = nMNPlayersCursorStatusHover;
		}
	}
	else if (sMNPlayersVSSlots[player].cursor_status != nMNPlayersCursorStatusGrab)
	{
		mnPlayersVSUpdateCursor(gobj, player, nMNPlayersCursorStatusGrab);
		sMNPlayersVSSlots[player].cursor_status = nMNPlayersCursorStatusGrab;
	}
	if ((sMNPlayersVSSlots[player].cursor_status == nMNPlayersCursorStatusPointer) && (sMNPlayersVSSlots[player].is_selected != FALSE))
	{
		for (i = 0; i < ARRAY_COUNT(sMNPlayersVSSlots); i++)
		{
			if ((sMNPlayersVSSlots[i].is_selected == TRUE) && (mnPlayersVSCheckPuckInRange(gobj, player, i) != FALSE))
			{
				mnPlayersVSUpdateCursor(gobj, player, nMNPlayersCursorStatusHover);
				sMNPlayersVSSlots[player].cursor_status = nMNPlayersCursorStatusHover;
				
				break;
			}
		}
	}
}

// 0x80137EFC
void mnPlayersVSUpdateCostume(s32 player, s32 select_button)
{
	s32 costume;
#ifdef REGION_REMIX
	s32 shade = sMNPlayersVSSlots[player].shade;
	f32 sonic_frame;

	costume = sMNPlayersVSSlots[player].costume;
	mnRemixCostumeApplyButton(sMNPlayersVSSlots[player].fkind, select_button, &costume, &shade);
	costume = mnRemixCssCostumeAfterButton(sMNPlayersVSIsTeamBattle, sMNPlayersVSSlots[player].costume, costume);
	sonic_frame = mnRemixSonicClassicToggle(player, sMNPlayersVSSlots[player].fkind, select_button, sMNPlayersVSSlots[player].costume, costume, sMNPlayersVSIsTeamBattle, sMNPlayersVSSlots[player].player);

	if (sonic_frame != MNREMIX_SONIC_CLASSIC_NO_TOGGLE)
	{
		mnPlayersVSMakeFighter(sMNPlayersVSSlots[player].player, player, sMNPlayersVSSlots[player].fkind, costume);
		mnRemixSonicClassicRestoreFrame(player, sMNPlayersVSSlots[player].player, sonic_frame);
		sMNPlayersVSSlots[player].is_status_selected = FALSE;
	}
	costume = mnRemixSonicClassicCycleTeamCostume(player, sMNPlayersVSSlots[player].fkind, sMNPlayersVSIsTeamBattle, sMNPlayersVSSlots[player].team, costume);
	sMNPlayersVSSlots[player].costume = costume;
	sMNPlayersVSSlots[player].shade = shade;

	ftParamInitAllParts(sMNPlayersVSSlots[player].player, costume, shade);
	func_800269C0_275C0(nSYAudioFGMMenuScroll2);
	mnPlayersVSTagTeamWriteSlot(player);
#else
	costume = mnPlayersVSGetCostumeCommonID(sMNPlayersVSSlots[player].fkind, select_button);

	if (mnPlayersVSCheckCostumeUsed(sMNPlayersVSSlots[player].fkind, player, costume) != FALSE)
	{
		func_800269C0_275C0(nSYAudioFGMMenuDenied);
	}
	else
	{
		sMNPlayersVSSlots[player].costume = costume;
		sMNPlayersVSSlots[player].shade = mnPlayersVSGetShade(player);

		ftParamInitAllParts(sMNPlayersVSSlots[player].player, costume, sMNPlayersVSSlots[player].shade);
		func_800269C0_275C0(nSYAudioFGMMenuScroll2);
	}
#endif
}

// 0x80137F9C
sb32 mnPlayersVSCheckManFighterSelected(s32 player)
{
	if ((sMNPlayersVSSlots[player].is_selected != FALSE) && (sMNPlayersVSSlots[player].held_player == -1) && (sMNPlayersVSSlots[player].pkind == nFTPlayerKindMan))
	{
		return TRUE;
	}
	else return FALSE;
}

// 0x80137FF8
void mnPlayersVSRecallPuck(s32 player)
{
	sMNPlayersVSSlots[player].is_fighter_selected = FALSE;
#ifdef REGION_REMIX
	mnRemixSonicClassicReset(player);
#endif
	sMNPlayersVSSlots[player].is_selected = FALSE;
	sMNPlayersVSSlots[player].is_recalling = TRUE;
	sMNPlayersVSSlots[player].recall_tics = 0;
	sMNPlayersVSSlots[player].recall_start_x = SObjGetStruct(sMNPlayersVSSlots[player].puck)->pos.x;
	sMNPlayersVSSlots[player].recall_start_y = SObjGetStruct(sMNPlayersVSSlots[player].puck)->pos.y;

	sMNPlayersVSSlots[player].recall_end_x = SObjGetStruct(sMNPlayersVSSlots[player].cursor)->pos.x + 20.0F;

	if (sMNPlayersVSSlots[player].recall_end_x > 280.0F)
	{
		sMNPlayersVSSlots[player].recall_end_x = 280.0F;
	}
	sMNPlayersVSSlots[player].recall_end_y = SObjGetStruct(sMNPlayersVSSlots[player].cursor)->pos.y + -15.0F;

	if (sMNPlayersVSSlots[player].recall_end_y < 10.0F)
	{
		sMNPlayersVSSlots[player].recall_end_y = 10.0F;
	}
	if (sMNPlayersVSSlots[player].recall_end_y < sMNPlayersVSSlots[player].recall_start_y)
	{
		sMNPlayersVSSlots[player].recall_mid_y = sMNPlayersVSSlots[player].recall_end_y - 20.0F;
	}
	else sMNPlayersVSSlots[player].recall_mid_y = sMNPlayersVSSlots[player].recall_start_y - 20.0F;
}

// 0x801380F4
void mnPlayersVSBackToVSMode(void)
{
	gSCManagerSceneData.scene_prev = gSCManagerSceneData.scene_curr;
	gSCManagerSceneData.scene_curr = nSCKindVSMode;

#ifdef PORT
	{
		/* Classic Co-op context: B backs out to the 1P Mode menu, not VS
		 * Mode. Skip mnPlayersVSSetSceneData — the transfer battle state is
		 * VS staging and a classic entry has nothing to persist there. */
		extern int port_classic_coop_context(void);
		extern void port_classic_coop_set_context(int);
		if (port_classic_coop_context())
		{
			port_classic_coop_set_context(0);
			gSCManagerSceneData.scene_curr = nSCKind1PMode;

			mnPlayersVSPauseSlotProcesses();
			syAudioStopBGMAll();
			syTaskmanSetLoadScene();
			return;
		}
	}
#endif
	mnPlayersVSSetSceneData();
#if defined(PORT) && defined(REGION_REMIX)
	gmRemixModeLeaveCSS();
#endif
	mnPlayersVSPauseSlotProcesses();
#ifdef REGION_REMIX
	gmRemixMenuMusicStop();
#else
	syAudioStopBGMAll();
#endif
	syTaskmanSetLoadScene();
}

// 0x80138140
void mnPlayersVSDetectBack(s32 player)
{
	if (sMNPlayersVSSlots[player].is_hold_b != FALSE)
	{
		if (sMNPlayersVSSlots[player].hold_b_tics != 0)
		{
			sMNPlayersVSSlots[player].hold_b_tics++;

			if (sMNPlayersVSSlots[player].hold_b_tics <= 40)
			{
				if (gSYControllerDevices[player].button_hold & B_BUTTON)
				{
					if (sMNPlayersVSSlots[player].hold_b_tics == 40)
					{
						mnPlayersVSBackToVSMode();
					}
				}
				else
				{
					sMNPlayersVSSlots[player].is_hold_b = FALSE;
					sMNPlayersVSSlots[player].hold_b_tics = 0;
				}
			}
		}
	}
	else
	{
		if (gSYControllerDevices[player].button_tap & B_BUTTON)
		{
			sMNPlayersVSSlots[player].is_hold_b = TRUE;
		}
		sMNPlayersVSSlots[player].hold_b_tics = 1;
	}
}

// 0x80138218
s32 mnPlayersVSCheckBackInRange(GObj *gobj)
{
	f32 pos_x, pos_y;
	sb32 is_in_range;
	SObj *sobj;

	sobj = SObjGetStruct(gobj);

	pos_y = sobj->pos.y + 3.0F;

	is_in_range = ((pos_y < 13.0F) || (pos_y > 34.0F)) ? TRUE : FALSE;

	if (is_in_range != FALSE)
	{
		return FALSE;
	}
	pos_x = sobj->pos.x + 20.0F;

	is_in_range = ((pos_x >= 244.0F) && (pos_x <= 292.0F)) ? TRUE : FALSE;

	if (is_in_range != FALSE)
	{
		return TRUE;
	}
	else return FALSE;
}

#ifdef REGION_REMIX
/**
 * Z and R held scroll the bonus fighters while the token held by the cursor of `player` is over the bonus bookend
 * (CharacterSelect.asm check_variant_input_ _shared). Any other frame rearms the repeat timer of the cursor.
 */
static void mnPlayersVSRemixUpdateBonusScroll(s32 player)
{
	s32 token = sMNPlayersVSSlots[player].held_player;
	sb32 is_over_bookend;

	if (token < 0)
	{
		mnRemixCssBonusScroll(player, player, 0, FALSE);
		return;
	}
	is_over_bookend = ((sMNPlayersVSSlots[token].fkind != nFTKindNull) &&
	                   (mnPlayersVSRemixGetPortrait(sMNPlayersVSSlots[token].fkind) == MNREMIX_CSS_BONUS_BOOKEND_SLOT)) ? TRUE : FALSE;

	if (mnRemixCssBonusScroll(token, player, gSYControllerDevices[player].button_hold, is_over_bookend) != FALSE)
	{
		func_800269C0_275C0(nSYAudioFGMMenuScroll2);
	}
}

/** TRUE when the cursor presses the card image of a panel (CharacterSelect.asm check_image_press_ on the panel object). */
static sb32 mnPlayersVSCheckCursorOverPanel(GObj *cursor_gobj, s32 panel)
{
	SObj *card_sobj;
	SObj *cursor_sobj;

	if (sMNPlayersVSSlots[panel].panel == NULL)
	{
		return FALSE;
	}
	card_sobj = SObjGetStruct(sMNPlayersVSSlots[panel].panel);
	cursor_sobj = SObjGetStruct(cursor_gobj);

	return mnRemixCssCursorPressesImage(cursor_sobj->pos.x, cursor_sobj->pos.y, card_sobj->pos.x, card_sobj->pos.y,
	                                    card_sobj->sprite.width, card_sobj->sprite.height) != 0;
}

/**
 * Panel the C buttons act on this frame (Costumes.asm cpu_costumes_): the CPU panel under the cursor of a player pressing a
 * C button, or the player's own panel.
 *
 * @param gobj Cursor GObj of the player.
 * @param player Player whose cursor pressed.
 * @return Panel whose costume or shade changes.
 */
static s32 mnPlayersVSGetCostumeButtonPanel(GObj *gobj, s32 player)
{
	const u16 c_buttons = U_CBUTTONS | R_CBUTTONS | D_CBUTTONS | L_CBUTTONS;
	int is_cpu_panel[GMCOMMON_PLAYERS_MAX];
	int is_cursor_over[GMCOMMON_PLAYERS_MAX];
	s32 panel;

	if ((gSYControllerDevices[player].button_tap & c_buttons) == 0)
	{
		return player;
	}
	for (panel = 0; panel < GMCOMMON_PLAYERS_MAX; panel++)
	{
		is_cpu_panel[panel] = (sMNPlayersVSSlots[panel].pkind == nFTPlayerKindCom) ? 1 : 0;
		is_cursor_over[panel] = ((is_cpu_panel[panel] != 0) && (mnPlayersVSCheckCursorOverPanel(gobj, panel) != FALSE)) ? 1 : 0;
	}
	return mnRemixCssCpuCostumePanel(player, is_cpu_panel, is_cursor_over, GMCOMMON_PLAYERS_MAX);
}

/* FGM.asm menu.TOGGLE (CharacterSelect.asm check_picker_press_) */
#define MNPLAYERSVS_PICKER_FGM_TOGGLE 163

/**
 * Whether the cursor presses the yellow stock or time picker while it can switch its reading (CharacterSelect.asm
 * check_picker_press_).
 *
 * @param gobj Cursor GObj of the player.
 * @return TRUE when the picker toggles.
 */
static sb32 mnPlayersVSCheckPickerPress(GObj *gobj)
{
	SObj *cursor_sobj = SObjGetStruct(gobj);
	SObj *picker_sobj;

	if ((sMNPlayersVSGameRuleGObj == NULL) || (mnRemixGoalPickerCanToggle(sMNPlayersVSGameRule) == FALSE))
	{
		return FALSE;
	}
	picker_sobj = SObjGetStruct(sMNPlayersVSGameRuleGObj);

	return (mnRemixGoalRulesPickerPressed(cursor_sobj->pos.x, cursor_sobj->pos.y, picker_sobj->pos.x, picker_sobj->pos.y,
	                                      picker_sobj->sprite.width, picker_sobj->sprite.height) != 0) ? TRUE : FALSE;
}

/** Switches the picker between its two readings and draws the one it now shows. */
static void mnPlayersVSTogglePicker(void)
{
	sMNPlayersVSTimeValue = mnRemixGoalPickerToggle(sMNPlayersVSTimeValue, &sMNPlayersVSGameRule);

	func_800269C0_275C0(MNPLAYERSVS_PICKER_FGM_TOGGLE);

	if (sMNPlayersVSGameRule == SCBATTLE_GAMERULE_TIME)
	{
		mnPlayersVSMakeTimeSelect(sMNPlayersVSTimeValue);
	}
	else mnPlayersVSMakeStockSelect(sMNPlayersVSStockValue);
}

/**
 * Smashketball needs exactly two teams (Smashketball.asm prevent_start_unless_two_teams_).
 *
 * @return TRUE when the match may start.
 */
static sb32 mnPlayersVSCheckModeTeams(void)
{
	s32 pkinds[GMCOMMON_PLAYERS_MAX];
	s32 fkinds[GMCOMMON_PLAYERS_MAX];
	s32 teams[GMCOMMON_PLAYERS_MAX];
	s32 player;

	for (player = 0; player < GMCOMMON_PLAYERS_MAX; player++)
	{
		pkinds[player] = sMNPlayersVSSlots[player].pkind;
		fkinds[player] = sMNPlayersVSSlots[player].fkind;
		teams[player] = sMNPlayersVSSlots[player].team;
	}
	return mnRemixCssModeTeamsAllowStart(pkinds, fkinds, teams);
}

/* FGM.asm menu.CONFIRM (TagTeam.asm css.clear_slot_and_go_to_previous_slot_) */
#define MNPLAYERSVS_TAGTEAM_FGM_CONFIRM 158

/**
 * TagTeam.asm css.clear_slot_and_go_to_previous_slot_ and check_recall_with_a_. A on the portraits with a placed token takes the
 * token back and goes to the next slot; B with the token in hand empties the slot being picked and goes back one.
 *
 * @param player Player whose buttons are read.
 */
static void mnPlayersVSTagTeamCursorButtons(s32 player)
{
	s32 held_player;

	if (mnRemixTagTeamCssIsActive() == FALSE)
	{
		return;
	}
	if (gSYControllerDevices[player].button_tap & A_BUTTON)
	{
		if
		(
			(mnPlayersVSCheckManFighterSelected(player) != FALSE) &&
			(sMNPlayersVSSlots[player].cursor_status == nMNPlayersCursorStatusHover) &&
			(sMNPlayersVSTotalTimeTics >= sMNPlayersVSSlots[player].recall_end_tic)
		)
		{
			mnRemixTagTeamCssNextSlot(player, mnPlayersVSGetTagTeamStockCount(player));
			mnPlayersVSRecallPuck(player);
		}
		return;
	}
	held_player = sMNPlayersVSSlots[player].held_player;

	if (((gSYControllerDevices[player].button_tap & B_BUTTON) == 0) || (held_player < 0) || (held_player >= GMCOMMON_PLAYERS_MAX) ||
	    (sMNPlayersVSSlots[held_player].pkind == nFTPlayerKindNot))
	{
		return;
	}
	if (mnRemixTagTeamCssStepBack(held_player) != FALSE)
	{
		mnPlayersVSTagTeamWriteSlot(held_player);
		func_800269C0_275C0(MNPLAYERSVS_TAGTEAM_FGM_CONFIRM);
	}
}
#endif

// 0x801382E0
void mnPlayersVSCursorProcUpdate(GObj *gobj)
{
	s32 unused[5];
	s32 player = gobj->user_data.s;
	s32 costume_panel = player;

	mnPlayersVSAdjustCursor(gobj, player);
#if defined(PORT) && defined(REGION_REMIX)
	if ((mnRemixPanelMenuHoldPress(player, (gSYControllerDevices[player].button_hold & A_BUTTON) ? TRUE : FALSE, SObjGetStruct(gobj)->pos.x,
	                               SObjGetStruct(gobj)->pos.y) != FALSE) && (gmRemixTwelveCBIsActive() == FALSE))
	{
		mnPlayersVSCheckStockModeArrowPress(gobj);
	}
#endif
	if
	(
		(gSYControllerDevices[player].button_tap & A_BUTTON) &&
		(mnPlayersVSCheckPlayerKindSelectAllPlayer(gobj, player) == FALSE) &&
		(mnPlayersVSSelectFighter(gobj, player, sMNPlayersVSSlots[player].held_player, nMNPlayersSelectButtonA) == FALSE) &&
		(mnPlayersVSCheckCursorPuckGrab(gobj, player) == FALSE)
	)
	{
#ifdef PORT
		/* Classic Co-op context: the difficulty arrows live inside the
		 * game-mode label's hit zone, so test them first; the stock counter
		 * wraps at the 1P range (1-5) instead of VS's 99. */
		{
			extern int port_classic_coop_context(void);
			if (port_classic_coop_context() && mnPlayersVSCheckClassicLevelArrowPress(gobj) != FALSE)
			{
				goto classic_arrows_consumed;
			}
		}
#endif
#if defined(PORT) && defined(REGION_REMIX)
		if (mnRemixPanelMenuPress(SObjGetStruct(gobj)->pos.x, SObjGetStruct(gobj)->pos.y) != FALSE)
		{
			goto classic_arrows_consumed;
		}
		if ((gmRemixTwelveCBIsActive() != FALSE) && (mnPlayersVSCheckTwelveCBPress(gobj) != FALSE))
		{
			goto classic_arrows_consumed;
		}
		if ((gmRemixTwelveCBIsActive() == FALSE) && (mnPlayersVSCheckStockModeArrowPress(gobj) != FALSE))
		{
			goto classic_arrows_consumed;
		}
#endif
		if (mnPlayersVSCheckTimeArrowRInRange(gobj) != FALSE)
		{
			if (sMNPlayersVSGameRule == SCBATTLE_GAMERULE_TIME)
			{
				sMNPlayersVSTimeValue = mnPlayersVSGetNextTimeValue(sMNPlayersVSTimeValue);
				mnPlayersVSMakeTimeSelect(sMNPlayersVSTimeValue);
			}
#if defined(PORT) && defined(REGION_REMIX)
			else if (gGMRemixStaminaRule != FALSE)
			{
				mnRemixVSStaminaScrollHPCSS(TRUE);
				mnPlayersVSMakeStockSelect(sMNPlayersVSStockValue);
			}
#endif
			else
			{
				s32 stock_max = 98;
#ifdef PORT
				{
					extern int port_classic_coop_context(void);
					if (port_classic_coop_context())
					{
						stock_max = 4;
					}
				}
#endif
#ifdef REGION_REMIX
				sMNPlayersVSStockValue = mnRemixStockRangeNext(mnPlayersVSGetStockRange(), sMNPlayersVSStockValue, stock_max);
#else
				if ((sMNPlayersVSStockValue + 1) > stock_max)
				{
					sMNPlayersVSStockValue = 0;
				}
				else sMNPlayersVSStockValue++;
#endif

				mnPlayersVSMakeStockSelect(sMNPlayersVSStockValue);
			}
			func_800269C0_275C0(nSYAudioFGMMenuScroll2);
		}
		else if (mnPlayersVSCheckTimeArrowLInRange(gobj))
		{
			if (sMNPlayersVSGameRule == SCBATTLE_GAMERULE_TIME)
			{
				sMNPlayersVSTimeValue = mnPlayersVSGetPrevTimeValue(sMNPlayersVSTimeValue);
				mnPlayersVSMakeTimeSelect(sMNPlayersVSTimeValue);
			}
#if defined(PORT) && defined(REGION_REMIX)
			else if (gGMRemixStaminaRule != FALSE)
			{
				mnRemixVSStaminaScrollHPCSS(FALSE);
				mnPlayersVSMakeStockSelect(sMNPlayersVSStockValue);
			}
#endif
			else
			{
				s32 stock_max = 98;
#ifdef PORT
				{
					extern int port_classic_coop_context(void);
					if (port_classic_coop_context())
					{
						stock_max = 4;
					}
				}
#endif
#ifdef REGION_REMIX
				sMNPlayersVSStockValue = mnRemixStockRangePrev(mnPlayersVSGetStockRange(), sMNPlayersVSStockValue, stock_max);
#else
				if ((sMNPlayersVSStockValue - 1) < 0)
				{
					sMNPlayersVSStockValue = stock_max;
				}
				else sMNPlayersVSStockValue--;
#endif

				mnPlayersVSMakeStockSelect(sMNPlayersVSStockValue);
			}
			func_800269C0_275C0(nSYAudioFGMMenuScroll2);
		}
#if defined(PORT) && defined(REGION_REMIX)
		else if (mnPlayersVSCheckPickerPress(gobj) != FALSE)
		{
			mnPlayersVSTogglePicker();
		}
#endif
		else if (mnPlayersVSCheckGameModeInRange(gobj))
		{
#ifdef PORT
			/* Classic context: team battle stays forced off. */
			extern int port_classic_coop_context(void);
			if (!port_classic_coop_context())
#endif
			mnPlayersVSUpdateGameMode();
		}
		else if (mnPlayersVSCheckBackInRange(gobj) != FALSE)
		{
			mnPlayersVSBackToVSMode();
			func_800269C0_275C0(nSYAudioFGMMenuScroll2);
		}
		else if (mnPlayersVSCheckTeamSelectInRangeAll(gobj, player) == FALSE)
		{
			mnPlayersVSCheckHandicapArrowInRangeAll(gobj, player);
		}
#ifdef PORT
classic_arrows_consumed:;
#endif
	}
#ifdef REGION_REMIX
	mnRemixVariantHandleInput(sMNPlayersVSSlots[player].held_player, gSYControllerDevices[player].button_tap);

	if (gmRemixTwelveCBIsActive() != FALSE)
	{
		mnPlayersVSTwelveCBUpdateCustom(player);
		mnPlayersVSTwelveCBUpdateManualStocks(player);
	}
	else mnPlayersVSRemixUpdateBonusScroll(player);

	if
	(
		(gmRemixToggle(l_random_char) != 0) &&
		(gSYControllerDevices[player].button_tap & L_TRIG) &&
		(sMNPlayersVSSlots[player].is_recalling == FALSE) &&
		(sMNPlayersVSSlots[player].pkind == nFTPlayerKindMan) &&
		(mnRemixCssLRandomRolls(player, sMNPlayersVSSlots[player].held_player, sMNPlayersVSSlots[player].fkind != nFTKindNull) != FALSE)
	)
	{
		/* select_random_char_ also rolls a placed token: mnPlayersVSSelectFighterPuck reads the token from the cursor's hand */
		sMNPlayersVSSlots[player].held_player = player;
		sMNPlayersVSSlots[player].fkind = mnPlayersVSRandFighterKind(sMNPlayersVSSlots[player].puck);

		mnPlayersVSUpdateFighter(player);
		mnPlayersVSUpdateNameAndEmblem(player);
		mnPlayersVSSelectFighterPuck(player, nMNPlayersSelectButtonA);
	}
#endif
#ifdef REGION_REMIX
	costume_panel = mnPlayersVSGetCostumeButtonPanel(gobj, player);

	if (mnRemixCssCostumeButtonsActive(sMNPlayersVSIsTeamBattle, sMNPlayersVSSlots[costume_panel].is_fighter_selected, sMNPlayersVSSlots[costume_panel].held_player) != FALSE)
#else
	if (sMNPlayersVSIsTeamBattle == FALSE)
#endif
	{
		if
		(
			(gSYControllerDevices[player].button_tap & U_CBUTTONS) &&
			(mnPlayersVSSelectFighter(gobj, costume_panel, sMNPlayersVSSlots[costume_panel].held_player, 0) == FALSE) &&
			(sMNPlayersVSSlots[costume_panel].is_fighter_selected != FALSE)
		)
		{
			mnPlayersVSUpdateCostume(costume_panel, 0);
		}
		if
		(
			(gSYControllerDevices[player].button_tap & R_CBUTTONS) &&
			(mnPlayersVSSelectFighter(gobj, costume_panel, sMNPlayersVSSlots[costume_panel].held_player, 1) == FALSE) &&
			(sMNPlayersVSSlots[costume_panel].is_fighter_selected != FALSE)
		)
		{
			mnPlayersVSUpdateCostume(costume_panel, 1);
		}
		if
		(
			(gSYControllerDevices[player].button_tap & D_CBUTTONS) &&
			(mnPlayersVSSelectFighter(gobj, costume_panel, sMNPlayersVSSlots[costume_panel].held_player, 2) == FALSE) &&
			(sMNPlayersVSSlots[costume_panel].is_fighter_selected != FALSE)
		)
		{
			mnPlayersVSUpdateCostume(costume_panel, 2);
		}
		if
		(
			(gSYControllerDevices[player].button_tap & L_CBUTTONS) &&
			(mnPlayersVSSelectFighter(gobj, costume_panel, sMNPlayersVSSlots[costume_panel].held_player, 3) == FALSE) &&
			(sMNPlayersVSSlots[costume_panel].is_fighter_selected != FALSE)
		)
		{
			mnPlayersVSUpdateCostume(costume_panel, 3);
		}
	}
	else if (gSYControllerDevices[player].button_tap & (U_CBUTTONS | R_CBUTTONS | D_CBUTTONS | L_CBUTTONS))
	{
		mnPlayersVSSelectFighter(gobj, costume_panel, sMNPlayersVSSlots[costume_panel].held_player, nMNPlayersSelectButtonA);
	}
	if ((gSYControllerDevices[player].button_tap & B_BUTTON) && (mnPlayersVSCheckManFighterSelected(player) != FALSE))
	{
		mnPlayersVSRecallPuck(player);
	}
#if defined(PORT) && defined(REGION_REMIX)
	mnPlayersVSTagTeamCursorButtons(player);
#endif
	if (sMNPlayersVSSlots[player].is_recalling == FALSE)
	{
		mnPlayersVSDetectBack(player);
	}
	if (sMNPlayersVSSlots[player].is_recalling == FALSE)
	{
		mnPlayersVSUpdateCursorNoRecall(gobj, player);
	}
}

// 0x801386E4
void mnPlayersVSUpdatePuck(GObj *gobj, s32 puck)
{
	SObj *sobj;
	f32 pos_x, pos_y;
	intptr_t offsets[/* */] =
	{
		llMNPlayersCommon1PPuckSprite,
		llMNPlayersCommon2PPuckSprite,
		llMNPlayersCommon3PPuckSprite,
		llMNPlayersCommon4PPuckSprite,
		llMNPlayersCommonCPPuckSprite
	};

	pos_x = SObjGetStruct(gobj)->pos.x;
	pos_y = SObjGetStruct(gobj)->pos.y;

	gcRemoveSObjAll(gobj);

	sobj = lbCommonMakeSObjForGObj(gobj, lbRelocGetFileData(Sprite*, sMNPlayersVSFiles[0], offsets[puck]));
	sobj->pos.x = pos_x;
	sobj->pos.y = pos_y;
	sobj->sprite.attr &= ~SP_FASTCOPY;
	sobj->sprite.attr |= SP_TRANSPARENT;
#ifdef REGION_REMIX
	if (gmRemixTwelveCBIsActive() == FALSE)
	{
		mnRemixCssTokenScale(gobj);
	}
#endif
}

// 0x80138798
void mnPlayersVSCenterPuckInPortrait(GObj *gobj, s32 fkind)
{
	s32 portrait = mnPlayersVSGetPortrait(fkind);

#ifdef REGION_REMIX
	if (gmRemixTwelveCBIsActive() != FALSE)
	{
		s32 player = mnPlayersVSTwelveCBPlayerOfPuck(gobj);

		portrait = mnPlayersVSTwelveCBGetPortrait(player, fkind);
		SObjGetStruct(gobj)->pos.x = mnRemixTwelveCBLayoutCellX(portrait) + ((MNREMIX_TCB_CELL_SIZE / 2) - 13);
		SObjGetStruct(gobj)->pos.y = mnRemixTwelveCBLayoutCellY(portrait) + ((MNREMIX_TCB_CELL_SIZE / 2) - 12);
		return;
	}
	mnRemixCssTokenPlace(gobj, fkind);
#else
	if (portrait >= 6)
	{
		SObjGetStruct(gobj)->pos.x = (portrait * 45) - (6 * 45) + 36;
		SObjGetStruct(gobj)->pos.y = 89.0F;
	}
	else
	{
		SObjGetStruct(gobj)->pos.x = (portrait * 45) + 36;
		SObjGetStruct(gobj)->pos.y = 46.0F;
	}
#endif
}

// 0x80138848
s32 mnPlayersVSRandFighterKind(GObj *gobj)
{
	s32 fkind;

#ifdef REGION_REMIX
	if (gmRemixTwelveCBIsActive() != FALSE)
	{
		fkind = mnPlayersVSRandTwelveCBFighterKind(gobj);
		mnPlayersVSCenterPuckInPortrait(gobj, fkind);

		return fkind;
	}
	do
	{
		fkind = mnRemixRandomPickFighterKind();
	}
	while ((fkind == nFTKindNull) || (mnPlayersVSCheckFighterCrossed(fkind) != FALSE) || (mnPlayersVSCheckFighterLocked(fkind) != FALSE));
#else
	do
	{
		do
		{
			fkind = syUtilsRandTimeUCharRange(nFTKindPlayableEnd + 1);
		}
		while (mnPlayersVSCheckFighterCrossed(fkind) != FALSE);
	}
	while (mnPlayersVSCheckFighterLocked(fkind) != FALSE);
#endif

	mnPlayersVSCenterPuckInPortrait(gobj, fkind);

	return fkind;
}

// 0x801388A4
void mnPlayersVSMovePuck(s32 player)
{
	SObjGetStruct(sMNPlayersVSSlots[player].puck)->pos.x += sMNPlayersVSSlots[player].puck_vel_x;
	SObjGetStruct(sMNPlayersVSSlots[player].puck)->pos.y += sMNPlayersVSSlots[player].puck_vel_y;
}

#if defined(PORT) && defined(REGION_REMIX)
static s32 sMNPlayersVSTwelveCBPreviousHoverSlot[2] = { MNREMIX_TCB_NO_SLOT, MNREMIX_TCB_NO_SLOT };

/**
 * TwelveCharBattle.asm portrait_change_: whether the portrait under the token of a player differs from the one of the previous frame.
 * Only the hover of the 12-Character Battle counts; a player whose token is placed keeps his portrait.
 *
 * @param player Player of the token.
 * @param fkind Fighter under the token, nFTKindNull when it is over none.
 * @return TRUE when the portrait changed.
 */
static sb32 mnPlayersVSTwelveCBCheckPortraitChanged(s32 player, s32 fkind)
{
	s32 slot;
	sb32 is_changed;

	if ((gmRemixTwelveCBIsActive() == FALSE) || (player >= ARRAY_COUNT(sMNPlayersVSTwelveCBPreviousHoverSlot)) ||
	    (sMNPlayersVSSlots[player].is_selected != FALSE))
	{
		return FALSE;
	}
	slot = (fkind == nFTKindNull) ? MNREMIX_TCB_NO_SLOT : sMNPlayersVSTwelveCBPortrait[player];
	is_changed = (slot != sMNPlayersVSTwelveCBPreviousHoverSlot[player]) ? TRUE : FALSE;
	sMNPlayersVSTwelveCBPreviousHoverSlot[player] = slot;

	return is_changed;
}
#endif

// 0x801388F8
void mnPlayersVSPuckProcUpdate(GObj *gobj)
{
	s32 fkind;
	s32 player = gobj->user_data.s;
#if defined(PORT) && defined(REGION_REMIX)
	sb32 is_portrait_changed;
#endif

	if (sMNPlayersVSTotalTimeTics < 30)
	{
		gobj->flags = GOBJ_FLAG_HIDDEN;
	}
	else if
	(
		(sMNPlayersVSSlots[player].pkind == nFTPlayerKindCom) ||
		(
			(sMNPlayersVSSlots[player].pkind == nFTPlayerKindMan) &&
			(
				(sMNPlayersVSSlots[player].cursor_status != nMNPlayersCursorStatusPointer) ||
				(sMNPlayersVSSlots[player].is_selected == TRUE) ||
				(sMNPlayersVSSlots[player].is_recalling == TRUE)
			)
		)
	)
	{
		gobj->flags = GOBJ_FLAG_NONE;
	}
	else gobj->flags = GOBJ_FLAG_HIDDEN;
	
	if ((sMNPlayersVSSlots[player].is_selected == FALSE) && (sMNPlayersVSSlots[player].holder_player != GMCOMMON_PLAYERS_MAX))
	{
		if (sMNPlayersVSSlots[sMNPlayersVSSlots[player].holder_player].is_cursor_adjusting == FALSE)
		{
			if (sMNPlayersVSSlots[sMNPlayersVSSlots[player].holder_player].cursor != NULL)
			{
#ifdef REGION_REMIX
				if (gmRemixTwelveCBIsActive() == FALSE)
				{
					mnRemixCssTokenFollow(gobj, sMNPlayersVSSlots[sMNPlayersVSSlots[player].holder_player].cursor);
				}
				else
#endif
				{
					SObjGetStruct(gobj)->pos.x = SObjGetStruct(sMNPlayersVSSlots[sMNPlayersVSSlots[player].holder_player].cursor)->pos.x + 11.0F;
					SObjGetStruct(gobj)->pos.y = SObjGetStruct(sMNPlayersVSSlots[sMNPlayersVSSlots[player].holder_player].cursor)->pos.y + -14.0F;
				}
			}
		}
	}
	else mnPlayersVSMovePuck(player);

	fkind = mnPlayersVSGetPuckFighterKind(player);
#if defined(PORT) && defined(REGION_REMIX)
	is_portrait_changed = mnPlayersVSTwelveCBCheckPortraitChanged(player, fkind);
#endif

	switch (sMNPlayersVSSlots[player].pkind)
	{
	case nFTPlayerKindNot:
		if ((sMNPlayersVSControllerOrders[player] != -1) && (fkind != nFTKindNull))
		{
			sMNPlayersVSSlots[player].pkind = nFTPlayerKindMan;

			mnPlayersVSUpdatePlayerKind(player);
			mnPlayersVSUpdatePlayerKindSelect(sMNPlayersVSSlots[player].type_button, player, sMNPlayersVSSlots[player].pkind);
			mnPlayersVSUpdatePuckDisplay(sMNPlayersVSSlots[player].puck, player);
		}
		else break;

	default:
		if ((sMNPlayersVSSlots[player].pkind == nFTPlayerKindCom) && (fkind != sMNPlayersVSSlots[player].fkind) && (fkind == nFTKindNull))
		{
			if (sMNPlayersVSSlots[player].holder_player != GMCOMMON_PLAYERS_MAX)
			{
				mnPlayersVSSelectFighterPuck(sMNPlayersVSSlots[player].holder_player, 4);
			}
		}
#if defined(PORT) && defined(REGION_REMIX)
		/* TwelveCharBattle.asm portrait_change_: a new portrait id updates the panel even when the character is the same */
		if ((sMNPlayersVSSlots[player].is_selected == FALSE) && ((fkind != sMNPlayersVSSlots[player].fkind) || (is_portrait_changed != FALSE)))
#else
		if ((sMNPlayersVSSlots[player].is_selected == FALSE) && (fkind != sMNPlayersVSSlots[player].fkind))
#endif
		{
			sMNPlayersVSSlots[player].fkind = fkind;

			mnPlayersVSUpdateFighter(player);
			mnPlayersVSUpdateNameAndEmblem(player);
		}
	}
}

// 0x80138B6C
void mnPlayersVSMakeCursorCamera(void)
{
	CObj *cobj = CObjGetStruct
	(
		gcMakeCameraGObj
		(
			nGCCommonKindSceneCamera,
			NULL,
			16,
			GOBJ_PRIORITY_DEFAULT,
			lbCommonDrawSprite,
			20,
			COBJ_MASK_DLLINK(32),
			~0,
			FALSE,
			nGCProcessKindFunc,
			NULL,
			1,
			FALSE
		)
	);
	syRdpSetViewport(&cobj->viewport, 10.0F, 10.0F, 310.0F, 230.0F);
}

// 0x80138C0C
void mnPlayersVSMakePuckCamera(void)
{
	CObj *cobj = CObjGetStruct
	(
		gcMakeCameraGObj
		(
			nGCCommonKindSceneCamera,
			NULL,
			16,
			GOBJ_PRIORITY_DEFAULT,
			lbCommonDrawSprite,
			25,
			COBJ_MASK_DLLINK(33),
			~0,
			FALSE,
			nGCProcessKindFunc,
			NULL,
			1,
			FALSE
		)
	);
	syRdpSetViewport(&cobj->viewport, 10.0F, 10.0F, 310.0F, 230.0F);
}

// 0x80138CAC
void mnPlayersVSMakeHandicapLevelCamera(void)
{
	CObj *cobj = CObjGetStruct
	(
		gcMakeCameraGObj
		(
			nGCCommonKindSceneCamera,
			NULL,
			16,
			GOBJ_PRIORITY_DEFAULT,
			lbCommonDrawSprite,
			43,
			COBJ_MASK_DLLINK(35),
			~0,
			FALSE,
			nGCProcessKindFunc,
			NULL,
			1,
			FALSE
		)
	);
	syRdpSetViewport(&cobj->viewport, 10.0F, 10.0F, 310.0F, 230.0F);
}

// 0x80138D4C
void mnPlayersVSMakeReadyCamera(void)
{
	CObj *cobj = CObjGetStruct
	(
		gcMakeCameraGObj
		(
			nGCCommonKindSceneCamera,
			NULL,
			16,
			GOBJ_PRIORITY_DEFAULT,
			lbCommonDrawSprite,
			10,
			COBJ_MASK_DLLINK(38),
			~0,
			FALSE,
			nGCProcessKindFunc,
			NULL,
			1,
			FALSE
		)
	);
	syRdpSetViewport(&cobj->viewport, 10.0F, 10.0F, 310.0F, 230.0F);
}

// 0x80138DEC
void mnPlayersVSMakeCursor(s32 player)
{
	GObj *gobj;
	s32 unused;

	intptr_t unused_offsets[/* */] =
	{
		llMNPlayersCommon1PTextGradientSprite,
		llMNPlayersCommon2PTextGradientSprite,
		llMNPlayersCommon3PTextGradientSprite,
		llMNPlayersCommon4PTextGradientSprite
	};
	Vec2f pos[/* */] =
	{
		{  40.0F, 170.0F },
		{ 108.0F, 170.0F },
		{ 176.0F, 170.0F },
		{ 244.0F, 170.0F }
	};
	u32 priorities[/* */] = { 6, 4, 2, 0 };

	sMNPlayersVSSlots[player].cursor = gobj = lbCommonMakeSpriteGObj
	(
		0,
		NULL,
		19,
		GOBJ_PRIORITY_DEFAULT,
		lbCommonDrawSObjAttr,
		32,
		priorities[player],
		~0,
		lbRelocGetFileData
		(
			Sprite*,
			sMNPlayersVSFiles[0],
			llMNPlayersCommonCursorHandGrabSprite
		),
		nGCProcessKindFunc,
		mnPlayersVSCursorProcUpdate,
		2
	);
	gobj->user_data.s = player;

	SObjGetStruct(gobj)->pos.x = pos[mnPlayersVSGetPanelIndex(player)].x;
	SObjGetStruct(gobj)->pos.y = pos[mnPlayersVSGetPanelIndex(player)].y;
	SObjGetStruct(gobj)->sprite.attr &= ~SP_FASTCOPY;
	SObjGetStruct(gobj)->sprite.attr |= SP_TRANSPARENT;

	mnPlayersVSUpdateCursor(gobj, player, 0);
}

// 0x80138FA0
void mnPlayersVSPuckProcDisplay(GObj *gobj)
{
	gDPPipeSync(gSYTaskmanDLHeads[0]++);
	gDPSetCycleType(gSYTaskmanDLHeads[0]++, G_CYC_1CYCLE);
	gDPSetPrimColor(gSYTaskmanDLHeads[0]++, 0, 0, 0xFF, 0xFF, 0xFF, 0xFF);
	gDPSetEnvColor
	(
		gSYTaskmanDLHeads[0]++,
		sMNPlayersVSPuckGlowColor,
		sMNPlayersVSPuckGlowColor,
		sMNPlayersVSPuckGlowColor,
		sMNPlayersVSPuckGlowColor
	);
	gDPSetCombineLERP(gSYTaskmanDLHeads[0]++, TEXEL0, PRIMITIVE, ENVIRONMENT, PRIMITIVE,  0, 0, 0, TEXEL0,  TEXEL0, PRIMITIVE, ENVIRONMENT, PRIMITIVE,  0, 0, 0, TEXEL0);
	gDPSetRenderMode(gSYTaskmanDLHeads[0]++, G_RM_AA_XLU_SURF, G_RM_AA_XLU_SURF2);

	lbCommonDrawSObjNoAttr(gobj);
}

// 0x80139098
void mnPlayersVSMakePuck(s32 player)
{
	GObj *gobj;
	s32 unused;

	intptr_t offsets[/* */] =
	{
		llMNPlayersCommon1PPuckSprite,
		llMNPlayersCommon2PPuckSprite,
		llMNPlayersCommon3PPuckSprite,
		llMNPlayersCommon4PPuckSprite
	};

	s32 dropped_priorities[/* */] = { 3, 2, 1, 0 };
	s32 held_priorities[/* */] = { 6, 4, 2, 0 };

	sMNPlayersVSSlots[player].puck = gobj = lbCommonMakeSpriteGObj
	(
		0,
		NULL,
		20,
		GOBJ_PRIORITY_DEFAULT,
		mnPlayersVSPuckProcDisplay,
		33,
		dropped_priorities[player],
		~0,
		lbRelocGetFileData
		(
			Sprite*,
			sMNPlayersVSFiles[0],
			offsets[player]
		),
		nGCProcessKindFunc,
		mnPlayersVSPuckProcUpdate,
		1
	);
	gobj->user_data.s = player;

	if (sMNPlayersVSSlots[player].pkind == nFTPlayerKindCom)
	{
		mnPlayersVSUpdatePuck(gobj, GMCOMMON_PLAYERS_MAX);
	}
	if ((sMNPlayersVSSlots[player].pkind == nFTPlayerKindMan) && (sMNPlayersVSSlots[player].held_player != -1))
	{
		gcMoveGObjDL(sMNPlayersVSSlots[player].puck, 32, held_priorities[player] + 1);
	}
	if (sMNPlayersVSSlots[player].fkind == nFTKindNull)
	{
		SObjGetStruct(gobj)->pos.x = 51.0F;
		SObjGetStruct(gobj)->pos.y = 161.0F;
	}
	else mnPlayersVSCenterPuckInPortrait(gobj, sMNPlayersVSSlots[player].fkind);

	SObjGetStruct(gobj)->sprite.attr &= ~SP_FASTCOPY;
	SObjGetStruct(gobj)->sprite.attr |= SP_TRANSPARENT;
#ifdef REGION_REMIX
	if (gmRemixTwelveCBIsActive() == FALSE)
	{
		mnRemixCssTokenScale(gobj);
	}
#endif
}

// 0x801392A8
f32 mnPlayersVSGetPuckDistance(s32 this_player, s32 other_player)
{
	return sqrtf
	(
		SQUARE(SObjGetStruct(sMNPlayersVSSlots[other_player].puck)->pos.x - SObjGetStruct(sMNPlayersVSSlots[this_player].puck)->pos.x) +
		SQUARE(SObjGetStruct(sMNPlayersVSSlots[other_player].puck)->pos.y - SObjGetStruct(sMNPlayersVSSlots[this_player].puck)->pos.y)
	);
}

// 0x80139320
void mnPlayersVSPuckAdjustOverlap(s32 this_player, s32 other_player, f32 unused)
{
	s32 unused2;

	if (SObjGetStruct(sMNPlayersVSSlots[this_player].puck)->pos.x == SObjGetStruct(sMNPlayersVSSlots[other_player].puck)->pos.x)
	{
		sMNPlayersVSSlots[this_player].puck_vel_x += syUtilsRandIntRange(2) - 1;
	}
	else
	{
		sMNPlayersVSSlots[this_player].puck_vel_x +=
		(
			-1.0F * (SObjGetStruct(sMNPlayersVSSlots[other_player].puck)->pos.x - SObjGetStruct(sMNPlayersVSSlots[this_player].puck)->pos.x)
		) / 10.0F;
	}
	if (SObjGetStruct(sMNPlayersVSSlots[this_player].puck)->pos.y == SObjGetStruct(sMNPlayersVSSlots[other_player].puck)->pos.y)
	{
		sMNPlayersVSSlots[this_player].puck_vel_y += syUtilsRandIntRange(2) - 1;
	}
	else
	{
		sMNPlayersVSSlots[this_player].puck_vel_y +=
		(
			-1.0F * (SObjGetStruct(sMNPlayersVSSlots[other_player].puck)->pos.y - SObjGetStruct(sMNPlayersVSSlots[this_player].puck)->pos.y)
		) / 10.0F;
	}
}

// 0x80139460
void mnPlayersVSPuckAdjustPortraitEdge(s32 player)
{
	s32 portrait = mnPlayersVSGetPortraitOfPlayer(player, sMNPlayersVSSlots[player].fkind);
#ifdef REGION_REMIX
	sb32 is_twelvecb = (gmRemixTwelveCBIsActive() != FALSE) ? TRUE : FALSE;
	f32 portrait_edge_x = is_twelvecb ? mnRemixTwelveCBLayoutCellX(portrait) : 0.0F;
	f32 portrait_edge_y = is_twelvecb ? mnRemixTwelveCBLayoutCellY(portrait) : 0.0F;
	f32 portrait_width = MNREMIX_TCB_CELL_SIZE;
	f32 portrait_height = MNREMIX_TCB_CELL_SIZE;
#else
	f32 portrait_edge_x = ((portrait >= 6) ? portrait - 6 : portrait) * 45 + 25;
	f32 portrait_edge_y = ((portrait >= 6) ? 1 : 0) * 43 + 36;
	f32 portrait_width = 45.0F;
	f32 portrait_height = 43.0F;
#endif
	f32 new_pos_x = SObjGetStruct(sMNPlayersVSSlots[player].puck)->pos.x + sMNPlayersVSSlots[player].puck_vel_x + 13.0F;
	f32 new_pos_y = SObjGetStruct(sMNPlayersVSSlots[player].puck)->pos.y + sMNPlayersVSSlots[player].puck_vel_y + 12.0F;

#ifdef REGION_REMIX
	if (is_twelvecb == FALSE)
	{
		mnRemixCssTokenEdgeBox(portrait, &portrait_edge_x, &portrait_edge_y, &portrait_width, &portrait_height);
	}
#endif
	if (new_pos_x < (portrait_edge_x + 5.0F))
	{
		sMNPlayersVSSlots[player].puck_vel_x = ((portrait_edge_x + 5.0F) - new_pos_x) / 10.0F;
	}
	if (((portrait_edge_x + portrait_width) - 5.0F) < new_pos_x)
	{
		sMNPlayersVSSlots[player].puck_vel_x = ((new_pos_x - ((portrait_edge_x + portrait_width) - 5.0F)) * -1.0F) / 10.0F;
	}
	if (new_pos_y < (portrait_edge_y + 5.0F))
	{
		sMNPlayersVSSlots[player].puck_vel_y = ((portrait_edge_y + 5.0F) - new_pos_y) / 10.0F;
	}
	if (((portrait_edge_y + portrait_height) - 5.0F) < new_pos_y)
	{
		sMNPlayersVSSlots[player].puck_vel_y = ((new_pos_y - ((portrait_edge_y + portrait_height) - 5.0F)) * -1.0F) / 10.0F;
	}
}

#ifdef REGION_REMIX
/** TRUE when two tokens sit on the same portrait, so a D-pad variant repels the fighter it varies (CharacterSelect.asm _fix_variant_overlap_detection). */
static sb32 mnPlayersVSCheckSamePortrait(s32 fkind, s32 other_fkind)
{
	if ((fkind == nFTKindNull) || (other_fkind == nFTKindNull))
	{
		return FALSE;
	}
	if (gmRemixTwelveCBIsActive() != FALSE)
	{
		return (fkind == other_fkind) ? TRUE : FALSE;
	}
	return (mnPlayersVSGetPortrait(fkind) == mnPlayersVSGetPortrait(other_fkind)) ? TRUE : FALSE;
}
#endif

// 0x8013961C
void mnPlayersVSPuckAdjustPlaced(s32 player)
{
	s32 i;
	f32 dists[GMCOMMON_PLAYERS_MAX];
	sb32 is_in_range;

	for (i = 0; i < ARRAY_COUNT(sMNPlayersVSSlots); i++)
	{
		if (player != i)
		{
			if (sMNPlayersVSSlots[player].is_selected != FALSE)
			{
				dists[i] = mnPlayersVSGetPuckDistance(player, i);
			}
		}
		else dists[i] = -1.0F;
	}
	sMNPlayersVSSlots[player].puck_vel_x = 0.0F;
	sMNPlayersVSSlots[player].puck_vel_y = 0.0F;

	for (i = 0; i < ARRAY_COUNT(sMNPlayersVSSlots); i++)
	{
#ifdef REGION_REMIX
		is_in_range = ((dists[i] >= 0.0F) && (dists[i] <= MNREMIX_CSS_TOKEN_OVERLAP_RADIUS)) ? TRUE : FALSE;
#else
		is_in_range = ((dists[i] >= 0.0F) && (dists[i] <= 15.0F)) ? TRUE : FALSE;
#endif

		if (is_in_range)
		{
			if
			(
#ifdef REGION_REMIX
				(mnPlayersVSCheckSamePortrait(sMNPlayersVSSlots[player].fkind, sMNPlayersVSSlots[i].fkind) != FALSE) &&
#else
				(sMNPlayersVSSlots[player].fkind == sMNPlayersVSSlots[i].fkind) &&
#endif
				(sMNPlayersVSSlots[player].fkind != nFTKindNull) &&
				(sMNPlayersVSSlots[i].is_selected == TRUE)
			)
			{
				mnPlayersVSPuckAdjustOverlap(player, i, (15.0F - dists[i]) / 15.0F);
			}
		}
	}
	mnPlayersVSPuckAdjustPortraitEdge(player);
}

// 0x801397CC
void mnPlayersVSPuckAdjustRecall(s32 player)
{
	f32 vel_y, vel_x;

	sMNPlayersVSSlots[player].recall_tics++;

	if (sMNPlayersVSSlots[player].recall_tics < 11)
	{
		vel_x = (sMNPlayersVSSlots[player].recall_end_x - sMNPlayersVSSlots[player].recall_start_x) / 10.0F;

		if (sMNPlayersVSSlots[player].recall_tics < 6)
		{
			vel_y = (sMNPlayersVSSlots[player].recall_mid_y - sMNPlayersVSSlots[player].recall_start_y) / 5.0F;
		}	
		else vel_y = (sMNPlayersVSSlots[player].recall_end_y - sMNPlayersVSSlots[player].recall_mid_y) / 5.0F;

		sMNPlayersVSSlots[player].puck_vel_x = vel_x;
		sMNPlayersVSSlots[player].puck_vel_y = vel_y;
	}
	else if (sMNPlayersVSSlots[player].recall_tics == 11)
	{
		mnPlayersVSSetCursorGrab(player, player);

		sMNPlayersVSSlots[player].puck_vel_x = 0.0F;
		sMNPlayersVSSlots[player].puck_vel_y = 0.0F;
	}
	if (sMNPlayersVSSlots[player].recall_tics == 30)
	{
		sMNPlayersVSSlots[player].is_recalling = FALSE;
	}
}


// 0x801398B8
void mnPlayersVSPuckAdjustProcUpdate(GObj *gobj)
{
	s32 i;

	for (i = 0; i < ARRAY_COUNT(sMNPlayersVSSlots); i++)
	{
		if (sMNPlayersVSSlots[i].is_recalling != FALSE)
		{
			mnPlayersVSPuckAdjustRecall(i);
		}
		if (sMNPlayersVSSlots[i].is_selected)
		{
			mnPlayersVSPuckAdjustPlaced(i);
		}
	}
}

// 0x8013992C
void mnPlayersVSMakePuckAdjust(void)
{
	gcAddGObjProcess(gcMakeGObjSPAfter(0, NULL, 26, GOBJ_PRIORITY_DEFAULT), mnPlayersVSPuckAdjustProcUpdate, nGCProcessKindFunc, 1);
}

// 0x80139970
void mnPlayersVSUpdatePuckGlowColor(GObj *gobj)
{
	if (sMNPlayersVSIsPuckGlowIncreasing == FALSE)
	{
		sMNPlayersVSPuckGlowColor += 0x09;

		if (sMNPlayersVSPuckGlowColor > 0xFF)
		{
			sMNPlayersVSPuckGlowColor = 0xFF;
			sMNPlayersVSIsPuckGlowIncreasing = TRUE;
		}
	}
	if (sMNPlayersVSIsPuckGlowIncreasing == TRUE)
	{
		sMNPlayersVSPuckGlowColor -= 0x09;

		if (sMNPlayersVSPuckGlowColor < 0x80)
		{
			sMNPlayersVSPuckGlowColor = 0x80;
			sMNPlayersVSIsPuckGlowIncreasing = FALSE;
		}
	}
}

// 0x801399E8
void mnPlayersVSMakePuckGlow(void)
{
	gcAddGObjProcess(gcMakeGObjSPAfter(0, NULL, 26, GOBJ_PRIORITY_DEFAULT), mnPlayersVSUpdatePuckGlowColor, nGCProcessKindFunc, 1);
}

// 0x80139A2C
void mnPlayersVSCostumeSyncProcUpdate(GObj *gobj)
{
	s32 i;

	if (sMNPlayersVSIsTeamBattle == TRUE)
	{
		for (i = 0; i < ARRAY_COUNT(sMNPlayersVSSlots); i++)
		{
			if (sMNPlayersVSSlots[i].fkind != nFTKindNull)
			{
#ifndef REGION_REMIX
				/* Costumes.asm disable_update (0x80139A84): Remix keeps the shade picked with the C buttons in team battle */
				sMNPlayersVSSlots[i].shade = mnPlayersVSGetShade(i);
#endif
				ftParamInitAllParts(sMNPlayersVSSlots[i].player, sMNPlayersVSSlots[i].costume, sMNPlayersVSSlots[i].shade);
			}
		}
	}
	else for (i = 0; i < ARRAY_COUNT(sMNPlayersVSSlots); i++)
	{
		if ((sMNPlayersVSSlots[i].fkind != nFTKindNull) && (mnPlayersVSGetFighterKindCount(sMNPlayersVSSlots[i].fkind) == FALSE))
		{
			s32 costume = mnPlayersVSGetCostumeCommonID(sMNPlayersVSSlots[i].fkind, 0);

			if ((costume != sMNPlayersVSSlots[i].costume) && (sMNPlayersVSSlots[i].is_fighter_selected == FALSE))
			{
				sMNPlayersVSSlots[i].shade = mnPlayersVSGetShade(i);
				ftParamInitAllParts(sMNPlayersVSSlots[i].player, costume, sMNPlayersVSSlots[i].shade);
				sMNPlayersVSSlots[i].costume = costume;
			}
		}
	}
}

// 0x80139B4C
void mnPlayersVSMakeCostumeSync(void)
{
	gcAddGObjProcess(gcMakeGObjSPAfter(0, NULL, 31, GOBJ_PRIORITY_DEFAULT), mnPlayersVSCostumeSyncProcUpdate, nGCProcessKindFunc, 1);
}

// 0x80139B90
void mnPlayersVSSpotlightProcUpdate(GObj *gobj)
{
	s32 player = gobj->user_data.s;
	f32 sizes[/* */] =
	{
		1.5F, 1.5F, 2.0F, 1.5F, 1.5F, 1.5F,
		1.5F, 1.5F, 1.5F, 1.5F, 1.5F, 1.5F
	};

	if ((sMNPlayersVSSlots[player].is_fighter_selected == FALSE) && (sMNPlayersVSSlots[player].fkind != nFTKindNull))
	{
		gobj->flags = (gobj->flags == GOBJ_FLAG_HIDDEN) ? GOBJ_FLAG_NONE : GOBJ_FLAG_HIDDEN;

#ifdef PORT
		/* Synth fkinds OOB the 12-wide sizes[] table; read the per-fighter
		 * registry scale instead (1.5 unless the mod registered one, the
		 * value every vanilla fighter except DK uses). */
		{
			s32 fk = sMNPlayersVSSlots[player].fkind;
			f32 sz = ((u32)fk < ARRAY_COUNT(sizes)) ? sizes[fk] : port_fighter_css_spotlight_scale(fk);
#ifdef REGION_REMIX
			sz = mnRemixCssGetSpotlightScale(fk);
#endif
			DObjGetStruct(gobj)->scale.vec.f.x = sz;
			DObjGetStruct(gobj)->scale.vec.f.y = sz;
			/* The ROM stores y twice (swc1 to DObj+0x44 at 0x80139C54 and 0x80139C70) and never z; Remix does not patch these stores */
			DObjGetStruct(gobj)->scale.vec.f.y = sz;
		}
#else
		DObjGetStruct(gobj)->scale.vec.f.x = sizes[sMNPlayersVSSlots[player].fkind];
		DObjGetStruct(gobj)->scale.vec.f.y = sizes[sMNPlayersVSSlots[player].fkind];
		DObjGetStruct(gobj)->scale.vec.f.y = sizes[sMNPlayersVSSlots[player].fkind];
#endif
	}
	else gobj->flags = GOBJ_FLAG_HIDDEN;
#if defined(PORT) && defined(REGION_REMIX)
	if (mnRemixPanelMenuIsOpen(player) != FALSE)
	{
		gobj->flags = GOBJ_FLAG_HIDDEN;
	}
#endif
}

// 0x80139C84
void mnPlayersVSMakeSpotlight(void)
{
	GObj *gobj;
	f32 y;
	s32 i, x;

	for (i = 0, x = -1250, y = -850.0F; i < 4; i++, x += 840)
	{
		gobj = gcMakeGObjSPAfter(0, NULL, 21, GOBJ_PRIORITY_DEFAULT);
		gcSetupCommonDObjs(gobj, lbRelocGetFileData(DObjDesc*, sMNPlayersVSFiles[6], llMNPlayersSpotlightDObjDesc), NULL);
		gcAddGObjDisplay(gobj, gcDrawDObjTreeDLLinksForGObj, 9, GOBJ_PRIORITY_DEFAULT, ~0);

		gobj->user_data.s = i;

		gcAddMObjAll(gobj, lbRelocGetFileData(MObjSub***, sMNPlayersVSFiles[6], llMNPlayersSpotlightMObjSub));
		gcAddGObjProcess(gobj, mnPlayersVSSpotlightProcUpdate, nGCProcessKindFunc, 1);
		gcPlayAnimAll(gobj);

		DObjGetStruct(gobj)->translate.vec.f.x = x;
#if defined(PORT) && defined(REGION_REMIX)
		/* TwelveCharBattle.asm: the spotlight of the second player sits where the fourth panel's would. */
		if ((i == 1) && (gmRemixTwelveCBIsActive() != FALSE))
		{
			DObjGetStruct(gobj)->translate.vec.f.x = mnPlayersVSGetPanelIndex(1) * 840 - 1250;
		}
#endif
		DObjGetStruct(gobj)->translate.vec.f.y = y;
		DObjGetStruct(gobj)->translate.vec.f.z = 0.0F;
#ifdef PORT
		/* Track the widened fighter world-x so each spotlight stays
		 * under its fighter (see mnPlayersVSMakeFighter). */
		{
			f32 scale = port_widescreen_clip_x_scale();
			if (scale > 0.0F && scale < 1.0F)
			{
				DObjGetStruct(gobj)->translate.vec.f.x /= scale;
			}
		}
#endif
	}
}

// 0x80139DD8 - Unused?
void func_ovl26_80139DD8(void)
{
	return;
}

// 0x80139DE0
void mnPlayersVSReadyProcUpdate(GObj *gobj)
{
#if defined(PORT) && defined(REGION_REMIX)
	mnRemixCssAfkUpdate(mnPlayersVSCheckReady(), sMNPlayersVSTotalTimeTics);
#endif
	if (mnPlayersVSCheckReady() != FALSE)
	{
		sMNPlayersVSReadyBlinkWait++;

		if (sMNPlayersVSReadyBlinkWait == 40)
		{
			sMNPlayersVSReadyBlinkWait = 0;
		}
		gobj->flags = (sMNPlayersVSReadyBlinkWait < 30) ? GOBJ_FLAG_NONE : GOBJ_FLAG_HIDDEN;
	}
	else
	{
		gobj->flags = GOBJ_FLAG_HIDDEN;
		sMNPlayersVSReadyBlinkWait = 0;
	}
}

// 0x80139E60
void mnPlayersVSMakeReady(void)
{
	GObj *gobj;
	SObj *sobj;

	gobj = gcMakeGObjSPAfter(0, NULL, 32, GOBJ_PRIORITY_DEFAULT);
	gcAddGObjDisplay(gobj, lbCommonDrawSObjAttr, 38, GOBJ_PRIORITY_DEFAULT, ~0);
	gcAddGObjProcess(gobj, mnPlayersVSReadyProcUpdate, nGCProcessKindFunc, 1);

	sobj = lbCommonMakeSObjForGObj(gobj, lbRelocGetFileData(Sprite*, sMNPlayersVSFiles[0], llMNPlayersCommonReadyBannerSprite));
	sobj->sprite.attr &= ~SP_FASTCOPY;
	sobj->sprite.attr |= SP_TRANSPARENT;
	sobj->envcolor.r = 0x00;
	sobj->envcolor.g = 0x00;
	sobj->envcolor.b = 0x00;
	sobj->sprite.red = 0xF4;
	sobj->sprite.green = 0x56;
	sobj->sprite.blue = 0x7F;
	sobj->cms = 0;
	sobj->cmt = 0;
	sobj->masks = 3;
	sobj->maskt = 0;
	sobj->lrs = 320;
	sobj->lrt = 17;
	sobj->pos.x = 0.0F;
	sobj->pos.y = 71.0F;

	sobj = lbCommonMakeSObjForGObj(gobj, lbRelocGetFileData(Sprite*, sMNPlayersVSFiles[0], llMNPlayersCommonReadyToFightTextSprite));
	sobj->sprite.attr &= ~SP_FASTCOPY;
	sobj->sprite.attr |= SP_TRANSPARENT;
	sobj->envcolor.r = 0xFF;
	sobj->envcolor.g = 0xCA;
	sobj->envcolor.b = 0x13;
	sobj->sprite.red = 0xFF;
	sobj->sprite.green = 0xFF;
	sobj->sprite.blue = 0x9D;
	sobj->pos.x = 50.0F;
	sobj->pos.y = 76.0F;

	gobj = gcMakeGObjSPAfter(0, NULL, 22, GOBJ_PRIORITY_DEFAULT);
	gcAddGObjDisplay(gobj, lbCommonDrawSObjAttr, 28, GOBJ_PRIORITY_DEFAULT, ~0);
	gcAddGObjProcess(gobj, mnPlayersVSReadyProcUpdate, nGCProcessKindFunc, 1);

#if defined(REGION_US)
	sobj = lbCommonMakeSObjForGObj(gobj, lbRelocGetFileData(Sprite*, sMNPlayersVSFiles[0], llMNPlayersCommonPressTextSprite));
#else
	sobj = lbCommonMakeSObjForGObj(gobj, lbRelocGetFileData(Sprite*, sMNPlayersVSFiles[0], llMNPlayersCommonPushTextSprite));
#endif
	sobj->sprite.attr &= ~SP_FASTCOPY;
	sobj->sprite.attr |= SP_TRANSPARENT;
	sobj->sprite.red = 0xD6;
	sobj->sprite.green = 0xDD;
	sobj->sprite.blue = 0xC6;
#if defined(REGION_US)
	sobj->pos.x = 133.0F;
#else
	sobj->pos.x = 120.0F;
#endif
	sobj->pos.y = 219.0F;
	
	sobj = lbCommonMakeSObjForGObj(gobj, lbRelocGetFileData(Sprite*, sMNPlayersVSFiles[0], llMNPlayersCommonStartTextSprite));
	sobj->sprite.attr &= ~SP_FASTCOPY;
	sobj->sprite.attr |= SP_TRANSPARENT;
	sobj->sprite.red = 0xFF;
	sobj->sprite.green = 0x56;
	sobj->sprite.blue = 0x92;
#if defined(REGION_US)
	sobj->pos.x = 162.0F;
#else
	sobj->pos.x = 143.0F;
#endif
	sobj->pos.y = 219.0F;

#if defined(REGION_JP)
	sobj = lbCommonMakeSObjForGObj(gobj, lbRelocGetFileData(Sprite*, sMNPlayersVSFiles[0], llMNPlayersCommonButtonTextSprite));
	sobj->sprite.attr &= ~SP_FASTCOPY;
	sobj->sprite.attr |= SP_TRANSPARENT;
	sobj->sprite.red = 0xD6;
	sobj->sprite.green = 0xDD;
	sobj->sprite.blue = 0xC6;
	sobj->pos.x = 171.0F;
	sobj->pos.y = 219.0F;
#endif
}

// 0x8013A0DC
void mnPlayersVSUpdateGate(s32 player)
{
	s32 held_player;

	if (sMNPlayersVSControllerOrders[player] != -1)
	{
		if (sMNPlayersVSSlots[player].cursor == NULL)
		{
			mnPlayersVSMakeCursor(player);

			if (sMNPlayersVSSlots[player].pkind != nFTPlayerKindCom)
			{
				sMNPlayersVSSlots[player].pkind = nFTPlayerKindMan;
				mnPlayersVSUpdatePlayerKind(player);
				mnPlayersVSUpdatePlayerKindSelect(sMNPlayersVSSlots[player].type_button, player, sMNPlayersVSSlots[player].pkind);
				mnPlayersVSUpdatePuckDisplay(sMNPlayersVSSlots[player].puck, player);
				mnPlayersVSUpdateCursorDisplay(sMNPlayersVSSlots[player].cursor, player);
				mnPlayersVSUpdateFighter(player);
				mnPlayersVSUpdateNameAndEmblem(player);
			}
		}
	}
	else if (sMNPlayersVSSlots[player].cursor != NULL)
	{
		if
		(
			(sMNPlayersVSSlots[player].held_player != -1) &&
			(
				(player != sMNPlayersVSSlots[player].held_player) ||
				(sMNPlayersVSSlots[player].pkind == nFTPlayerKindCom)
			)
			&&
			(mnPlayersVSSelectFighter(sMNPlayersVSSlots[player].cursor, player, sMNPlayersVSSlots[player].held_player, nMNPlayersSelectButtonA) == FALSE)
		)
		{
			held_player = sMNPlayersVSSlots[player].held_player;
			sMNPlayersVSSlots[held_player].fkind = mnPlayersVSRandFighterKind(sMNPlayersVSSlots[held_player].puck);
		}
		gcEjectGObj(sMNPlayersVSSlots[player].cursor);
		sMNPlayersVSSlots[player].cursor = NULL;

		if (sMNPlayersVSSlots[player].pkind != nFTPlayerKindCom)
		{
			sMNPlayersVSSlots[player].pkind = nFTPlayerKindNot;

			mnPlayersVSUpdatePlayerKind(player);
			mnPlayersVSUpdatePlayerKindSelect(sMNPlayersVSSlots[player].type_button, player, sMNPlayersVSSlots[player].pkind);
			mnPlayersVSUpdatePuckDisplay(sMNPlayersVSSlots[player].puck, player);
			mnPlayersVSUpdateCursorDisplay(sMNPlayersVSSlots[player].cursor, player);
			mnPlayersVSUpdateFighter(player);
			mnPlayersVSUpdateNameAndEmblem(player);
		}
	}
}

// 0x8013A2A4
void mnPlayersVSUpdateControllerOrders(void)
{
	s32 player, order;

	for (player = 0; player < ARRAY_COUNT(sMNPlayersVSControllerOrders); player++)
	{
		sMNPlayersVSControllerOrders[player] = -1;

		for (order = 0;
#ifdef PORT
		     order < (s32)ARRAY_COUNT(gSYControllerDeviceStatuses) &&
#endif
		     gSYControllerDeviceStatuses[order] != -1; order++) // Array can go out of bounds when 4 controllers are connected (no -1 terminator written); guarded under PORT.
		{
			if (player == gSYControllerDeviceStatuses[order])
			{
				sMNPlayersVSControllerOrders[player] = order;
			}
		}
	}
}

// 0x8013A30C
s32 mnPlayersVSGetReadyPlayerCount(void)
{
	s32 i;
	s32 selected = 0;

	for (i = 0; i < ARRAY_COUNT(sMNPlayersVSSlots); i++)
	{
		if ((sMNPlayersVSSlots[i].pkind != nFTPlayerKindNot) && (sMNPlayersVSSlots[i].is_fighter_selected == TRUE))
		{
			selected++;
		}
	}
	return selected;
}

// 0x8013A3AC
void mnPlayersVSSetPlayerNot(s32 player)
{
	sMNPlayersVSSlots[player].pkind = nFTPlayerKindNot;
	sMNPlayersVSSlots[player].fkind = nFTKindNull;
	sMNPlayersVSSlots[player].holder_player = GMCOMMON_PLAYERS_MAX;

	mnPlayersVSUpdatePlayerKindSelect(sMNPlayersVSSlots[player].type_button, player, nFTPlayerKindNot);
}

// 0x8013A40C
void mnPlayersVSSetIdlePlayerNotAll(void)
{
	s32 i;

	for (i = 0; i < ARRAY_COUNT(sMNPlayersVSSlots); i++)
	{
		if (sMNPlayersVSSlots[i].is_fighter_selected == FALSE)
		{
			mnPlayersVSSetPlayerNot(i);
		}
	}
}

// 0x8013A468 - Unused?
void func_ovl26_8013A468(void)
{
	return;
}

// 0x8013A470
sb32 mnPlayersVSCheckSingleTeam(void)
{
	s32 i;
	s32 team = -1;

	for (i = 0; i < ARRAY_COUNT(sMNPlayersVSSlots); i++)
	{
		if (sMNPlayersVSSlots[i].is_fighter_selected != FALSE)
		{
			if (team == -1)
			{
				team = sMNPlayersVSSlots[i].team;
			}
			else if (team != sMNPlayersVSSlots[i].team)
			{
				return FALSE;
			}
		}
	}
	return TRUE;
}

// 0x8013A534
sb32 mnPlayersVSCheckNoPuckOnPortraitAll(void)
{
	s32 i;

	for (i = 0; i < ARRAY_COUNT(sMNPlayersVSSlots); i++)
	{
		if ((sMNPlayersVSSlots[i].cursor != NULL) && (sMNPlayersVSSlots[i].cursor_status == nMNPlayersCursorStatusGrab))
		{
			return FALSE;
		}
	}
	return TRUE;
}

// 0x8013A5E4
sb32 mnPlayersVSCheckReady(void)
{
	sb32 unused;
	sb32 is_ready = TRUE;

#ifdef PORT
	{
		/* Classic Co-op context: one confirmed human is enough (a solo
		 * classic run); count only human slots so a stray CPU toggle can't
		 * satisfy the gate by itself. */
		extern int port_classic_coop_context(void);
		if (port_classic_coop_context())
		{
			s32 i;
			s32 humans_ready = 0;

			for (i = 0; i < ARRAY_COUNT(sMNPlayersVSSlots); i++)
			{
				if ((sMNPlayersVSSlots[i].pkind == nFTPlayerKindMan) && (sMNPlayersVSSlots[i].is_fighter_selected == TRUE))
				{
					humans_ready++;
				}
			}
			if (humans_ready < 1)
			{
				is_ready = FALSE;
			}
			if ((is_ready != FALSE) && (mnPlayersVSCheckNoPuckOnPortraitAll() == FALSE))
			{
				is_ready = FALSE;
			}
			return is_ready;
		}
	}
#endif
	if (mnPlayersVSGetReadyPlayerCount() < 2)
	{
		is_ready = FALSE;
	}
	if ((is_ready != FALSE) && (sMNPlayersVSIsTeamBattle == TRUE))
	{
		if (mnPlayersVSCheckSingleTeam() != FALSE)
		{
			is_ready = FALSE;
		}
	}
#if defined(PORT) && defined(REGION_REMIX)
	if (is_ready != FALSE)
	{
		s32 slot;

		for (slot = 0; slot < ARRAY_COUNT(sMNPlayersVSSlots); slot++)
		{
			if (gmRemixTwelveCBCheckSlot(slot, sMNPlayersVSSlots[slot].pkind, sMNPlayersVSSlots[slot].fkind) == FALSE)
			{
				is_ready = FALSE;
			}
		}
	}
	if ((is_ready != FALSE) && ((mnPlayersVSCheckModeTeams() == FALSE) || (mnPlayersVSCheckTagTeamQueues() == FALSE)))
	{
		is_ready = FALSE;
	}
#endif
	if (is_ready != FALSE)
	{
		if (mnPlayersVSCheckNoPuckOnPortraitAll() == FALSE)
		{
			is_ready = FALSE;
		}
	}
	return is_ready;
}

#if defined(PORT) && defined(REGION_REMIX)
/* random_char_flag_vs: the players whose RANDOM token was resolved when the CSS was left, so it comes back on the Random bookend. */
static sb32 sMNPlayersVSIsRandomResolved[GMCOMMON_PLAYERS_MAX];

/** Rolls the fighter a RANDOM token stands for (CharacterSelect.asm get_random_char_id_ with the recent randoms of the player). */
static s32 mnPlayersVSRollRandomFighterKind(s32 port)
{
	s32 fkind;

	do
	{
		fkind = mnRemixRandomPickFighterKind();
	}
	while ((fkind == nFTKindNull) || (mnPlayersVSCheckFighterLocked(fkind) != FALSE) || (mnRemixCssRandomKeepRoll(port, fkind) == FALSE));

	return fkind;
}

/**
 * Replaces the RANDOM fighter of a player in the battle state by a rolled one, with a random costume, or the team costume and a
 * shade that differs from earlier teammates with the same fighter (CharacterSelect.asm save_random_char_._vs).
 *
 * @param player Player whose entry of gSCManagerTransferBattleState is resolved; earlier players are already resolved.
 */
static void mnPlayersVSResolveRandomPlayer(s32 player)
{
	int fkinds[GMCOMMON_PLAYERS_MAX];
	int teams[GMCOMMON_PLAYERS_MAX];
	s32 i;

	if (gSCManagerTransferBattleState.players[player].fkind != REMIX_ID_RANDOM)
	{
		return;
	}
	gSCManagerTransferBattleState.players[player].fkind = mnPlayersVSRollRandomFighterKind(player);
	sMNPlayersVSIsRandomResolved[player] = TRUE;
	gmRemixTwelveCBSetCssRandom(player, TRUE);

	if (sMNPlayersVSIsTeamBattle == FALSE)
	{
		gSCManagerTransferBattleState.players[player].costume = mnRemixCostumeGetRandomLegal(gSCManagerTransferBattleState.players[player].fkind);
		return;
	}
	for (i = 0; i <= player; i++)
	{
		fkinds[i] = gSCManagerTransferBattleState.players[i].fkind;
		teams[i] = gSCManagerTransferBattleState.players[i].team;
	}
	gSCManagerTransferBattleState.players[player].costume = ftParamGetCostumeTeamID(fkinds[player], teams[player]);
	gSCManagerTransferBattleState.players[player].shade = mnRemixCssRandomTeamShade(player, fkinds, teams);
}

/** Puts a player back on the Random bookend when the CSS reloads after his RANDOM token was resolved (setup_ports_and_characters_). */
static void mnPlayersVSRestoreRandomPlayer(s32 player)
{
	if (sMNPlayersVSIsRandomResolved[player] == FALSE)
	{
		return;
	}
	sMNPlayersVSIsRandomResolved[player] = FALSE;

	if ((sMNPlayersVSSlots[player].pkind == nFTPlayerKindNot) || (sMNPlayersVSSlots[player].fkind == nFTKindNull))
	{
		return;
	}
	sMNPlayersVSSlots[player].fkind = REMIX_ID_RANDOM;
	sMNPlayersVSSlots[player].costume = 0;
}
#endif

// 0x8013A664
void mnPlayersVSSetSceneData(void)
{
	s32 i;
#ifdef REGION_REMIX
	mnRemixSonicClassicSaveVS();
#endif
#if defined(PORT) && defined(REGION_REMIX)
	sMNPlayersVSTimeValue = mnRemixGoalPickerSettle(sMNPlayersVSTimeValue, &sMNPlayersVSGameRule);
#endif

	gSCManagerTransferBattleState.time_limit = sMNPlayersVSTimeValue;
	gSCManagerTransferBattleState.stocks = sMNPlayersVSStockValue;
	gSCManagerTransferBattleState.is_team_battle = sMNPlayersVSIsTeamBattle;
	gSCManagerTransferBattleState.game_rules = sMNPlayersVSGameRule;

	for (i = 0; i < ARRAY_COUNT(gSCManagerTransferBattleState.players); i++)
	{
		if (sMNPlayersVSIsTeamBattle == FALSE)
		{
			gSCManagerTransferBattleState.players[i].player = i;
		}
		else
		{
			gSCManagerTransferBattleState.players[i].player = sMNPlayersVSSlots[i].team;
			gSCManagerTransferBattleState.players[i].team = sMNPlayersVSSlots[i].team;
		}
		gSCManagerTransferBattleState.players[i].fkind = sMNPlayersVSSlots[i].fkind;
		gSCManagerTransferBattleState.players[i].pkind = sMNPlayersVSSlots[i].pkind;
		gSCManagerTransferBattleState.players[i].costume = sMNPlayersVSSlots[i].costume;
		gSCManagerTransferBattleState.players[i].shade = sMNPlayersVSSlots[i].shade;
#if defined(PORT) && defined(REGION_REMIX)
		mnPlayersVSResolveRandomPlayer(i);
#endif

		if (gSCManagerTransferBattleState.players[i].pkind == nFTPlayerKindMan)
		{
			gSCManagerTransferBattleState.players[i].color =
			(gSCManagerTransferBattleState.is_team_battle == FALSE) ? i : MNPLAYERSVS_TEAM_PORT_COLOR(gSCManagerTransferBattleState.players[i].team);
		}
		else if (gSCManagerTransferBattleState.is_team_battle == FALSE)
		{
			gSCManagerTransferBattleState.players[i].color = GMCOMMON_PLAYERS_MAX;
		}
		else gSCManagerTransferBattleState.players[i].color = MNPLAYERSVS_TEAM_PORT_COLOR(gSCManagerTransferBattleState.players[i].team);

		gSCManagerTransferBattleState.players[i].tag = (gSCManagerTransferBattleState.players[i].pkind == nFTPlayerKindMan) ? i : GMCOMMON_PLAYERS_MAX;

#if defined(PORT) && defined(REGION_REMIX)
		gSCManagerTransferBattleState.players[i].is_single_stockicon = (gSCManagerTransferBattleState.game_rules == SCBATTLE_GAMERULE_TIME) ? TRUE : FALSE;
#else
		gSCManagerTransferBattleState.players[i].is_single_stockicon = (gSCManagerTransferBattleState.game_rules & SCBATTLE_GAMERULE_TIME) ? TRUE : FALSE;
#endif

		if (gSCManagerTransferBattleState.players[i].pkind == nFTPlayerKindCom)
		{
			gSCManagerTransferBattleState.players[i].level = sMNPlayersVSSlots[i].cpu_level;
		}
		else gSCManagerTransferBattleState.players[i].handicap = sMNPlayersVSSlots[i].handicap;
	}
	gSCManagerTransferBattleState.pl_count = gSCManagerTransferBattleState.cp_count = 0;

	for (i = 0; i < ARRAY_COUNT(gSCManagerTransferBattleState.players); i++)
	{
		switch (gSCManagerTransferBattleState.players[i].pkind)
		{
		case nFTPlayerKindMan:
			gSCManagerTransferBattleState.pl_count++;
			break;

		case nFTPlayerKindCom:
			gSCManagerTransferBattleState.cp_count++;
			break;
		}
	}
}

#ifdef PORT
/* Classic Co-op handoff: translate the VS CSS slots into what the 1P game
 * manager reads. The first confirmed human slot becomes P1; the first
 * available other slot (Human or CPU) becomes the co-op partner. */
void mnPlayersVSSetSceneDataClassicCoop(void)
{
	s32 p1_human = -1;
	s32 p2_partner = -1;
	s32 i;

	// 1. Find the primary human player (P1)
	for (i = 0; i < ARRAY_COUNT(sMNPlayersVSSlots); i++)
	{
		if ((p1_human == -1) && (sMNPlayersVSSlots[i].pkind == nFTPlayerKindMan) && (sMNPlayersVSSlots[i].is_fighter_selected != FALSE))
		{
			p1_human = i;
		}
	}

	// 2. Find the co-op partner (can be Man or Com)
	for (i = 0; i < ARRAY_COUNT(sMNPlayersVSSlots); i++)
	{
		if ((p2_partner == -1) && (i != p1_human) && (sMNPlayersVSSlots[i].pkind != nFTPlayerKindNot) && (sMNPlayersVSSlots[i].is_fighter_selected != FALSE))
		{
			p2_partner = i;
		}
	}

#ifdef REGION_REMIX
	for (i = 0; i < ARRAY_COUNT(sMNPlayersVSSlots); i++)
	{
		if (sMNPlayersVSSlots[i].fkind == REMIX_ID_RANDOM)
		{
			sMNPlayersVSSlots[i].fkind = mnPlayersVSRollRandomFighterKind(i);
			sMNPlayersVSSlots[i].costume = mnRemixCostumeGetRandomLegal(sMNPlayersVSSlots[i].fkind);
		}
	}
#endif
	/* CheckReady guarantees at least one confirmed human in classic
	 * context, so p1_human is always valid here. */
	gSCManagerSceneData.player = p1_human;
	gSCManagerSceneData.fkind = sMNPlayersVSSlots[p1_human].fkind;
	gSCManagerSceneData.costume = sMNPlayersVSSlots[p1_human].costume;
	gSCManagerSceneData.spgame_stage = 0;

	{
		const char *stage_env = getenv("SSB64_SPGAME_STAGE");
		if (stage_env != NULL)
		{
			gSCManagerSceneData.spgame_stage = (u8)atoi(stage_env);
		}
	}

	if (p2_partner != -1)
	{
		gSCManagerSceneData.coop_player2 = p2_partner;
		gSCManagerSceneData.coop_fkind2 = sMNPlayersVSSlots[p2_partner].fkind;
		gSCManagerSceneData.coop_costume2 = sMNPlayersVSSlots[p2_partner].costume;
		gSCManagerSceneData.coop_shade2 = sMNPlayersVSSlots[p2_partner].shade;

		// Pass the new CPU variables to the 1P Manager
		gSCManagerSceneData.coop_pkind2 = sMNPlayersVSSlots[p2_partner].pkind;
		gSCManagerSceneData.coop_level2 = sMNPlayersVSSlots[p2_partner].cpu_level;
	}
	else
	{
		gSCManagerSceneData.coop_player2 = SCCOMMON_COOP_NO_PLAYER2;
	}

	gSCManagerBackupData.spgame_difficulty = sMNPlayersVSClassicLevelValue;
	gSCManagerBackupData.spgame_stock_count = sMNPlayersVSStockValue;

	lbBackupWrite();
}
#endif /* PORT */

// 0x8013A8B8
void mnPlayersVSPauseSlotProcesses(void)
{
	s32 i;

	for (i = 0; i < ARRAY_COUNT(sMNPlayersVSSlots); i++)
	{
		if (sMNPlayersVSSlots[i].cursor != NULL)
		{
			gcPauseGObjProcess(sMNPlayersVSSlots[i].cursor->gobjproc_head);
		}
		if (sMNPlayersVSSlots[i].puck != NULL)
		{
			gcPauseGObjProcess(sMNPlayersVSSlots[i].puck->gobjproc_head);
		}
	}
}

#if defined(PORT) && defined(REGION_REMIX)
/** Tells the D-pad cursor of every port which token its cursor holds (css/DpadControl.asm _check_token_state_vs, every frame). */
static void mnPlayersVSRemixDpadCursorFrameUpdate(void)
{
	s32 player;

	for (player = 0; player < GMCOMMON_PLAYERS_MAX; player++)
	{
		ftRemixDpadMenuSetHeldToken(player, sMNPlayersVSSlots[player].held_player, sMNPlayersVSSlots[player].fkind);
	}
}

/**
 * 12-Character Battle: the J or E flag of the character each panel holds (TwelveCharBattle.asm update_variant_indicators_, 3779-3862,
 * drawn for the character id of the panel, selected or hovered). The D-pad variants and the bonus hint are not part of the mode, so
 * the panels are reported as selected, which hides them.
 */
static void mnPlayersVSRemixTwelveCBFlagFrameUpdate(void)
{
	MNRemixCssPanelState states[GMCOMMON_PLAYERS_MAX];
	s32 panel;
	s32 player;

	for (panel = 0; panel < GMCOMMON_PLAYERS_MAX; panel++)
	{
		states[panel].fkind = nFTKindNull;
		states[panel].is_selected = TRUE;
		states[panel].is_token_held = FALSE;
		states[panel].token = panel;
	}
	for (player = 0; player < 2; player++)
	{
		states[mnPlayersVSGetPanelIndex(player)].fkind = (sMNPlayersVSSlots[player].pkind == nFTPlayerKindNot) ? nFTKindNull : sMNPlayersVSSlots[player].fkind;
	}
	mnRemixCssIndicatorsUpdate(sMNPlayersVSFiles[11], states, GMCOMMON_PLAYERS_MAX);
}

/**
 * Brings the variant indicators (D-pad, variant images, flags) and the bonus scroll hint of the four panels up to date
 * (CharacterSelect.asm update_variant_indicators_ and draw_bonus_scroll_indicators_, which run every frame).
 */
static void mnPlayersVSRemixIndicatorsFrameUpdate(void)
{
	MNRemixCssPanelState states[GMCOMMON_PLAYERS_MAX];
	s32 player;

	mnPlayersVSRemixDpadCursorFrameUpdate();

	if (gmRemixTwelveCBIsActive() != FALSE)
	{
		mnPlayersVSRemixTwelveCBFlagFrameUpdate();
		return;
	}
	for (player = 0; player < GMCOMMON_PLAYERS_MAX; player++)
	{
		sb32 is_token_held = ((sMNPlayersVSSlots[player].holder_player != GMCOMMON_PLAYERS_MAX) && (sMNPlayersVSSlots[player].is_selected == FALSE)) ? TRUE : FALSE;
		s32 fkind = (sMNPlayersVSSlots[player].pkind == nFTPlayerKindNot) ? nFTKindNull : sMNPlayersVSSlots[player].fkind;

		if (mnRemixPanelMenuIsOpen(player) != FALSE)
		{
			/* set_panel_display_ hides the D-pad, the variant icons, the flag and the bonus scroll hint of an open menu */
			fkind = nFTKindNull;
			is_token_held = FALSE;
		}

		states[player].fkind = fkind;
		states[player].is_selected = sMNPlayersVSSlots[player].is_selected;
		states[player].is_token_held = is_token_held;
		states[player].token = player;

		mnRemixCssBonusUpdateHint(player, ((is_token_held != FALSE) && (fkind != nFTKindNull) &&
		                                   (mnPlayersVSRemixGetPortrait(fkind) == MNREMIX_CSS_BONUS_BOOKEND_SLOT)) ? TRUE : FALSE, sMNPlayersVSFiles[0]);
	}
	mnRemixCssIndicatorsUpdate(sMNPlayersVSFiles[11], states, GMCOMMON_PLAYERS_MAX);
}
#endif

#if defined(PORT) && defined(REGION_REMIX)
/**
 * Tells the panel menu where the four panels are and which objects it hides while a menu is open (CharacterSelectDebugMenu.asm
 * update_debug_menu_ and set_panel_display_), and brings the extra costume of the panel fighters up to date.
 */
static void mnPlayersVSRemixPanelMenuFrameUpdate(void)
{
	s32 player;

	for (player = 0; player < GMCOMMON_PLAYERS_MAX; player++)
	{
		MNRemixPanelMenuPanelInfo info;
		GObj *targets[8];
		SObj *card_sobj;
		sb32 is_listed = ((sMNPlayersVSSlots[player].panel != NULL) && (sMNPlayersVSSlots[player].puck != NULL) &&
		                  ((gmRemixTwelveCBIsActive() == FALSE) || (player < 2))) ? TRUE : FALSE;

		memset(&info, 0, sizeof(info));
		info.is_present = is_listed;
		info.is_enabled = ((is_listed != FALSE) && (sMNPlayersVSSlots[player].door_offset == 0)) ? TRUE : FALSE;
		info.is_cpu = (sMNPlayersVSSlots[player].pkind != nFTPlayerKindMan) ? TRUE : FALSE;
		info.port = player;

		if (is_listed != FALSE)
		{
			card_sobj = SObjGetStruct(sMNPlayersVSSlots[player].panel);
			info.x = card_sobj->pos.x;
			info.y = card_sobj->pos.y;
			info.width = card_sobj->sprite.width;
		}
		targets[0] = sMNPlayersVSSlots[player].type_button;
		targets[1] = sMNPlayersVSSlots[player].player;
		targets[2] = sMNPlayersVSSlots[player].name_emblem_gobj;
		targets[3] = sMNPlayersVSSlots[player].team_color_button;
		targets[4] = sMNPlayersVSSlots[player].type;
		targets[5] = sMNPlayersVSSlots[player].handicap_cpu_level;
		targets[6] = sMNPlayersVSSlots[player].handicap_cpu_level_value;
		targets[7] = sMNPlayersVSSlots[player].arrows;

		mnRemixPanelMenuSetPanel(player, &info);
		mnRemixPanelMenuSetHideTargets(player, targets, ARRAY_COUNT(targets));
		mnRemixCostumeApplyPartImage(sMNPlayersVSSlots[player].player);
	}
}
#endif

// 0x8013A920
#if defined(PORT) && defined(REGION_REMIX)
/**
 * Per-frame work of the 12-Character Battle CSS: tells the match which portraits the tokens sit on, and hides ports 3 and 4
 * (TwelveCharBattle.asm skips InitSlot(2) and InitSlot(3); the port keeps the two slots, which the rest of the screen reads,
 * but never shows their panel, doors, buttons, puck or cursor).
 */
static void mnPlayersVSTwelveCBFrameUpdate(void)
{
	s32 player;

	if (gmRemixTwelveCBIsActive() == FALSE)
	{
		return;
	}
	for (player = 0; player < 2; player++)
	{
		s32 slot = (sMNPlayersVSSlots[player].fkind == nFTKindNull) ? MNREMIX_TCB_NO_SLOT : mnPlayersVSTwelveCBGetPortrait(player, sMNPlayersVSSlots[player].fkind);
		sb32 is_valid = (slot != MNREMIX_TCB_NO_SLOT) && (mnPlayersVSTwelveCBSlotFkind(slot) == sMNPlayersVSSlots[player].fkind);

		gmRemixTwelveCBSetCssPortrait(player, is_valid ? slot : -1);
		mnPlayersVSUpdateTwelveCBStockIndicator(player);
	}
	mnRemixTwelveCBStockManualTick();
	for (player = 2; player < GMCOMMON_PLAYERS_MAX; player++)
	{
		GObj *hidden[] =
		{
			sMNPlayersVSSlots[player].panel, sMNPlayersVSSlots[player].panel_doors, sMNPlayersVSSlots[player].type_button,
			sMNPlayersVSSlots[player].name_emblem_gobj, sMNPlayersVSSlots[player].puck, sMNPlayersVSSlots[player].cursor,
			sMNPlayersVSSlots[player].type
		};
		s32 i;

		for (i = 0; i < ARRAY_COUNT(hidden); i++)
		{
			if (hidden[i] != NULL)
			{
				hidden[i]->flags = GOBJ_FLAG_HIDDEN;
			}
		}
	}
}
#endif

void mnPlayersVSFuncRun(GObj *gobj)
{
	s32 gkinds_num;
	s32 i;
	s32 gkind;
	s32 *gkinds;
#if defined(PORT) && defined(REGION_REMIX)
	mnPlayersVSTwelveCBFrameUpdate();
	mnPlayersVSStockModeFrameUpdate();
	mnPlayersVSRemixIndicatorsFrameUpdate();
	mnPlayersVSRemixPanelMenuFrameUpdate();
#endif

	// lock game rules UI when competitive ruleset is enabled
	{
		extern int port_get_comp_ruleset(void);
		if (port_get_comp_ruleset())
		{
			if ((sMNPlayersVSGameRule != 2) || (sMNPlayersVSStockValue != 3))
			{
				// Lock the memory values
				sMNPlayersVSGameRule = 2;
				sMNPlayersVSStockValue = 3;

				// Safely eject the old graphic and immediately redraw "STOCK 4"
				mnPlayersVSMakeStockSelect(sMNPlayersVSStockValue);
			}
		}
	}

	// lock CPU level UI to 9 when enabled
	{
		extern int port_enhancement_cpu_level_9(void);
		// Now listens to the standalone toggle instead of the Ruleset!
		if (port_enhancement_cpu_level_9())
		{
			int j;
			for (j = 0; j < GMCOMMON_PLAYERS_MAX; j++)
			{
				if ((sMNPlayersVSSlots[j].pkind == 1) && (sMNPlayersVSSlots[j].cpu_level != 9))
				{
					sMNPlayersVSSlots[j].cpu_level = 9;
					mnPlayersVSMakeHandicapLevelValue(j);
				}
			}
		}
	}

	sMNPlayersVSTotalTimeTics++;
#if defined(PORT) && defined(REGION_REMIX)
	gmRemixTwelveCBHudDrawCSS();
	mnRemixCssModeAnnounceWins(sMNPlayersVSTotalTimeTics);
#endif

	mnPlayersVSUpdateControllerOrders();

	if (mnRemixTimeoutsCSSReturns(sMNPlayersVSTotalTimeTics, sMNPlayersVSReturnTic))
	{
		gSCManagerSceneData.scene_prev = gSCManagerSceneData.scene_curr;
		gSCManagerSceneData.scene_curr = nSCKindTitle;

#ifdef PORT
		{
			/* Classic Co-op context ends when the CSS idles back to the
			 * title screen. */
			extern void port_classic_coop_set_context(int);
			port_classic_coop_set_context(0);
		}
#endif
		mnPlayersVSSetSceneData();
#if defined(PORT) && defined(REGION_REMIX)
		gmRemixModeLeaveCSS();
#endif
		syTaskmanSetLoadScene();

		return;
	}
	if (scSubsysControllerCheckNoInputAll() == FALSE)
	{
		sMNPlayersVSReturnTic = sMNPlayersVSTotalTimeTics + I_MIN_TO_TICS(5);
	}
	if (sMNPlayersVSIsStart != FALSE)
	{
		sMNPlayersVSStartProceedWait--;

		if (sMNPlayersVSStartProceedWait == 0)
		{
			gSCManagerSceneData.scene_prev = gSCManagerSceneData.scene_curr;

#ifdef PORT
			{
				/* Classic Co-op context: hand off straight to the 1P game —
				 * no stage select, no VS battle staging. */
				extern int port_classic_coop_context(void);
				extern void port_classic_coop_set_context(int);
				if (port_classic_coop_context())
				{
					gSCManagerSceneData.scene_curr = nSCKind1PGame;

					mnPlayersVSSetSceneDataClassicCoop();
					port_classic_coop_set_context(0);
					syTaskmanSetLoadScene();
					return;
				}
			}
#endif
			if (gSCManagerTransferBattleState.is_stage_select != FALSE)
			{
				gSCManagerSceneData.scene_curr = nSCKindMaps;
			}
			else
			{
				gSCManagerSceneData.scene_curr = nSCKindVSBattle;
#if defined(PORT) && defined(REGION_REMIX)
				gkind = mnRemixStageRandomPickStageSelectOff();
				if (gkind < 0)
#endif
				{
					// Port-introduced playable stages (Final Destination, Metal Cavern,
					// Battlefield) participate in the VS random pool from the start —
					// no unlock gating on them today.
					s32 starter_gkinds[/* */] =
					{
						nGRKindCastle, nGRKindSector, nGRKindJungle, nGRKindZebes, nGRKindHyrule,
						nGRKindYoster, nGRKindPupupu, nGRKindYamabuki,
						nGRKindLast, nGRKindMetal, nGRKindZako
					};
					s32 unlocked_gkinds[/* */] =
					{
						nGRKindCastle, nGRKindSector, nGRKindJungle, nGRKindZebes, nGRKindHyrule,
						nGRKindYoster, nGRKindPupupu, nGRKindYamabuki, nGRKindInishie,
						nGRKindLast, nGRKindMetal, nGRKindZako
					};

					if (gSCManagerBackupData.unlock_mask & LBBACKUP_UNLOCK_MASK_INISHIE)
					{
						gkinds = unlocked_gkinds;
						gkinds_num = ARRAY_COUNT(unlocked_gkinds);
					}
					else
					{
						gkinds = starter_gkinds;
						gkinds_num = ARRAY_COUNT(starter_gkinds);
					}

					do
					{
						gkind = gkinds[syUtilsRandTimeUCharRange(gkinds_num)];
					}
					while (gkind == gSCManagerSceneData.gkind);
				}

				gSCManagerSceneData.gkind = gkind;
			}
			mnPlayersVSSetSceneData();
#if defined(PORT) && defined(REGION_REMIX)
			gmRemixModeStartMatch();
#endif
			syTaskmanSetLoadScene();
		}
	}
	else
	{
#if defined(PORT) && defined(REGION_REMIX)
		if ((mnRemixCssAfkTapStart() != FALSE) && (sMNPlayersVSTotalTimeTics > I_SEC_TO_TICS(1)))
#else
		if ((scSubsysControllerGetPlayerTapButtons(START_BUTTON) != FALSE) && (sMNPlayersVSTotalTimeTics > I_SEC_TO_TICS(1)))
#endif
		{
			if (mnPlayersVSCheckReady() != FALSE)
			{
				func_800269C0_275C0(nSYAudioVoicePublicCheer);
				mnPlayersVSSetIdlePlayerNotAll();

				sMNPlayersVSStartProceedWait = 30;
				sMNPlayersVSIsStart = TRUE;
				mnPlayersVSPauseSlotProcesses();
			}
#if defined(PORT) && defined(REGION_REMIX)
			else if (mnRemixCssAfkPlaysDeniedSound() != FALSE)
			{
				func_800269C0_275C0(nSYAudioFGMMenuDenied);
			}
#else
			else func_800269C0_275C0(nSYAudioFGMMenuDenied);
#endif
		}
		for (i = 0; i < ARRAY_COUNT(sMNPlayersVSSlots); i++)
		{
			mnPlayersVSUpdateGate(i);

			continue;
		}
	}
}

// 0x8013AAF8
s32 mnPlayersVSGetNextTimeValue(s32 current_value)
{
	s32 i;
	s32 timer_values[/* */] = { 2, 3, 5, 10, 15, 30, 60, SCBATTLE_TIMELIMIT_INFINITE };

#if defined(PORT) && defined(REGION_REMIX)
	/* VsRemixMenu.asm change_time_options: 1/2/3/5/8/10/12/15/20/30/60/99/infinite, or the goal values of the mode. */
	return mnRemixGoalPickerNext(current_value);
#else

	if (current_value == timer_values[ARRAY_COUNT(timer_values) - 1])
	{
		return timer_values[0];
	}
	else for (i = 0; i < ARRAY_COUNT(timer_values); i++)
	{
		if (current_value < timer_values[i])
		{
			return timer_values[i];
		}
	}
	return timer_values[ARRAY_COUNT(timer_values) - 1];
#endif
}

// 0x8013ABDC
s32 mnPlayersVSGetPrevTimeValue(s32 current_value)
{
	s32 i;
	s32 timer_values[/* */] = { 2, 3, 5, 10, 15, 30, 60, SCBATTLE_TIMELIMIT_INFINITE };

#if defined(PORT) && defined(REGION_REMIX)
	/* VsRemixMenu.asm change_time_options: 1/2/3/5/8/10/12/15/20/30/60/99/infinite, or the goal values of the mode. */
	return mnRemixGoalPickerPrev(current_value);
#else

	if (current_value == timer_values[0])
	{
		return timer_values[ARRAY_COUNT(timer_values) - 1];
	}
	else for (i = ARRAY_COUNT(timer_values) - 1; i >= 0; i--)
	{
		if (current_value > timer_values[i])
		{
			return timer_values[i];
		}
	}
	return timer_values[ARRAY_COUNT(timer_values) - 1];
#endif
}

#if defined(PORT) && defined(REGION_REMIX)
/** get_valid_portrait_for_char_and_port_: first portrait of the port's half that holds the fighter and still has stocks, -1 when none. */
static s32 mnPlayersVSTwelveCBFindValidPortrait(s32 port, s32 fkind)
{
	const GMRemixTwelveCBState *state = gmRemixTwelveCBGetState();
	s32 slot;

	for (slot = 0; slot < MNREMIX_TCB_SLOTS; slot++)
	{
		if ((mnRemixTwelveCBLayoutOwner(slot) == port) && (mnPlayersVSTwelveCBSlotFkind(slot) == fkind) &&
		    (gmRemixTwelveCBGetPortraitStocks(state, slot) > 0))
		{
			return slot;
		}
	}
	return -1;
}

/** is_character_valid_for_port_: whether any portrait of the character set of the port holds the fighter. */
static s32 mnPlayersVSTwelveCBIsFighterInSet(s32 port, s32 fkind)
{
	s32 set = gmRemixTwelveCBGetCssSet(port);
	s32 slot;

	for (slot = 0; slot < MNREMIX_TCB_SLOTS; slot++)
	{
		if (mnRemixTwelveCBLayoutFkind(set, slot) == fkind)
		{
			return 1;
		}
	}
	return 0;
}

/**
 * setup_ports_and_characters_ for a port of the 12-Character Battle: after a game the winner comes back on the character he won with,
 * a defeated human on a character that still has stocks (or on no character), and a character the set does not hold clears the slot.
 * A resolved Random does not come back in this mode. Call it before the slot is built from the kind and fighter.
 */
static void mnPlayersVSTwelveCBSetupPort(s32 player)
{
	static const GMRemixTwelveCBPortOps ops = { mnPlayersVSTwelveCBFindValidPortrait, mnPlayersVSTwelveCBIsFighterInSet };
	const GMRemixTwelveCBState *state = gmRemixTwelveCBGetState();
	GMRemixTwelveCBPortSetup setup;
	s32 fkind = sMNPlayersVSSlots[player].fkind;

	if (player >= ARRAY_COUNT(sMNPlayersVSTwelveCBStartPortrait))
	{
		return;
	}
	sMNPlayersVSTwelveCBStartPortrait[player] = MNREMIX_TCB_NO_SLOT;
	gmRemixTwelveCBSetCssRandom(player, FALSE);

	if (state == NULL)
	{
		return;
	}
	if (sMNPlayersVSIsRandomResolved[player] != FALSE)
	{
		sMNPlayersVSIsRandomResolved[player] = FALSE;
		fkind = REMIX_ID_RANDOM;
	}
	gmRemixTwelveCBSetupPort(state, player, sMNPlayersVSSlots[player].pkind, fkind, MNREMIX_TCB_NO_SLOT, nFTKindNull, &ops, &setup);

	sMNPlayersVSSlots[player].pkind = setup.pkind;
	sMNPlayersVSSlots[player].fkind = setup.fkind;
	sMNPlayersVSTwelveCBStartPortrait[player] = setup.portrait;
}

/** setup_ports_and_characters_, costume part: a costume the fighter does not have goes back to the first one. */
static void mnPlayersVSTwelveCBFixCostume(s32 player)
{
	s32 fkind = sMNPlayersVSSlots[player].fkind;

	if ((gmRemixTwelveCBIsActive() == FALSE) || (fkind == nFTKindNull))
	{
		return;
	}
	if (sMNPlayersVSSlots[player].costume > ftRemixPartImageGetMaxCostumeID(fkind))
	{
		sMNPlayersVSSlots[player].costume = 0;
	}
}
#endif

// 0x8013AC7C
void mnPlayersVSInitPlayer(s32 player)
{
	sMNPlayersVSSlots[player].team_color_button = NULL;
	sMNPlayersVSSlots[player].handicap_cpu_level = NULL;
	sMNPlayersVSSlots[player].arrows = NULL;
	sMNPlayersVSSlots[player].handicap_cpu_level_value = NULL;
	sMNPlayersVSSlots[player].flash = NULL;
	sMNPlayersVSSlots[player].p_sfx = NULL;
	sMNPlayersVSSlots[player].sfx_id = 0;
	sMNPlayersVSSlots[player].player = NULL;
#ifdef PORT
	/* Issue #103: the original decomp clears `player` and the secondary GObj
	 * pointers above but leaves the seven primary GObj fields below pointing
	 * at the previous CSS scene's GObjs. On N64 the old GObj pool is reset
	 * before re-entry so those addresses are harmless; on the port the pool
	 * lives in the prior scene's arena which taskman.c now frees, so any
	 * stale pointer here is a freed-arena deref next time something reads it.
	 * Clear them on every slot init. */
	sMNPlayersVSSlots[player].cursor = NULL;
	sMNPlayersVSSlots[player].puck = NULL;
	sMNPlayersVSSlots[player].type_button = NULL;
	sMNPlayersVSSlots[player].name_emblem_gobj = NULL;
	sMNPlayersVSSlots[player].panel_doors = NULL;
	sMNPlayersVSSlots[player].panel = NULL;
	sMNPlayersVSSlots[player].type = NULL;
	sMNPlayersVSSlots[player].figatree_heap = NULL;
#endif
	sMNPlayersVSSlots[player].fkind = gSCManagerTransferBattleState.players[player].fkind;

	if ((gSCManagerTransferBattleState.players[player].pkind == nFTPlayerKindMan) && (sMNPlayersVSControllerOrders[player] == -1))
	{
		sMNPlayersVSSlots[player].pkind = nFTPlayerKindNot;
		sMNPlayersVSSlots[player].fkind = nFTKindNull;
	}
	else sMNPlayersVSSlots[player].pkind = gSCManagerTransferBattleState.players[player].pkind;
#if defined(PORT) && defined(REGION_REMIX)
	mnPlayersVSTwelveCBSetupPort(player);
#endif

	sMNPlayersVSSlots[player].cpu_level = gSCManagerTransferBattleState.players[player].level;
	sMNPlayersVSSlots[player].handicap = gSCManagerTransferBattleState.players[player].handicap;
	sMNPlayersVSSlots[player].team = gSCManagerTransferBattleState.players[player].team;

	if ((sMNPlayersVSSlots[player].pkind == nFTPlayerKindMan) && (sMNPlayersVSSlots[player].fkind == nFTKindNull))
	{
		sMNPlayersVSSlots[player].holder_player = player;
		sMNPlayersVSSlots[player].held_player = player;
	}
	else
	{
		sMNPlayersVSSlots[player].holder_player = GMCOMMON_PLAYERS_MAX;
		sMNPlayersVSSlots[player].held_player = -1;
	}
	if (sMNPlayersVSSlots[player].fkind == nFTKindNull)
	{
		sMNPlayersVSSlots[player].is_fighter_selected = FALSE;
		sMNPlayersVSSlots[player].is_selected = FALSE;
		sMNPlayersVSSlots[player].is_recalling = FALSE;
		sMNPlayersVSSlots[player].is_status_selected = FALSE;
	}
	else
	{
		sMNPlayersVSSlots[player].is_fighter_selected = TRUE;
		sMNPlayersVSSlots[player].is_selected = TRUE;
		sMNPlayersVSSlots[player].is_recalling = FALSE;
		sMNPlayersVSSlots[player].is_status_selected = FALSE;
	}
	sMNPlayersVSSlots[player].costume = gSCManagerTransferBattleState.players[player].costume;
	sMNPlayersVSSlots[player].shade = gSCManagerTransferBattleState.players[player].shade;
#if defined(PORT) && defined(REGION_REMIX)
	mnPlayersVSTwelveCBFixCostume(player);
#endif

	if ((sMNPlayersVSControllerOrders[player] != -1) && (sMNPlayersVSSlots[player].pkind == nFTPlayerKindNot))
	{
		sMNPlayersVSSlots[player].holder_player = player;
	}
#if defined(PORT) && defined(REGION_REMIX)
	mnPlayersVSRestoreRandomPlayer(player);
#endif
}

// 0x8013ADE0
void mnPlayersVSResetPlayer(s32 player)
{
	u8 default_teams[/* */] = { nSCBattleTeamIDRed, nSCBattleTeamIDRed, nSCBattleTeamIDBlue, nSCBattleTeamIDBlue };

	sMNPlayersVSSlots[player].team_color_button = NULL;
	sMNPlayersVSSlots[player].handicap_cpu_level = NULL;
	sMNPlayersVSSlots[player].arrows = NULL;
	sMNPlayersVSSlots[player].handicap_cpu_level_value = NULL;
	sMNPlayersVSSlots[player].flash = NULL;
	sMNPlayersVSSlots[player].player = NULL;
	sMNPlayersVSSlots[player].p_sfx = NULL;
	sMNPlayersVSSlots[player].sfx_id = 0;
	sMNPlayersVSSlots[player].is_selected = FALSE;
	sMNPlayersVSSlots[player].cpu_level = gSCManagerTransferBattleState.players[player].level;
	sMNPlayersVSSlots[player].handicap = gSCManagerTransferBattleState.players[player].handicap;
	sMNPlayersVSSlots[player].fkind = nFTKindNull;
	sMNPlayersVSSlots[player].is_recalling = FALSE;
	sMNPlayersVSSlots[player].team = default_teams[player];

	if (sMNPlayersVSControllerOrders[player] == -1)
	{
		sMNPlayersVSSlots[player].pkind = nFTPlayerKindNot;
		sMNPlayersVSSlots[player].holder_player = GMCOMMON_PLAYERS_MAX;
		sMNPlayersVSSlots[player].held_player = -1;
	}
	else
	{
		sMNPlayersVSSlots[player].pkind = nFTPlayerKindMan;
		sMNPlayersVSSlots[player].holder_player = player;
		sMNPlayersVSSlots[player].held_player = player;
	}
}

// 0x8013AEC8
void mnPlayersVSInitVars(void)
{
	s32 i;

#if defined(PORT) && defined(REGION_REMIX)
	gmRemixModeBeforeCSS();
#endif

	sMNPlayersVSTotalTimeTics = 0;
	sMNPlayersVSReturnTic = sMNPlayersVSTotalTimeTics + I_MIN_TO_TICS(5);
	sMNPlayersVSTimeValue = gSCManagerTransferBattleState.time_limit;
	sMNPlayersVSStockValue = gSCManagerTransferBattleState.stocks;
#if defined(PORT) && defined(REGION_REMIX)
	/* Smoke test shortcut: SSB64_CSS_STOCKS=<n> opens the CSS with n stocks (the value shown is n + 1). */
	if (remix_debug_env_int("SSB64_CSS_STOCKS", -1) >= 0)
	{
		sMNPlayersVSStockValue = remix_debug_env_int("SSB64_CSS_STOCKS", -1);
	}
#endif
	sMNPlayersVSIsStart = FALSE;
	sMNPlayersVSIsTeamBattle = gSCManagerTransferBattleState.is_team_battle;
	sMNPlayersVSGameRule = gSCManagerTransferBattleState.game_rules;
#if defined(PORT) && defined(REGION_REMIX)
	mnRemixGoalPickerReset(sMNPlayersVSTimeValue);
#endif

	// initial boot sync for competitive ruleset
	{
		extern int port_get_comp_ruleset(void);
		if (port_get_comp_ruleset())
		{
			sMNPlayersVSGameRule = 2;   // 2 = SCBATTLE_GAMERULE_STOCK
			sMNPlayersVSStockValue = 3; // 3 = 4 Stocks (UI adds +1 internally)
		}
	}

#ifdef PORT
	{
		/* Classic Co-op context: classic runs are always stock-rule and
		 * never team battle. Seed the stock/difficulty selectors from the
		 * 1P save settings, exactly like mnPlayers1PGameInitVars does (both
		 * values are 0-based; the stock UI adds +1 for display). */
		extern int port_classic_coop_context(void);
		if (port_classic_coop_context())
		{
			sMNPlayersVSGameRule = SCBATTLE_GAMERULE_STOCK;
			sMNPlayersVSIsTeamBattle = FALSE;
			sMNPlayersVSStockValue = gSCManagerBackupData.spgame_stock_count;
			sMNPlayersVSClassicLevelValue = gSCManagerBackupData.spgame_difficulty;
			sMNPlayersVSClassicLevelGObj = NULL;
		}
	}
#endif

#ifdef REGION_REMIX
	gmRemixDefaultCPULevelSetup();
#endif

	sMNPlayersVSIsResetPlayers = gSCManagerTransferBattleState.is_reset_players;
	sMNPlayersVSGameRuleGObj = NULL;
	sMNPlayersVSGameModeGObj = NULL;

	for (i = 0; i < GMCOMMON_PLAYERS_MAX; i++)
	{
		if (sMNPlayersVSIsResetPlayers != FALSE)
		{
#if defined(PORT) && defined(REGION_REMIX)
			gmRemixStockModeResetLast();
#endif
			mnPlayersVSResetPlayer(i);
			gSCManagerTransferBattleState.is_reset_players = FALSE;
		}
		else mnPlayersVSInitPlayer(i);

		sMNPlayersVSSlots[i].recall_end_tic = 0;
	}
#ifdef PORT
	{
		/* Classic Co-op context: a classic run has at most two players —
		 * lock slots 3 and 4 closed (their kind button is also disabled in
		 * mnPlayersVSUpdatePlayerKind). */
		extern int port_classic_coop_context(void);
		sb32 is_closed = port_classic_coop_context() != 0;
#ifdef REGION_REMIX
		/* 12-Character Battle only has ports 1 and 2 (TwelveCharBattle.asm sets 3P/4P to N/A, no character). */
		if (gmRemixTwelveCBIsActive() != FALSE)
		{
			is_closed = TRUE;
		}
#endif
		if (is_closed)
		{
			for (i = 2; i < GMCOMMON_PLAYERS_MAX; i++)
			{
				sMNPlayersVSSlots[i].pkind = nFTPlayerKindNot;
				sMNPlayersVSSlots[i].fkind = nFTKindNull;
				sMNPlayersVSSlots[i].is_fighter_selected = FALSE;
				sMNPlayersVSSlots[i].is_selected = FALSE;
				sMNPlayersVSSlots[i].holder_player = GMCOMMON_PLAYERS_MAX;
				sMNPlayersVSSlots[i].held_player = -1;
			}
		}
	}
#endif
	sMNPlayersVSFighterMask = gSCManagerBackupData.fighter_mask;
#ifdef REGION_REMIX
	mnRemixSonicClassicLoadVS();
#endif
}

// 0x8013AFC0
void mnPlayersVSInitSlot(s32 player)
{
	s32 unused;

	if (sMNPlayersVSControllerOrders[player] != -1)
	{
		mnPlayersVSMakeCursor(player);
	}
	else sMNPlayersVSSlots[player].cursor = NULL;

	mnPlayersVSMakePuck(player);
	mnPlayersVSMakeGate(player);

	if (sMNPlayersVSSlots[player].is_selected)
	{
		if (sMNPlayersVSSlots[player].fkind != nFTKindNull)
		{
			mnPlayersVSMakeFighter(sMNPlayersVSSlots[player].player, player, sMNPlayersVSSlots[player].fkind, sMNPlayersVSSlots[player].costume);
		}
	}
}

// 0x8013B090
void mnPlayersVSInitSlotAll(void)
{
	mnPlayersVSInitSlot(0);
	mnPlayersVSInitSlot(1);
	mnPlayersVSInitSlot(2);
	mnPlayersVSInitSlot(3);
}

// 0x8013B0C8
void mnPlayersVSFuncStart(void)
{
	s32 unused1[2];
	LBRelocSetup rl_setup;
	s32 unused2;
	s32 i, j;

#if defined(PORT) && defined(REGION_REMIX)
	/* CharacterSelect.asm setup_ _begin: every character select puts back the Special Model Display Training started with */
	sc1PTrainingRemixRestoreModelDisplay();
#endif
	rl_setup.table_addr = (uintptr_t)&lLBRelocTableAddr;
	rl_setup.table_files_num = (u32)llRelocFileCount;
	rl_setup.file_heap = NULL;
	rl_setup.file_heap_size = 0;
	rl_setup.status_buffer = sMNPlayersVSStatusBuffer;
	rl_setup.status_buffer_size = ARRAY_COUNT(sMNPlayersVSStatusBuffer);
	rl_setup.force_status_buffer = sMNPlayersVSForceStatusBuffer;
	rl_setup.force_status_buffer_size = ARRAY_COUNT(sMNPlayersVSForceStatusBuffer);

	lbRelocInitSetup(&rl_setup);
	lbRelocLoadFilesListed(dMNPlayersVSFileIDs, sMNPlayersVSFiles);

	gcMakeGObjSPAfter(nGCCommonKindPlayerSelect, mnPlayersVSFuncRun, 15, GOBJ_PRIORITY_DEFAULT);

	gcMakeDefaultCameraGObj(16, GOBJ_PRIORITY_DEFAULT, 100, COBJ_FLAG_ZBUFFER, GPACK_RGBA8888(0x00, 0x00, 0x00, 0x00));

	efParticleInitAll();
	efManagerInitEffects();
	mnPlayersVSUpdateControllerOrders();
	mnPlayersVSInitVars();
#if defined(PORT) && defined(REGION_REMIX)
	if (gGMRemixStaminaRule != FALSE)
	{
		mnRemixVSStaminaRestrictDamage();
	}
#endif
	ftManagerAllocFighter(FTDATA_FLAG_SUBMOTION, 4);

	for (i = nFTKindPlayableStart; i <= nFTKindPlayableEnd; i++)
	{
		ftManagerSetupFilesAllKind(i);
	}
	for (i = 0; i < ARRAY_COUNT(sMNPlayersVSSlots); i++)
	{
		sMNPlayersVSSlots[i].figatree_heap = syTaskmanMalloc(gFTManagerFigatreeHeapSize, 0x10);
	}
	mnPlayersVSMakePortraitCamera();
	mnPlayersVSMakeCursorCamera();
	mnPlayersVSMakePuckCamera();
	mnPlayersVSMakePlayerKindCamera();
	mnPlayersVSMakeGateCamera();
	mnPlayersVSMakePlayerKindSelectCamera();
	mnPlayersVSMakeFighterCamera();
	mnPlayersVSMakeTeamSelectCamera();
	mnPlayersVSMakeHandicapLevelCamera();
	mnPlayersVSMakePortraitWallpaperCamera();
	mnPlayersVSMakePortraitFlashCamera();
	mnPlayersVSMakeReadyCamera();
	mnPlayersVSMakeWallpaper();
	mnPlayersVSMakePortraitAll();
#if defined(PORT) && defined(REGION_REMIX)
	if (gmRemixTwelveCBIsActive() != FALSE)
	{
		gmRemixTwelveCBTrySetStocks(sMNPlayersVSStockValue);
		mnPlayersVSMakeTwelveCBSetArrows();
		mnPlayersVSMakeTwelveCBDefeatedMarks();
		mnPlayersVSMakeTwelveCBResetAndCrown();
	}
#endif
	mnPlayersVSInitSlotAll();
	mnPlayersVSMakeLabels();
	mnPlayersVSMakePuckAdjust();
	mnPlayersVSMakePuckGlow();
	mnPlayersVSMakeCostumeSync();
	mnPlayersVSMakeSpotlight();
	mnPlayersVSMakeReady();
#if defined(PORT) && defined(REGION_REMIX)
	mnRemixPanelMenuStart(MNREMIX_PANELMENU_MODE_VS, sMNPlayersVSFiles[11], sMNPlayersVSFiles[0]);
	mnRemixCssTextLayersMake(MNREMIX_CSS_TEXT_INDICATOR_PRIORITY_VS);
	mnRemixTagTeamCssSetup(mnPlayersVSGetTagTeamPortInfo);
	gmRemixTwelveCBHudMakeCSSLayers();
	if (gmRemixTwelveCBIsActive() != FALSE)
	{
		mnRemixTwelveCBCustomLegendMakeLayer();
	}
#endif
	scSubsysFighterSetLightParams(45.0F, 45.0F, 0xFF, 0xFF, 0xFF, 0xFF);

	if (gSCManagerSceneData.scene_prev != nSCKindMaps)
	{
#ifdef REGION_REMIX
		gmRemixMenuMusicPlay(nSYAudioBGMBattleSelect, FALSE);
#else
		syAudioPlayBGM(0, nSYAudioBGMBattleSelect);
#endif
	}
	/* Classic Co-op reuses the VS character-select overlay, but it is still
	 * the single-player flow. Keep the normal 1P announcer prompt instead of
	 * describing the VS battle type. */
	{
		extern int port_classic_coop_context(void);

		if (port_classic_coop_context())
		{
			func_800269C0_275C0(nSYAudioVoiceAnnounceSelectPlayer);
		}
#if defined(PORT) && defined(REGION_REMIX)
		else if (mnRemixCssModeAnnounce() != FALSE)
		{
			return;
		}
#endif
		else if (gSCManagerTransferBattleState.is_team_battle == FALSE)
		{
			func_800269C0_275C0(nSYAudioVoiceAnnounceFreeForAll);
		}
		else func_800269C0_275C0(nSYAudioVoiceAnnounceTeamBattle);
	}
}

// 0x8013B980
SYVideoSetup dMNPlayersVSVideoSetup = SYVIDEO_SETUP_DEFAULT();

// 0x8013B99C
SYTaskmanSetup dMNPlayersVSTaskmanSetup =
{
    // Task Manager Buffer Setup
    {
        0,                          // ???
        gcRunAll,              		// Update function
        scManagerFuncDraw,          // Frame draw function
        &ovl26_BSS_END,             // Allocatable memory pool start
        0,                          // Allocatable memory pool size
        1,                          // ???
        2,                          // Number of contexts?
#ifdef REGION_REMIX
        sizeof(Gfx) * (2750 + 4096), // Display List Buffer 0 Size, +4096 Gfx for the text layers (four open panel menus are about 3100 Gfx)
#else
        sizeof(Gfx) * 2750,         // Display List Buffer 0 Size
#endif
        sizeof(Gfx) * 64,          	// Display List Buffer 1 Size
        0,                          // Display List Buffer 2 Size
        0,                          // Display List Buffer 3 Size
#ifdef REGION_REMIX
        0x3A98 + 0x4000,            // Graphics Heap Size, Hitbox.asm (RAM 0x8013B9C8): hitbox display over the model
#else
        0x3A98,                     // Graphics Heap Size
#endif
        2,                          // ???
        0x8000,                     // RDP Output Buffer Size
        mnPlayersVSFuncLights,   	// Pre-render function
        syControllerFuncRead,       // Controller I/O function
    },

    0,                              // Number of GObjThreads
    sizeof(u64) * 64,              	// Thread stack size
    0,                              // Number of thread stacks
    0,                              // ???
    0,                              // Number of GObjProcesses
    0,                              // Number of GObjs
    sizeof(GObj),                   // GObj size
    0,                              // Number of XObjs
    dLBCommonFuncMatrixList,        // Matrix function list
    NULL,                           // DObjVec eject function
    0,                              // Number of AObjs
    0,                              // Number of MObjs
    0,                              // Number of DObjs
    sizeof(DObj),                   // DObj size
    0,                              // Number of SObjs
    sizeof(SObj),                   // SObj size
    0,                              // Number of CObjs
    sizeof(CObj),                 	// CObj size
    
    mnPlayersVSFuncStart         	// Task start function
};

// 0x8013B33C
void mnPlayersVSStartScene(void)
{
	dMNPlayersVSVideoSetup.zbuffer = SYVIDEO_ZBUFFER_START(320, 240, 0, 10, u16);
	syVideoInit(&dMNPlayersVSVideoSetup);

	dMNPlayersVSTaskmanSetup.scene_setup.arena_size = (size_t) ((uintptr_t)&ovl1_VRAM - (uintptr_t)&ovl26_BSS_END);
	scManagerFuncUpdate(&dMNPlayersVSTaskmanSetup);
}
