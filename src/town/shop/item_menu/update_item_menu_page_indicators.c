#include "common.h"
#include "shared/item_menu.h"
#include "town/shop/position.h"
#include "town/shop/storage/bag_page_slots_and_indicators.h"

/* Shows or hides the previous/next page indicators (parts 38 and 39) and updates the page flags. */
void update_item_menu_page_indicators(ItemMenuObject *obj) {
    ItemMenuState *menu_state;
    s32 clear_mask;

    if (obj->menu->page > 0) {
        u32 flags;

        obj->parts[ITEM_PART_PREVIOUS_PAGE]->handler = menu_left_marker_commands;
        flags = obj->page_flags;
        flags &= ~SHOP_PAGE_IS_FIRST;
        obj->page_flags = flags;
    } else {
        obj->parts[ITEM_PART_PREVIOUS_PAGE]->handler = NULL;
        obj->page_flags |= SHOP_PAGE_IS_FIRST;
    }
    menu_state = obj->menu;
    if (menu_state->page < menu_state->last_page) {
        clear_mask = ~SHOP_PAGE_IS_LAST;
        obj->page_flags &= clear_mask;
        obj->parts[ITEM_PART_NEXT_PAGE]->handler = menu_right_marker_commands;
        return;
    }

    obj->parts[ITEM_PART_NEXT_PAGE]->handler = NULL;
    obj->page_flags |= SHOP_PAGE_IS_LAST;
}
