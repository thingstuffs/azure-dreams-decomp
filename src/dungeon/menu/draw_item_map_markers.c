#include "dungeon/level/floor_flags.h"
#include "shared/dungeon_item_entries.h"
#include "common.h"
#include "dungeon/menu.h"
#include "shared/item_ids.h"

/* Create blue markers at the positions of enabled entries. */
void draw_item_map_markers(void) {
    DungeonItemEntry *entry_state;
    DungeonItemPosition *entry_position;
    s32 entry_index;

    begin_map_marker_draw();
    entry_index = 0;
    entry_position = dungeon_ground_item_positions;
    entry_state = dungeon_ground_items;
    while (entry_index < GROUND_ITEM_COUNT) {
        if ((entry_state->kind != ITEM_KIND_NONE) && (entry_state->subtype != 0)) {
            create_map_marker(entry_position->x, entry_position->y, 0x802020,
                              FLOOR_ITEMS_VISIBLE, entry_index);
        }
        entry_position++;
        entry_index += 1;
        entry_state++;
    }
}
