#include "common.h"
#include "town/scene.h"
#include "town/data.h"
#include "town/player/state.h"
#include "town/scene/build_selected_entry_output_g01237.h"

/* Counts listed records whose value at offset 4 passes func_8001E670. */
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
