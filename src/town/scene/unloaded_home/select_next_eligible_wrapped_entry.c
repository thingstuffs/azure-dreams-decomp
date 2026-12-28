#include "common.h"
#include "town/data.h"
#include "town/player/state.h"
#include "town/scene/indexed_values_data.h"
#include "town/scene.h"
#include "town/scene/event/active_entry_data.h"


/* Moves on to the next entry of the wrapping order list whose script flag is set, or stays at the present one, and
 * returns it. */
s32 select_next_eligible_wrapped_entry(void)
{
    s32 start_index;
    s32 order_index;
    TownIndexedValueRecord *entries;
    u8 *order;

    start_index = scene_progress_event_entry->progress.state;
    order_index = start_index + 1;
    if (order_index != start_index) {
        entries = town_indexed_values;
        order = town_wrapped_entry_order;
        do {
            if (order[order_index] == 0) {
                order_index = 0;
            }
            if (get_script_flag_mask(entries[order[order_index]].flag) != 0) {
                break;
            }
            order_index++;
        } while (order_index != start_index);
    }
    scene_progress_event_entry->progress.state = order_index;
    return town_wrapped_entry_order[order_index];
}
