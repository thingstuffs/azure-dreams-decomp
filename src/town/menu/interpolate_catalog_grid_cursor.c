#include "town/menu/catalog.h"
#include "common.h"
#include "town/menu.h"
#include "town/menu/catalog_cursor_data.h"

/* Updates an available entry's number sprites and interpolates a display field. */
void interpolate_catalog_grid_cursor(CatalogDisplay *obj) {
    s32 column_base;
    s32 slot_offset;
    s32 sprite_slot;
    s32 entry_id;

    column_base = obj->column_index << CATALOG_COLUMN_SHIFT;
    slot_offset = (column_base + obj->previous_row_index) * CATALOG_NUMBER_PARTS;
    sprite_slot = slot_offset + 33;
    entry_id = (obj->page_index << CATALOG_PAGE_SHIFT) + column_base + obj->previous_row_index;
    if (is_catalog_entry_available(entry_id) != 0) {
        s32 entry_number = entry_id + 1;

        obj->parts[sprite_slot]->handler = catalog_number_marker;
        sprite_slot = slot_offset + 34;
        obj->parts[sprite_slot]->handler = catalog_normal_digits[entry_number / 10];
        sprite_slot = slot_offset + 35;
        obj->parts[sprite_slot]->handler = catalog_normal_digits[entry_number % 10];
    }
    obj->parts[CATALOG_CURSOR_PART]->position->y =
        catalog_cursor_row_y[obj->previous_row_index & CATALOG_ROW_MASK] +
        (((catalog_cursor_row_y[obj->row_index & CATALOG_ROW_MASK] -
           catalog_cursor_row_y[obj->previous_row_index & CATALOG_ROW_MASK]) /
          obj->transition_duration) *
         obj->transition_frame);
}
