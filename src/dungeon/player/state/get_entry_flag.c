#include "common.h"
#include "dungeon/player/state.h"

/* Returns the masked 0x20 flag from the entry. */
s32 get_entry_flag_20(DungeonItemEntry *item) {
    return item->flags & 0x20;
}
