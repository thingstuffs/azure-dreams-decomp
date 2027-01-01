#include "common.h"
#include "dungeon/level.h"
#include "shared/dungeon_item_entries.h"
#include "shared/item_ids.h"

/* Returns the first of 32 floor objects whose kind is zero, or -1 when none is free. */
s32 find_first_free_floor_object_slot(void) {
    s32 entry_index;

    for (entry_index = 0; entry_index < FLOOR_OBJECT_COUNT; entry_index++) {
        if (floor_objects[entry_index].kind == ITEM_KIND_NONE) {
            return (s16)entry_index;
        }
    }
    return -1;
}
