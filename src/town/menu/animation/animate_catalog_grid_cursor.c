#include "town/menu/catalog.h"
#include "town/menu/catalog_parts.h"
#include "common.h"
#include "town/menu.h"
#include "town/menu/animation.h"
#include "town/menu/catalog_cursor_data.h"

/* Updates numbered slots and sprite display fields according to the object state. */
void animate_catalog_grid_cursor(CatalogDisplay *display) {
    s32 slot_base;
    s32 entry_id;
    s32 slot_index;
    s32 column_offset;
    s32 previous_row;
    ItemMenuPartPosition *cursor_position;
    ItemMenuPartPosition *hidden_sprite;

    switch (display->transition_frame) {
    case CATALOG_CURSOR_NUMBER:
        previous_row = display->previous_row_index;
        column_offset = display->column_index << CATALOG_COLUMN_SHIFT;
        slot_base = (column_offset + previous_row) * CATALOG_NUMBER_PARTS;
        slot_index = slot_base + 33;
        entry_id = (display->page_index << CATALOG_PAGE_SHIFT) + column_offset + previous_row;
        if (is_catalog_entry_available(entry_id) != 0) {
            display->parts[slot_index]->handler = catalog_number_marker;
            slot_index = slot_base + 34;
            display->parts[slot_index]->handler = catalog_normal_digits[(entry_id + 1) / 10];
            slot_index = slot_base + 35;
            display->parts[slot_index]->handler = catalog_normal_digits[(entry_id + 1) % 10];
        }
        break;
    case CATALOG_CURSOR_HIDE:
        hidden_sprite = display->parts[CATALOG_CURSOR_PART]->position;
        hidden_sprite->scale_x = hidden_sprite->scale_y = 0;
        return;
    case CATALOG_CURSOR_POSITION:
        display->parts[CATALOG_CURSOR_PART]->position->x = catalog_cursor_column_x[display->column_index];
        display->parts[CATALOG_CURSOR_PART]->position->y = catalog_cursor_row_y[display->row_index];
        break;
    default:
        return;
    }
    display->parts[CATALOG_CURSOR_PART]->vector->position.offset_x = display->parts[CATALOG_CURSOR_PART]->position->x;
    display->parts[CATALOG_CURSOR_PART]->vector->position.offset_y = display->parts[CATALOG_CURSOR_PART]->position->y;
    cursor_position = display->parts[CATALOG_CURSOR_PART]->position;
    cursor_position->scale_x = cursor_position->scale_y = ONE / 2;

}
