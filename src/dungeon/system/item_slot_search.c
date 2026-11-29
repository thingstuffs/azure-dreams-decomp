/* Find free inventory slots and locate an item table entry. */

#include "common.h"
#include "m2c_compat.h"
#include "dungeon/system.h"
#include "shared/game_state.h"



/* Find the start of the last contiguous run of zero entries. */
s32 find_last_zero_entry_run_start(void) {
    s32 run_start;
    s32 shifted_index;
    s32 entry_index;

    run_start = -1;
    for (entry_index = 0x13; entry_index >= 0; entry_index--) {
        if (GAME_STATE->items[entry_index].kind == 0) {
            run_start = entry_index;
        } else if (run_start >= 0) {
            break;
        }
    }
    shifted_index = run_start << 0x10;
    return shifted_index >> 0x10;
}

/* Find the first empty slot and clear its associated table entry. */
s32 find_and_clear_empty_item_slot(void) {
    s32 slot_index;
    s32 empty_index;

    empty_index = -1;
    for (slot_index = 0; slot_index < 20; slot_index++) {
        if (GAME_STATE->item_list[slot_index] == 0) {
            empty_index = slot_index;
            break;
        }
    }
    if (empty_index >= 0) {
        GAME_STATE->item_list[empty_index + 1] = 0;
    }
    return (s16)empty_index;
}
/*
 * Searches up to 20 words at 0x8001029C, stopping at the first zero; returns the matching index or
 * -1.
 */
s32 find_table_value_index(s32 target_value) {
    GameState *state = GAME_STATE;
    s32 entry_index;
    for (entry_index = 0; entry_index < 20; entry_index++) {
        if (state->item_list[entry_index] == 0)
            break;
        if (state->item_list[entry_index] == (DungeonItemEntry *)(unsigned long)(u32)target_value)
            return (s16)entry_index;
    }
    return -1;
}
