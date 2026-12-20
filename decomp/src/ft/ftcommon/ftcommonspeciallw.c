#include <ft/fighter.h>
#ifdef REGION_REMIX
#include "mn/mnvsmode/mnremixvsstats.h"
#endif
#ifdef PORT
extern void port_log(const char *fmt, ...);
#include "fighter_registry.h"
#endif

// // // // // // // // // // // //
//                               //
//       INITIALIZED DATA        //
//                               //
// // // // // // // // // // // //

// 0x80188D50
void (*dFTCommonSpecialLwStatusList[/* */])(GObj*) = 
{
    ftMarioSpecialLwSetStatus,
    ftFoxSpecialLwStartSetStatus,
    ftDonkeySpecialLwStartSetStatus,
    ftSamusSpecialLwSetStatus,
    ftMarioSpecialLwSetStatus,
    ftLinkSpecialLwSetStatus,
    ftYoshiSpecialLwStartSetStatus,
    ftCaptainSpecialLwSetStatus,
    ftKirbySpecialLwStartSetStatus,
    ftPikachuSpecialLwStartSetStatus,
    ftPurinSpecialLwSetStatus,
    ftNessSpecialLwStartSetStatus,
    ftMarioSpecialLwSetStatus,
    ftMarioSpecialLwSetStatus,
    ftMarioSpecialLwSetStatus,
    ftFoxSpecialLwStartSetStatus,
    ftDonkeySpecialLwStartSetStatus,
    ftSamusSpecialLwSetStatus,
    ftMarioSpecialLwSetStatus,
    ftLinkSpecialLwSetStatus,
    ftYoshiSpecialLwStartSetStatus,
    ftCaptainSpecialLwSetStatus,
    ftKirbySpecialLwStartSetStatus,
    ftPikachuSpecialLwStartSetStatus,
    ftPurinSpecialLwSetStatus,
    ftNessSpecialLwStartSetStatus,
    ftDonkeySpecialLwStartSetStatus
};

// // // // // // // // // // // //
//                               //
//           FUNCTIONS           //
//                               //
// // // // // // // // // // // //

// 0x801511E0
sb32 ftCommonSpecialLwCheckInterruptCommon(GObj *fighter_gobj)
{
    FTStruct *fp = ftGetStruct(fighter_gobj);
    FTAttributes *attr = fp->attr;

#ifdef PORT
    if (fp->input.pl.button_tap & fp->input.button_mask_b)
    {
        port_log("SSB64: SpecialLwCheck fkind=%d B_tap=0x%04X have_lw=%d stick_y=%d (need<=%d)\n",
            fp->fkind, fp->input.pl.button_tap & fp->input.button_mask_b,
            attr->is_have_speciallw, fp->input.pl.stick_range.y,
            FTCOMMON_SPECIALLW_STICK_RANGE_MIN);
    }
#endif
    if ((fp->input.pl.button_tap & fp->input.button_mask_b) && (attr->is_have_speciallw) && (fp->input.pl.stick_range.y <= FTCOMMON_SPECIALLW_STICK_RANGE_MIN))
    {
#ifdef PORT
        port_log("SSB64: SpecialLwCheck -> PASS, calling down-B for fkind=%d\n", fp->fkind);
#endif
#ifdef REGION_REMIX
        mnRemixVSStatsCountSpecial(fp->player, nMNRemixVSStatsSpecialDown);
#endif
#ifdef PORT
        {
            PortFTSpecialEnterFn h = port_fighter_special_handler(fp->fkind, PORT_FIGHTER_SPECIAL_LW);

            if (h == NULL)
            {
                /* No handler of this fighter: inherit the parent's, then the common status list. */
                h = port_fighter_special_handler(port_fighter_parent_fkind(fp->fkind), PORT_FIGHTER_SPECIAL_LW);
            }
            if (h != NULL)
            {
                h(fighter_gobj);
            }
            else
            {
                port_log("SSB64: no special-enter handler for fkind=%d kind=%d; running the common status\n", (int)fp->fkind, (int)PORT_FIGHTER_SPECIAL_LW);
                dFTCommonSpecialLwStatusList[port_fighter_parent_fkind(fp->fkind)](fighter_gobj);
            }
        }
#else
        dFTCommonSpecialLwStatusList[fp->fkind](fighter_gobj);
#endif

        return TRUE;
    }
    else return FALSE;
}
