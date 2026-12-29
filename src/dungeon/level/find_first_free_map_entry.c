#include "common.h"
#include "dungeon/level.h"
#include "shared/dungeon_item_entries.h"
#include "shared/item_ids.h"


/* Returns the first of 32 floor objects whose kind is zero, or -1 when none is free. */
s32 find_first_free_map_entry(void) {
    s32 entry_index;

    entry_index = 0;
    do {
        if (floor_objects[entry_index].kind != ITEM_KIND_NONE) {
            entry_index++;
            continue;
        }
        return (s16)entry_index;
    } while (entry_index < FLOOR_OBJECT_COUNT);
    return -1;
}
