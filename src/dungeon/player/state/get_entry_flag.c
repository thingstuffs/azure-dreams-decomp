#include "common.h"
#include "shared/dungeon_item_entries.h"
#include "dungeon/player/state.h"

/* Return 0x20 for an item in use and zero otherwise. */
s32 get_item_in_use_flag(DungeonItemEntry *item) {
    return item->flags & ITEM_IN_USE;
}
