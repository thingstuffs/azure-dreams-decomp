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

    start_index = (s8)town_event_state->entry_index;
    for (next_index = start_index + 1; next_index != start_index; next_index++) {
        u8 entry_id;

        if (town_enabled_entry_order[next_index] == 0) {
            next_index = 0;
        }
        entry_id = town_enabled_entry_order[next_index];
        if (get_script_flag_mask(town_selection_records[entry_id].flag) != 0) {
            break;
        }
    }

    town_event_state->entry_index = next_index;
    return town_enabled_entry_order[next_index];
}
