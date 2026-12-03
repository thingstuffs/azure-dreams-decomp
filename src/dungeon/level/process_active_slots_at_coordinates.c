#include "common.h"
#include "dungeon/level.h"


#include "dungeon/level/floor_object_positions.h"

/* Process each active slot at the given coordinates. */
void process_active_slots_at_coordinates(s16 x, s16 y) {
    s32 slot_index;
    s16 target_y;
    s16 target_x;

    slot_index = 0;
    target_x = x;
    target_y = y;
    do {
        if ((floor_objects[slot_index].kind != 0) &&
            (dungeon_floor_object_positions[slot_index].x == target_x) &&
            (dungeon_floor_object_positions[slot_index].y == target_y)) {
            clear_slot_and_detach_entity(slot_index);
        }
        slot_index += 1;
    } while (slot_index < 0x20);
}
