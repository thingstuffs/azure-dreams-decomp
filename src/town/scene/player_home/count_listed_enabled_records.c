#include "common.h"
#include "town/scene.h"
#include "town/data.h"
#include "town/player/state.h"
#include "town/scene/player_home/spawn_lists_and_rank_offsets.h"

/* Returns how many of the listed town selection records have their script flag set. */
s32 count_listed_enabled_records(void) {
    s32 match_count;
    s32 i;

    match_count = 0;
    for (i = 0; town_counted_record_ids[i] != 0; i++) {
        if (get_script_flag_mask(town_selection_records[town_counted_record_ids[i]].flag) != 0) {
            match_count++;
        }
    }
    return match_count;
}
