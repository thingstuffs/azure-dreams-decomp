#include "common.h"
#include "town/scene/indexed_values_data.h"
#include "town/scene.h"
#include "town/player/state.h"

extern u8 enabled_entry_priority_ids[];

/* Return the first listed entry ID whose value passes the check, or zero. */
s32 find_first_enabled_entry_id(void) {
    s32 list_index = 0;

    if (enabled_entry_priority_ids[list_index] != 0) {
        TownIndexedValueRecord *entries = town_selection_records;
        do {
            if (get_script_flag_mask(entries[enabled_entry_priority_ids[list_index]].flag) != 0) {
                break;
            }
            list_index++;
        } while (enabled_entry_priority_ids[list_index] != 0);
    }
    return enabled_entry_priority_ids[list_index];
}
