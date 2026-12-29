#include "common.h"
#include "town/shop/item_lookup.h"
#include "town/shop.h"

/* Returns the index of the slot that target points at, or -1 if it is none of the slot_count slots.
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
