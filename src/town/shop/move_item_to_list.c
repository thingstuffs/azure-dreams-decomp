#include "common.h"
#include "shared/item_ids.h"
#include "town/shop/resource_entry_initialization_g01156.h"
#include "town.h"
#include "town/shop/group_index.h"
#include "town/shop.h"

/* Move the selected item to the destination list and return a status code. */
s32 move_item_to_list(ItemMenuInputObject *state) {
    DungeonItemEntry *new_item;
    s32 dest_capacity;
    s32 source_index;
    s32 remove_index;
    s32 result;
    DungeonItemEntry **dest_slot;
    DungeonItemEntry *selected_item;

    dest_capacity = get_mode_value_or_default(state->destination_index);
    if (state->groups[state->destination_index].value >= dest_capacity) {
        result = 1;
        if (state->preset == 0) {
            result = 2;
        }
    } else {
        source_index = state->source_index;
        if (state->groups[source_index].value == 0) {
            result = 4;
        } else {
            selected_item = state->lists[source_index][state->groups[source_index].selection];
            if (state->preset == 0 && selected_item->kind == ITEM_KIND_FAMILIAR) {
                result = 3;
            } else {
                dest_slot = state->lists[state->destination_index]
                    + count_nonzero_entries(state->lists[state->destination_index]);
                new_item = find_unused_pool_slot(state->lists[state->destination_index],
                    state->destination_index, dest_capacity);
                *new_item = *selected_item;
                dest_slot[0] = new_item;
                dest_slot[1] = 0;
                remove_index = state->source_index;
                remove_selected_entry_from_list(state->lists[remove_index], state->groups[remove_index].selection);
                state->groups[state->source_index].value--;
                get_zero_based_group_index(&state->groups[state->source_index]);
                state->groups[state->destination_index].value++;
                get_zero_based_group_index(&state->groups[state->destination_index]);
                result = 0;
            }
        }
    }
    return result;
}
