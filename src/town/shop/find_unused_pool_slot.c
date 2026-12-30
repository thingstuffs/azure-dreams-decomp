#include "common.h"
#include "sdk/libc.h"
#include "town/shop.h"

/* Returns the first unused four-byte slot address in the selected pool. */
DungeonItemEntry *find_unused_pool_slot(DungeonItemEntry **used_addrs, s32 pool_index, s32 slot_count) {
    u8 used[256];
    DungeonItemEntry *base;
    s32 slot;

    bzero(used, slot_count);
    base = item_pool_base_pointers[pool_index];

    while (*used_addrs != NULL) {
        used[((u8 *)*used_addrs++ - (u8 *)base) / sizeof(*base)] = 1;
    }

    for (slot = 0; used[slot] != 0; slot++) {
    }

    return base + slot;
}
