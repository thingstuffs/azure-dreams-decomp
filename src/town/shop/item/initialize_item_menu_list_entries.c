#include "common.h"
#include "shared/resident_resources.h"
#include "engine/util.h"
#include "slus.h"
#include "town/shop.h"
#include "town/shop/item.h"
#include "town/shop/item_menu_cursor_transition_g00601.h"


/* Initializes the list display entries and activates the list. */
void initialize_item_menu_list_entries(ItemMenuTransition *list) {
    s16 row_y;
    s16 entry_y;
    s32 row_index;

    list->parts[ITEM_ROW_CURSOR]->handler = menu_leaf_template_6;
    row_index = 0;
    list->parts[ITEM_ROW_COUNT_DISPLAY]->handler = get_menu_count_template(list->entry_count);
    list->parts[ITEM_ROW_COUNT_DISPLAY]->position->y = (s16)((list->entry_count * 8) + 2);
    if (list->entry_count > 0) {
        u8 *row_data_a = cached_selection_row_left_template;
        u8 *row_data_b = cached_selection_row_middle_template;
        entry_y = 0x82;
        row_y = 0xA;
        do {
            void *entry_handle;

            list->parts[ITEM_ROW_TEXT + row_index]->position->y = row_y;
            list->parts[ITEM_ROW_TEXT + row_index]->handler = &list->row_panel;
            list->parts[ITEM_ROW_LEFT + row_index]->position->y = row_y;
            list->parts[ITEM_ROW_LEFT + row_index]->handler = row_data_a;
            list->parts[ITEM_ROW_MIDDLE + row_index]->position->y = row_y;
            list->parts[ITEM_ROW_MIDDLE + row_index]->handler = row_data_b;
            row_y += 0x10;
            entry_handle = create_label_glyph_entries(get_item_menu_table_entry(list->entry_ids[row_index]), 1);
            list->parts[ITEM_ROW_RIGHT + row_index]->handler = entry_handle;
            list->parts[ITEM_ROW_RIGHT + row_index]->position->y = entry_y;
            row_index++;
            entry_y += 0x10;
        } while (row_index < list->entry_count);
    }
    list->duration = 1;
    list->progress = 1;
    animate_item_menu_cursor_transition(list);
}
