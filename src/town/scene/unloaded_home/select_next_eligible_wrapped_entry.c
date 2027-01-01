#include "common.h"
#include "town/data.h"
#include "town/player/state.h"
#include "town/scene/indexed_values_data.h"
#include "town/scene.h"
#include "town/scene/event/active_entry_data.h"

/* Moves on to the next entry of the wrapping order list whose script flag is set, or stays at the present one, and
 * returns it. */
s32 select_next_eligible_wrapped_entry(void) {
    s32 start_index;
    s32 order_index;

    start_index = scene_progress_event_entry->progress.state;
    for (order_index = start_index + 1; order_index != start_index; order_index++) {
        u8 entry_id;

        if (town_wrapped_entry_order[order_index] == 0) {
            order_index = 0;
        }
        entry_id = town_wrapped_entry_order[order_index];
        if (get_script_flag_mask(town_indexed_values[entry_id].flag) != 0) {
            break;
        }
    }

    scene_progress_event_entry->progress.state = order_index;
    return town_wrapped_entry_order[order_index];
}
