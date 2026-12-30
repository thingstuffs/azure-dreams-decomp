#include "dungeon/player/item_slot_lookup_and_numbering.h"
#include "shared/game_state.h"
#include "dungeon/player.h"

/* Returns the index of a matching table entry address, or -1. */
s16 find_item_slot_index(DungeonItemEntry *item) {
    s32 entry_index = CARRIED_ITEM_LAST_INDEX;

    do {
        if (&GAME_STATE->items[entry_index] != item) {
            entry_index -= 1;
            continue;
        }
        return entry_index;
    } while (entry_index >= 0);
    return -1;
}

/*
 * Returns the one-based table index when found, special indices 0x15/0x16 for the held/temporary
 * item records, or zero when unmatched.
 */
s16 get_item_slot_number(DungeonItemEntry *item) {
    s32 lookupIndex;

    lookupIndex = find_item_slot_index(item);
    if (lookupIndex >= 0) {
        lookupIndex++;
        return lookupIndex;
    }
    if (item == &held_item_record) {
        return ITEM_SLOT_HELD;
    }
    if (item == &temporary_item_record) {
        return ITEM_SLOT_TEMPORARY;
    }
    return ITEM_SLOT_UNMATCHED;
}
