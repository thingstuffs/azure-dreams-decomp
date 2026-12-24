#include "common.h"
#include "town/shop/item_lookup.h"
#include "town/shop.h"

/*
 * Searches slot_count addresses starting at slot_addr in steps of four, returning the zero-based
 * matching index or -1 for an empty or unmatched range.
 */
s32 find_slot_index_by_address(DungeonItemEntry *target, DungeonItemEntry *slots, s32 slot_count) {
    s32 slot_index;

    for (slot_index = 0; slot_index < slot_count; slot_index++) {
        if (target == &slots[slot_index]) {
            return slot_index;
        }
    }
    return -1;
}
