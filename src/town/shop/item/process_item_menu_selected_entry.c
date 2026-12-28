#include "common.h"
#include "shared/item_menu.h"
#include "town/shop.h"
#include "slus.h"
#include "town/shop/item.h"
#include "town/shop/position.h"

/* Starts the item menu's cursor and fills its icons, current page, page indicators and page parts. */
void initialize_item_menu_page(ItemMenuObject *menu) {
    ItemMenuState *selection;

    start_item_menu_cursor(menu);
    populate_item_menu_icons(menu);
    populate_current_item_menu_page(menu);
    update_item_menu_page_indicators(menu);
    populate_item_menu_page_entries(menu->parts, menu);
    item_menu_no_op(menu->parts, menu);
    selection = menu->menu;
    submit_item_description(selection->entries[selection->position]);
}
