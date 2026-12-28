#include "town/menu/catalog.h"
#include "town/menu/catalog_parts.h"
#include "common.h"
#include "town/menu.h"
#include "town/menu/animation.h"
#include "town/menu/catalog_cursor_data.h"

/* Catalog cursor step, by transition frame: shows the cursor and the number of an available entry, hides the cursor,
 * or moves it to the top row. */
void animate_catalog_two_entry_cursor(CatalogDisplay *obj)
{
    s32 side_offset;
    s32 entry_index;
    s32 slot_index;
    s32 index_base;
    s32 side_stride16;
    s32 side_stride8;
    ItemMenuPartPosition *primary;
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
        index_base++;
        entry_index = index_base - obj->column_index;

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
        ItemMenuPartPosition *first_pair = obj->parts[CATALOG_CURSOR_PART]->position;
        first_pair->scale_x = first_pair->scale_y = 0;
        return;
    }

    case CATALOG_CURSOR_POSITION:
        obj->parts[CATALOG_CURSOR_PART]->position->x = catalog_cursor_column_x[obj->column_index];
        obj->parts[CATALOG_CURSOR_PART]->position->y = catalog_cursor_row_y[0];
        break;

    default:
        return;
    }

    primary = obj->parts[CATALOG_CURSOR_PART]->position;
    secondary = obj->parts[CATALOG_CURSOR_PART]->vector;
    secondary->position.offset_x = primary->x;
    primary = obj->parts[CATALOG_CURSOR_PART]->position;
    secondary = obj->parts[CATALOG_CURSOR_PART]->vector;
    secondary->position.offset_y = primary->y;
    primary = obj->parts[CATALOG_CURSOR_PART]->position;
    primary->scale_x = primary->scale_y = ONE / 2;
}
