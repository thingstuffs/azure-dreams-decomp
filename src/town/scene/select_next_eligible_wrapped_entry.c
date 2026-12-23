#include "common.h"
#include "town/data.h"
#include "town/player/state.h"
#include "town/scene/indexed_values_data.h"
#include "town/scene.h"
#include "town/scene/event/active_entry_data.h"


/* Selects and returns the next eligible entry in the wrapping order list. */
s32 select_next_eligible_wrapped_entry(void)
{
    s32 start_index;
    s32 order_index;
    TownIndexedValueRecord *entries;
    u8 *order;
    u8 *order_cursor;

    start_index = scene_progress_event_entry->progress.state;
    order_index = start_index + 1;
    if (order_index != start_index) {
        entries = town_indexed_values;
        order = town_wrapped_entry_order;
        order_cursor = &order[order_index];
        do {
            if (*order_cursor == 0) {
                order_cursor = order;
                order_index = 0;
            }
            if (get_script_flag_mask(entries[*order_cursor].flag) != 0) {
                break;
            }
            order_index++;
            order_cursor++;
        } while (order_index != start_index);
    }
    scene_progress_event_entry->progress.state = order_index;
    return town_wrapped_entry_order[order_index];
}
