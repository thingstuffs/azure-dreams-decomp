#include "town/scene/entry_flag_queries.h"
#include "town/scene/flags/home_pattern_data.h"
#include "common.h"
#include "shared/town_root.h"
#include "shared/record_ptrs.h"
#include "town/scene/flags.h"
#include "town/player/state.h"


/* Selects the first record matching all four flag checks, or the default data. */
void select_record_by_four_flags(void)
{
    if (home_flag_pattern_records[0].script_var_4 != 0) {
        s16 *check_values = home_flag_pattern_check_flags;
        s32 ri = 0;
        HomeFlagPattern *record;
        s16 *check_value;
        s32 flag_index;

        do {
            record = &home_flag_pattern_records[ri];
            flag_index = 0;
            check_value = check_values;

            while (flag_index < 4) {
                if ((record->flags[flag_index] != 0) != (get_script_flag_mask(*check_value) != 0)) {
                    break;
                }
                flag_index++;
                check_value++;
            }

            if (flag_index == 4) {
                TownPositionState *owner = town_scene_root->position;

                owner->script_var_4 = record->script_var_4;
                return;
            }
            ri++;
        } while (home_flag_pattern_records[ri].script_var_4 != 0);
    }

    town_scene_root->position->script_var_4 = (s32)home_flag_pattern_fallback_value;
}

