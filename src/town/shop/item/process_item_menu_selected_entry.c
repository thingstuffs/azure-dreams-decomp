#include "common.h"
#include "shared/item_menu.h"
#include "town/shop.h"
#include "slus.h"
#include "town/shop/item.h"
#include "town/shop/position.h"

/* Runs the record handlers, then processes the selected entry. */
void process_item_menu_selected_entry(ItemMenuObject *menu) {
    ItemMenuState *selection;

    start_item_menu_cursor(menu);
    populate_item_menu_lower_entries(menu);
    populate_current_item_menu_page(menu);
    update_item_menu_page_bounds(menu);
    populate_item_menu_page_entries(menu->parts, menu);
    item_menu_no_op(menu->parts, menu);
    selection = menu->menu;
    get_item_name(selection->entries[selection->position]);
}
