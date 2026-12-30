#include "shared/town_building_ids.h"
#include "script_symbols.h"
#include "common.h"
#include "town/scene/event.h"
#include "town/player/state.h"

#include "shared/record_ptrs.h"
#include "shared/town_root.h"

/* Flags in F_sbs35_pad04 to pad10 the listed kinds among two recent buildings, pad11 if neither is one; returns how
 * many are. */
s32 set_sbs35_flags_by_recent_buildings(void)
{
    s32 match_count;
    s32 entry_index;
    s32 entry_code;
    s32 script_flag;

    match_count = 2;
    clear_script_flag_bit(F_sbs35_pad04);
    clear_script_flag_bit(F_sbs35_pad05);
    clear_script_flag_bit(F_sbs35_pad06);
    clear_script_flag_bit(F_sbs35_pad07);
    clear_script_flag_bit(F_sbs35_pad08);
    clear_script_flag_bit(F_sbs35_pad09);
    clear_script_flag_bit(F_sbs35_pad10);
    clear_script_flag_bit(F_sbs35_pad11);

    entry_index = 1;
    do {
        entry_code = town_scene_root->town_state->recent_building_ids[0][entry_index];
        switch (entry_code) {
        case TOWN_BUILDING_FOUNTAIN:
            script_flag = F_sbs35_pad04;
            break;
        case TOWN_BUILDING_CASINO:
            script_flag = F_sbs35_pad05;
            break;
        case TOWN_BUILDING_GYM:
            script_flag = F_sbs35_pad06;
            break;
        case TOWN_BUILDING_ARCADE:
            script_flag = F_sbs35_pad07;
            break;
        case TOWN_BUILDING_CIRCUIT:
            script_flag = F_sbs35_pad08;
            break;
        case TOWN_BUILDING_THEATER:
            script_flag = F_sbs35_pad09;
            break;
        case TOWN_BUILDING_BOWLING_ALLEY:
            script_flag = F_sbs35_pad10;
            break;
        default:
            match_count -= 1;
            script_flag = F_sbs35_pad11;
            if (match_count != 0) {
                continue;
            }
            break;
        }
        set_script_flag_bit(script_flag);
    } while (--entry_index >= 0);

    return match_count;
}
