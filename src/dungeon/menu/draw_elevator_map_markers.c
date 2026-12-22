#include "dungeon/level/floor_flags.h"
#include "common.h"
#include "dungeon/menu.h"

/* Create green markers for up to four leading type-2 entries. */
void draw_elevator_map_markers(void) {
    DungeonFloorMarker *record;
    s32 entry_count;
    s32 color;

    begin_map_marker_draw();
    for (entry_count = 0; entry_count < 4; entry_count++) {
        record = &dungeon_floor_marker_entries[entry_count];
        if (record->kind != FLOOR_MARKER_ELEVATOR) {
            break;
        }
        color = 0x208020;
        create_map_marker(record->x, record->y, color, FLOOR_ELEVATOR_VISIBLE, 0);
    }

}
