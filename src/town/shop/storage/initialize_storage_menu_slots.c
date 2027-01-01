#include "common.h"
#include "town.h"
#include "town/menu.h"
#include "town/shop.h"
#include "town/shop/object.h"
#include "town/data.h"
#include "town/shop/storage_list_display_setup.h"

/* Sets up the display parts of the carried item menu: frames, strips, cursor pair, item columns and cursor, then
 * refreshes the display. */
void init_carried_item_menu_slots(AlternateStorageOwner *menu) {
    s32 slot_index;

    for (slot_index = 0; slot_index < ITEM_PART_LEFT_PANEL; slot_index++) {
        menu->parts[slot_index]->handler = item_menu_slot_draw_commands;
        menu->parts[slot_index]->position->x = slot_index << 7;
    }

    init_storage_menu_panel_rectangle(menu->panel);

    for (slot_index = ITEM_PART_LEFT_PANEL; slot_index < ITEM_PART_PANELS_END; slot_index++) {
        menu->parts[slot_index]->handler = menu->panel;
        menu->parts[slot_index]->position->x = (slot_index - ITEM_PART_LEFT_PANEL) << 7;
    }

    position_alternate_storage_cursors(menu);
    arrange_ten_objects_in_menu_columns_b(&menu->parts[ITEM_PART_ICON_BASE]);
    arrange_storage_item_columns(&menu->parts[ITEM_PART_NAME_BASE]);
    position_item_menu_side_indicators_b(menu->parts);
    arrange_ten_objects_in_columns(&menu->parts[ITEM_PART_LABEL_BASE]);
    init_alternate_storage_cursors(menu);
    refresh_bag_page_slots_and_indicators(menu);
}
