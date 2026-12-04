#include "dungeon/level/floor_flags.h"
#include "common.h"
#include "dungeon/menu.h"

extern void * create_map_marker(s32 x, s32 y, s32 initial_value, s32 update_param, s32 mode);


#include "dungeon/level/floor_object_positions.h"

/* Create purple markers at eligible entry positions. */
void draw_trap_map_markers(void) {
    s32 i;

    begin_map_marker_draw();
    for (i = 0; i < 0x20; i++) {
        if ((floor_objects[i].kind != 0) && (floor_objects[i].subtype != 0) &&
            !(floor_objects[i].flags & 0x40)) {
            create_map_marker(dungeon_floor_object_positions[i].x, dungeon_floor_object_positions[i].y,
                          0x802080, FLOOR_TRAPS_VISIBLE, i);
        }
    }
}
