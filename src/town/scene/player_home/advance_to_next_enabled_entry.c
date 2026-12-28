#include "shared/town_event_state.h"
#include "common.h"
#include "town/scene/indexed_values_data.h"
#include "town/scene.h"
#include "town/data.h"
#include "town/player/state.h"

/* Goes to the next entry of town_enabled_entry_order whose script flag is set, wrapping at the end, and returns its
 * ID. */
s32 advance_to_next_enabled_entry(void) {
    s32 start_index;
    s32 next_index;
    u8 *entry_id;

    start_index = (s8)town_event_state->entry_index;
    next_index = start_index + 1;
    if (next_index != start_index) {
        TownIndexedValueRecord *entries = town_selection_records;
        u8 *entry_ids = town_enabled_entry_order;

        entry_id = &entry_ids[next_index];
        do {
            if (*entry_id == 0) {
                entry_id = entry_ids;
                next_index = 0;
            }
            if (get_script_flag_mask(entries[*entry_id].flag) != 0) {
                break;
            }
            next_index++;
            entry_id++;
        } while (next_index != start_index);
    }
    town_event_state->entry_index = next_index;
    return town_enabled_entry_order[next_index];
}
