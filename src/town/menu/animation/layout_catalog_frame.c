#include "common.h"
#include "town/menu/catalog_parts.h"
#include "town/menu/animation.h"

/* Initialize 14 objects from table data and override the final two field pairs. */
void layout_catalog_frame(void) {
    CatalogPartLayout *src_entry;
    ItemMenuPart **node_slots;
    s32 entry_index;
    s16 offset_x;
    s16 offset_y;
    CatalogPartLayout *source_table;
    ItemMenuPart **object_table;

    entry_index = 0;
    offset_x = 16;
    offset_y = 224;

    node_slots = catalog_display_node_slots;
    src_entry = catalog_frame_layout;
    do {
        node_slots[entry_index]->handler = src_entry[entry_index].draw_commands;
        node_slots[entry_index]->position->x = src_entry[entry_index].x;
        node_slots[entry_index]->position->y = src_entry[entry_index].y;
        node_slots[entry_index]->vector->position.offset_x = offset_x;
        node_slots[entry_index]->vector->position.offset_y = offset_y;
        entry_index++;
    } while (entry_index < CATALOG_SECONDARY_BASE);

    object_table = catalog_display_node_slots;
    source_table = catalog_frame_layout;
    object_table[12]->vector->position.offset_x = source_table[12].x;
    object_table[12]->vector->position.offset_y = source_table[12].y;
    object_table[13]->vector->position.offset_x = source_table[13].x;
    object_table[13]->vector->position.offset_y = source_table[13].y;
}
