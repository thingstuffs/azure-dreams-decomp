#include "town/menu/catalog.h"
#include "common.h"
#include "town/menu.h"
#include "town/menu/animation.h"
#include "town/menu/catalog_cursor_data.h"

/* Updates the object's number display and paired fields for its current state. */
void animate_catalog_final_category_cursor(CatalogDisplay *obj)
{
    s32 side_offset;
    s32 entry_index;
    s32 slot_index;
    s32 index_base;
    s32 side_stride16;
    s32 side_stride8;
    CatalogCursorPosition *primary;
    ItemMenuDisplayPosition *secondary;
    s16 state = obj->transition_frame;

    switch (state) {
    case CATALOG_CURSOR_NUMBER:
        index_base = 1 - obj->column_index;
        side_stride8 = index_base << 3;
        side_stride16 = index_base << 4;
        side_offset = side_stride16 + side_stride8;
        slot_index = side_offset + 33;
        index_base = obj->page_index << 4;
        index_base = index_base + 1;
        entry_index = index_base - obj->column_index;

        if (is_catalog_entry_available((u8)entry_index) != 0) {
            s32 display_number = entry_index + 1;

            obj->parts.table->entries[slot_index]->handler = catalog_number_marker;
            slot_index = side_offset + 34;
            obj->parts.table->entries[slot_index]->handler = catalog_normal_digits[display_number / 10];
            slot_index = side_offset + 35;
            obj->parts.table->entries[slot_index]->handler = catalog_normal_digits[display_number % 10];
        }
        break;

    case CATALOG_CURSOR_HIDE:
    {
        CatalogCursorPosition *first_pair = obj->parts.table->cursor->position;
        first_pair->scale_y = 0;
        first_pair->scale_x = 0;
        return;
    }

    case CATALOG_CURSOR_POSITION:
        obj->parts.table->cursor->position->x = catalog_cursor_rows[obj->column_index];
        obj->parts.table->cursor->position->y = catalog_cursor_columns[0];
        break;

    default:
        return;
    }

    primary = obj->parts.table->cursor->position;
    secondary = obj->parts.nodes[97]->vector;
    secondary->position.offset_x = primary->x;
    primary = obj->parts.table->cursor->position;
    secondary = obj->parts.nodes[97]->vector;
    secondary->position.offset_y = primary->y;
    primary = obj->parts.table->cursor->position;
    primary->scale_y = 0x800;
    primary->scale_x = 0x800;
}
