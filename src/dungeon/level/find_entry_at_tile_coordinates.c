#include "common.h"
#include "dungeon/level.h"


#include "dungeon/level/floor_object_positions.h"

/* Returns the index of the active floor object at the tile, less than 64 height units away, or -1. */
s16 find_entry_at_tile_coordinates(s16 x, s16 y, s16 z) {
    s32 rv;
    u16 flags;
    s32 i;
    s32 delta;

    if (get_offset_map_cell_value_and_flags(x - 1, y, 0, &flags) == 0) {
        rv = -1;
        return rv;
    }
    if (flags & TILE_HAS_OBJECT) {
        for (i = 0; i < FLOOR_OBJECT_COUNT; i++) {
            if (floor_objects[i].kind != 0 && dungeon_floor_object_positions[i].x == x &&
                dungeon_floor_object_positions[i].y == y) {
                delta = z - dungeon_floor_object_positions[i].ground_height;
                if (delta < 0) {
                    delta = -delta;
                }
                if (delta < 0x40) {
                    rv = i;
                    return rv;
                }
            }
        }
    }
    return -1;
}
