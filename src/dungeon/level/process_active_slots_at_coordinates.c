#include "common.h"
#include "dungeon/level.h"


#include "dungeon/level/floor_object_positions.h"

/* Process each active slot at the given coordinates. */
void process_active_slots_at_coordinates(s16 x, s16 y) {
    s32 slot_index;

    for (slot_index = 0; slot_index < 0x20; slot_index++) {
        if ((floor_objects[slot_index].kind != 0) &&
            (dungeon_floor_object_positions[slot_index].x == x) &&
            (dungeon_floor_object_positions[slot_index].y == y)) {
            clear_slot_and_detach_entity(slot_index);
        }
    }
}
