#include "common.h"
#include "dungeon/level.h"


#include "dungeon/level/floor_object_positions.h"
#include "shared/item_ids.h"

/* Removes all floor objects on the tile. */
void remove_floor_objects_at_tile(s16 x, s16 y) {
    s32 slot_index;

    for (slot_index = 0; slot_index < FLOOR_OBJECT_COUNT; slot_index++) {
        if ((floor_objects[slot_index].kind != ITEM_KIND_NONE) &&
            (dungeon_floor_object_positions[slot_index].x == x) &&
            (dungeon_floor_object_positions[slot_index].y == y)) {
            clear_slot_and_detach_entity(slot_index);
        }
    }
}
