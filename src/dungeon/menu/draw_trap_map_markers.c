#include "dungeon/level/floor_flags.h"
#include "common.h"
#include "shared/dungeon_item_entries.h"
#include "dungeon/menu.h"

#include "dungeon/level/floor_object_positions.h"
#include "shared/item_ids.h"

/* Create purple markers at eligible entry positions. */
void draw_trap_map_markers(void) {
    s32 i;

    begin_map_marker_draw();
    for (i = 0; i < FLOOR_OBJECT_COUNT; i++) {
        if ((floor_objects[i].kind != ITEM_KIND_NONE) && (floor_objects[i].subtype != 0) &&
            !(floor_objects[i].flags & TRAP_STAYS_HIDDEN)) {
            create_map_marker(dungeon_floor_object_positions[i].x, dungeon_floor_object_positions[i].y,
                              0x802080, FLOOR_TRAPS_VISIBLE, i);
        }
    }
}
