#include "town/menu/catalog.h"
#include "common.h"
#include "town/menu.h"
#include "town/menu/animation.h"
#include "town/menu/catalog_cursor_data.h"

/* Updates numbered slots and sprite display fields according to the object state. */
void animate_catalog_grid_cursor(CatalogDisplay *object)
{
    s32 slot_base;
    s32 entry_id;
    s32 slot_index;
    s32 row_offset;
    s32 column;
    s16 state;
    CatalogCursorPosition *source_sprite;
    CatalogCursorPosition *hidden_sprite;

    state = object->transition_frame;
    switch (state) {
    case CATALOG_CURSOR_NUMBER:
        column = object->previous_row_index;
        row_offset = object->column_index << 3;
        slot_base = (row_offset + column) * 3;
        slot_index = slot_base + 33;
        entry_id = (object->page_index << 4) + row_offset + column;
        if (is_catalog_entry_available((u8)entry_id) != 0) {
            object->parts.table->entries[slot_index]->handler = catalog_number_marker;
            slot_index = slot_base + 34;
            object->parts.table->entries[slot_index]->handler = catalog_normal_digits[(entry_id + 1) / 10];
            slot_index = slot_base + 35;
            object->parts.table->entries[slot_index]->handler = catalog_normal_digits[(entry_id + 1) % 10];
        }
        break;
    case CATALOG_CURSOR_HIDE:
        hidden_sprite = object->parts.table->cursor->position;
        hidden_sprite->scale_y = 0;
        hidden_sprite->scale_x = 0;
        return;
    case CATALOG_CURSOR_POSITION:
        object->parts.table->cursor->position->x = catalog_cursor_rows[object->column_index];
        object->parts.table->cursor->position->y = catalog_cursor_columns[object->row_index];
        break;
    default:
        return;
    }
    object->parts.nodes[97]->vector->position.offset_x = object->parts.table->cursor->position->x;
    object->parts.nodes[97]->vector->position.offset_y = object->parts.table->cursor->position->y;
    source_sprite = object->parts.table->cursor->position;
    source_sprite->scale_y = 0x800;
    source_sprite->scale_x = 0x800;

    return;
}
