/* Refreshes catalog grid entries and positions the selection sprite using row and column indices. */
#include "common.h"
#include "town/menu/catalog_parts.h"
#include "town/menu/catalog.h"
#include "town/menu.h"
#include "town/data.h"
#include "town/menu/catalog_cursor_data.h"
#include "town/menu/catalog_grid_data.h"

#define CATALOG_FINAL_PAGE_ENTRIES 2
#define CATALOG_UNUSED_NUMBER_PARTS 21

/* Returns the number of an entry on the page: each column holds eight rows. */
static __inline__ s32 menu_entry_index(s16 column, s16 row) {
    return (column << CATALOG_COLUMN_SHIFT) + row;
}

/* Updates the numbered menu entries and selection sprite. */
void refresh_catalog_entry_grid(CatalogDisplay *menu) {
    s32 sprite_slot;
    s16 entry_number;
    s32 entry_index;
    s16 entry_id;
    void **normal_digits;
    void **selected_digits;
    s16 page_entry_base;
    s32 blank_count;
    ItemMenuPartPosition *display_sprite;

    draw_catalog_entry_page(menu);
    menu->parts[CATALOG_GRID_BASE]->handler = catalog_slot_28_commands;
    menu->parts[29]->handler = catalog_slot_29_commands;
    menu->parts[CATALOG_GRID_PAGE_PART]->handler = catalog_detail_pages[menu->page_index];
    menu->parts[31]->handler = catalog_slot_31_page_commands[menu->page_index];
    menu->parts[32]->handler = catalog_slot_32_commands;

    if (menu->page_index == CATALOG_FINAL_PAGE) {
        sprite_slot = 33;
        entry_index = 0;
        selected_digits = catalog_selected_digits;
        page_entry_base = menu->page_index << CATALOG_PAGE_SHIFT;
        normal_digits = catalog_normal_digits;
        entry_id = page_entry_base;
        entry_number = page_entry_base | 1;
        for (; entry_index < CATALOG_FINAL_PAGE_ENTRIES; entry_index++, entry_id++, entry_number++) {
            if (is_catalog_entry_available(entry_id) != 0) {
                menu->parts[sprite_slot++]->handler = catalog_number_marker;
                if (entry_index == menu->column_index) {
                    menu->parts[sprite_slot]->handler = selected_digits[entry_number / 10];
                    sprite_slot++;
                    menu->parts[sprite_slot++]->handler = selected_digits[entry_number % 10];
                } else {
                    menu->parts[sprite_slot]->handler = normal_digits[entry_number / 10];
                    sprite_slot++;
                    menu->parts[sprite_slot++]->handler = normal_digits[entry_number % 10];
                }
            } else {
                menu->parts[sprite_slot++]->handler = catalog_unavailable_marker;
                menu->parts[sprite_slot++]->handler = NULL;
                menu->parts[sprite_slot++]->handler = NULL;
            }

            for (blank_count = 0; blank_count < CATALOG_UNUSED_NUMBER_PARTS; blank_count++) {
                menu->parts[sprite_slot++]->handler = NULL;
            }
        }

        menu->parts[CATALOG_CURSOR_PART]->position->x = catalog_cursor_column_x[menu->column_index];
        menu->parts[CATALOG_CURSOR_PART]->position->y = catalog_cursor_row_y[0];
        if (menu->column_index != CATALOG_LEFT_COLUMN) {
            menu->parts[CATALOG_GRID_PAGE_PART]->handler = catalog_detail_fallback;
        }
    } else {
        sprite_slot = 33;
        entry_index = 0;
        selected_digits = catalog_selected_digits;
        page_entry_base = menu->page_index << CATALOG_PAGE_SHIFT;
        normal_digits = catalog_normal_digits;
        entry_id = page_entry_base;
        entry_number = page_entry_base | 1;
        for (; entry_index < CATALOG_PAGE_ENTRIES; entry_index++, entry_id++, entry_number++) {
            if (is_catalog_entry_available(entry_id) != 0) {
                menu->parts[sprite_slot++]->handler = catalog_number_marker;
                if (entry_index == menu_entry_index(menu->column_index, menu->row_index)) {
                    menu->parts[sprite_slot]->handler = selected_digits[entry_number / 10];
                    sprite_slot++;
                    menu->parts[sprite_slot++]->handler = selected_digits[entry_number % 10];
                } else {
                    menu->parts[sprite_slot]->handler = normal_digits[entry_number / 10];
                    sprite_slot++;
                    menu->parts[sprite_slot++]->handler = normal_digits[entry_number % 10];
                }
            } else {
                menu->parts[sprite_slot++]->handler = catalog_unavailable_marker;
                menu->parts[sprite_slot++]->handler = NULL;
                menu->parts[sprite_slot++]->handler = NULL;
            }
        }

        menu->parts[CATALOG_CURSOR_PART]->position->x = catalog_cursor_column_x[menu->column_index];
        menu->parts[CATALOG_CURSOR_PART]->position->y = catalog_cursor_row_y[menu->row_index];
    }

    display_sprite = menu->parts[CATALOG_CURSOR_PART]->position;
    display_sprite->scale_x = display_sprite->scale_y = ONE;
}
