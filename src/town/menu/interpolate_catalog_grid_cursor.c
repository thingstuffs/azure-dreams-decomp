#include "town/menu/catalog.h"
#include "common.h"
#include "m2c_compat.h"
#include "town/menu.h"
#include "town/menu/catalog_cursor_data.h"

/* Updates an available entry's number sprites and interpolates a display field. */
void interpolate_catalog_grid_cursor(CatalogDisplay *obj) {
    s32 row_offset;
    s32 slot_offset;
    s32 sprite_slot;
    s32 entry_id;

    row_offset = obj->column_index << 3;
    slot_offset = (row_offset + obj->previous_row_index) * 3;
    sprite_slot = slot_offset + 33;
    entry_id = (obj->page_index << 4) + row_offset + obj->previous_row_index;
    if (is_catalog_entry_available((u8)entry_id) != 0) {
        s32 entry_number = entry_id + 1;

        obj->parts.table->entries[sprite_slot]->handler = catalog_number_marker;
        sprite_slot = slot_offset + 34;
        obj->parts.table->entries[sprite_slot]->handler = catalog_normal_digits[entry_number / 10];
        sprite_slot = slot_offset + 35;
        obj->parts.table->entries[sprite_slot]->handler = catalog_normal_digits[entry_number % 10];
    }
    obj->parts.table->cursor->position->y =
        (s16) (catalog_cursor_columns[obj->previous_row_index & 7]
        + (((s32) (catalog_cursor_columns[obj->row_index & 7]
        - catalog_cursor_columns[obj->previous_row_index & 7]) / (s16) obj->transition_duration) * (s16)obj->transition_frame));
}
