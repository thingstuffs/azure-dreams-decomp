#include "town/menu/catalog.h"
#include "town/menu/catalog_parts.h"
#include "common.h"
#include "town/menu.h"
#include "town/menu/animation.h"
#include "town/menu/catalog_cursor_data.h"

/* Catalog cursor step, by transition frame: shows the cursor and the number of an available entry, hides the cursor,
 * or moves it to the top row. */
void animate_catalog_two_entry_cursor(CatalogDisplay *obj) {
    s32 side_offset;
    s32 entry_index;
    s32 slot_index;
    s32 previous_column;
    s32 page_entry_base;
    s32 side_stride16;
    s32 side_stride8;
    ItemMenuPartPosition *cursor_position;
    ItemMenuDisplayPosition *cursor_vector;
    s16 transition_frame = obj->transition_frame;

    switch (transition_frame) {
    case CATALOG_CURSOR_NUMBER:
        previous_column = 1 - obj->column_index;
        side_stride8 = previous_column << 3;
        side_stride16 = previous_column << 4;
        side_offset = side_stride16 + side_stride8;
        slot_index = side_offset + 33;
        page_entry_base = obj->page_index << CATALOG_PAGE_SHIFT;
        page_entry_base++;
        entry_index = page_entry_base - obj->column_index;

        if (is_catalog_entry_available(entry_index) != 0) {
            s32 display_number = entry_index + 1;

            obj->parts[slot_index]->handler = catalog_number_marker;
            slot_index = side_offset + 34;
            obj->parts[slot_index]->handler = catalog_normal_digits[display_number / 10];
            slot_index = side_offset + 35;
            obj->parts[slot_index]->handler = catalog_normal_digits[display_number % 10];
        }
        break;

    case CATALOG_CURSOR_HIDE:
    {
        ItemMenuPartPosition *hidden_cursor = obj->parts[CATALOG_CURSOR_PART]->position;
        hidden_cursor->scale_x = hidden_cursor->scale_y = 0;
        return;
    }

    case CATALOG_CURSOR_POSITION:
        obj->parts[CATALOG_CURSOR_PART]->position->x = catalog_cursor_column_x[obj->column_index];
        obj->parts[CATALOG_CURSOR_PART]->position->y = catalog_cursor_row_y[0];
        break;

    default:
        return;
    }

    cursor_position = obj->parts[CATALOG_CURSOR_PART]->position;
    cursor_vector = obj->parts[CATALOG_CURSOR_PART]->vector;
    cursor_vector->position.offset_x = cursor_position->x;
    cursor_position = obj->parts[CATALOG_CURSOR_PART]->position;
    cursor_vector = obj->parts[CATALOG_CURSOR_PART]->vector;
    cursor_vector->position.offset_y = cursor_position->y;
    cursor_position = obj->parts[CATALOG_CURSOR_PART]->position;
    cursor_position->scale_x = cursor_position->scale_y = ONE / 2;
}
