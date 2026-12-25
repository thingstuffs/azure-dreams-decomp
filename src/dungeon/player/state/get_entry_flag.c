#include "common.h"
#include "shared/dungeon_item_entries.h"
#include "dungeon/player/state.h"

/* Returns the ITEM_IN_USE flag of the item. */
s32 get_item_in_use_flag(DungeonItemEntry *item) {
    return item->flags & ITEM_IN_USE;
}
