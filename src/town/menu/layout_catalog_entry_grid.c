#include "common.h"
#include "town/menu/catalog_parts.h"
#include "town/menu/catalog_grid_data.h"
#include "town/menu.h"
#include "town/menu/catalog_cursor_data.h"
#include "town/menu/catalog.h"

enum { CATALOG_GRID_PART_COUNT = 0x46 };

/* Lay out the catalog grid: its five fixed parts, sixteen entries in two columns of eight and the cursor. */
void layout_catalog_entry_grid(void)
{
    ItemMenuPart **node_slots;
    ItemMenuPart **group_slots;
    ItemMenuPart **entry_slots;
    ItemMenuPart **display_slots;
    s32 object_index;
    CatalogPartLayout *initial_pos;
    SpritePartCommand *group_data;
    SpritePartCommand *entry_data;
    s16 detail_y;
    s32 row_offset;
    s32 row;
    s32 column_offset;
    s32 column;
    s32 initial_index;
    s32 offset_x;
    s32 offset_y;
    u16 initial_y;
    ItemMenuPart *object;
    ItemMenuPartPosition *position;
    ItemMenuPart **display_slot;
    ItemMenuPart **initial_slot;
    ItemMenuPart **entry_slot;
    ItemMenuPart **group_slot;

    object_index = CATALOG_GRID_BASE;
    initialize_catalog_entry_packets();
    initial_index = 0;
    node_slots = catalog_display_node_slots;
    initial_slot = &node_slots[CATALOG_GRID_BASE];
    initial_pos = catalog_grid_layout;
initial_loop:
    (*initial_slot)->handler = initial_pos->draw_commands;
    object = *initial_slot;
    initial_index += 1;
    object->position->x = initial_pos->x;
    object_index += 1;
    object = *initial_slot;
    initial_y = initial_pos->y;
    initial_pos += 1;
    object->position->y = initial_y;
    initial_slot += 1;
    if (initial_index < 5) {
        goto initial_loop;
    }

    initial_index = 0;
    group_data = catalog_grid_packets;
    group_slots = catalog_display_node_slots;
    group_slot = &group_slots[object_index];
    while (initial_index < CATALOG_PAGE_ENTRIES) {
        object = *group_slot;
        column_offset = initial_index >> CATALOG_COLUMN_SHIFT;
        object->handler = group_data;
        object = *group_slot;
        column_offset <<= 7;
        object->position->x = column_offset + 0x38;
        row_offset = (initial_index & CATALOG_ROW_MASK) * 0x12;
        (*group_slot)->position->y = row_offset + 0x2C;
        group_slot += 1;
        (*group_slot)->position->x = column_offset + 0x3E;
        object_index += CATALOG_NUMBER_PARTS;
        object = *group_slot;
        detail_y = row_offset + 0x30;
        position = object->position;
        group_slot += 1;
        position->y = detail_y;
        group_data += 1;
        (*group_slot)->position->x = column_offset + 0x44;
        initial_index += 1;
        (*group_slot)->position->y = detail_y;
        group_slot += 1;
    }

    initial_index = 0;
    entry_slots = catalog_display_node_slots;
    entry_slot = &entry_slots[object_index];
    entry_data = catalog_grid_packets;
    while (initial_index < CATALOG_PAGE_ENTRIES) {
        column = initial_index >> CATALOG_COLUMN_SHIFT;
        row = initial_index & CATALOG_ROW_MASK;
        initial_index += 1;
        (*entry_slot)->handler = entry_data;
        entry_data += 1;
        (*entry_slot)->position->x = (column << 7) + 0x54;
        (*entry_slot)->position->y = row * 0x12 + 0x30;
        entry_slot += 1;
    }

    initial_index = 0;
    offset_x = 0x10;
    offset_y = 0xE0;
    display_slots = catalog_display_node_slots;
    display_slot = &display_slots[CATALOG_GRID_BASE];
    display_slots[CATALOG_CURSOR_PART]->handler = catalog_cursor_commands;
    do {
        (*display_slot)->vector->position.offset_x = offset_x;
        object = *display_slot;
        initial_index += 1;
        object->vector->position.offset_y = offset_y;
        display_slot += 1;
    } while (initial_index < CATALOG_GRID_PART_COUNT);
}
