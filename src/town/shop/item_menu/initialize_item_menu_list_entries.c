#include "common.h"
#include "shared/resident_resources.h"
#include "engine/util.h"
#include "slus.h"
#include "town/shop.h"
#include "town/shop/item.h"
#include "town/shop/item_menu_cursor_transition_g00601.h"
#include "engine/text.h"


/* Sets up the item list's cursor, count graphic and rows with their name glyphs, then applies the cursor transition
 * at full progress. */
void initialize_item_menu_list_entries(ItemMenuTransition *list) {
    s32 row_index;

    list->parts[ITEM_ROW_CURSOR]->handler = menu_cursor_template;
    row_index = 0;
    list->parts[ITEM_ROW_COUNT_DISPLAY]->handler = get_menu_count_template(list->motion.entry_count);
    list->parts[ITEM_ROW_COUNT_DISPLAY]->position->y = (list->motion.entry_count * 8) + 2;
    if (list->motion.entry_count > 0) {
        u8 *left_template = cached_selection_row_left_template;
        u8 *middle_template = cached_selection_row_middle_template;
        do {
            void *entry_handle;

            list->parts[ITEM_ROW_PANEL + row_index]->position->y = 0xA + row_index * 0x10;
            list->parts[ITEM_ROW_PANEL + row_index]->handler = &list->row_panel;
            list->parts[ITEM_ROW_LEFT + row_index]->position->y = 0xA + row_index * 0x10;
            list->parts[ITEM_ROW_LEFT + row_index]->handler = left_template;
            list->parts[ITEM_ROW_MIDDLE + row_index]->position->y = 0xA + row_index * 0x10;
            list->parts[ITEM_ROW_MIDDLE + row_index]->handler = middle_template;
            entry_handle = create_label_glyph_entries(get_item_menu_table_entry(list->entry_ids[row_index]),
                                                      GLYPH_LABEL_STYLE);
            list->parts[ITEM_ROW_TEXT + row_index]->handler = entry_handle;
            list->parts[ITEM_ROW_TEXT + row_index]->position->y = 0x82 + row_index * 0x10;
            row_index++;
        } while (row_index < list->motion.entry_count);
    }
    list->motion.row_transition_duration = 1;
    list->motion.row_transition_progress = 1;
    animate_item_menu_cursor_transition(list);
}
