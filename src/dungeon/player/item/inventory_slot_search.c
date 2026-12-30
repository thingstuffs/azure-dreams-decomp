/* Find free inventory slots and locate an item table entry. */

#include "common.h"
#include "dungeon/system.h"
#include "shared/game_state.h"
#include "shared/item_ids.h"

/* Find the first slot of the last run of empty item slots, or return -1 if there is none. */
s32 find_last_zero_entry_run_start(void) {
    s32 run_start;
    s32 shifted_index;
    s32 entry_index;

    run_start = -1;
    for (entry_index = CARRIED_ITEM_COUNT - 1; entry_index >= 0; entry_index--) {
        if (GAME_STATE->items[entry_index].kind == ITEM_KIND_NONE) {
            run_start = entry_index;
        } else if (run_start >= 0) {
            break;
        }
    }
    shifted_index = run_start << 16;
    return shifted_index >> 16;
}

/* Returns the first empty slot of the item list and clears the slot after it, or returns -1 when the list is full. */
s32 find_free_item_slot_and_end_list(void) {
    s32 slot_index;
    s32 empty_index;

    empty_index = -1;
    for (slot_index = 0; slot_index < CARRIED_ITEM_COUNT; slot_index++) {
        if (GAME_STATE->item_list[slot_index] == NULL) {
            empty_index = slot_index;
            break;
        }
    }
    if (empty_index >= 0) {
        GAME_STATE->item_list[empty_index + 1] = NULL;
    }
    return (s16)empty_index;
}
/* Returns the index of the item in the first 20 entries of the item list, or -1. An empty entry ends the search. */
s32 find_table_value_index(DungeonItemEntry *target_entry) {
    GameState *state = GAME_STATE;
    s32 entry_index;
    for (entry_index = 0; entry_index < CARRIED_ITEM_COUNT; entry_index++) {
        if (state->item_list[entry_index] == NULL)
            break;
        if (state->item_list[entry_index] == target_entry)
            return (s16)entry_index;
    }
    return -1;
}
