#include "dungeon/player/special_table_index_g00320.h"
#include "shared/game_state.h"
#include "dungeon/player.h"

/* Returns the index of a matching table entry address, or -1. */
s32 find_item_slot_index(s32 entry_address) {
    s32 entry_index = 0x13;

    do {
        if (&GAME_STATE->items[entry_index] != (DungeonItemEntry *)(unsigned long)(u32)entry_address) {
            entry_index -= 1;
            continue;
        }
        return (s16)entry_index;
    } while (entry_index >= 0);
    return -1;
}

/*
 * Returns the one-based table index when found, special indices 0x15/0x16 for the held/temporary
 * item records, or zero when unmatched.
 */
s16 get_item_slot_number(s32 dataAddress) {
    s32 lookupIndex;

    lookupIndex = (s16)find_item_slot_index((s32)dataAddress);
    if (lookupIndex >= 0) {
        lookupIndex++;
        return (s16)lookupIndex;
    }
    if (dataAddress == (s32)(unsigned long)&held_item_record) {
        return 0x15;
    }
    if (dataAddress == (s32)(unsigned long)&temporary_item_record) {
        return 0x16;
    }
    return 0;
}
