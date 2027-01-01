/* Refresh the carried item page's slots and entries. Show the left and right markers only when there is a page in that
 * direction. */
#include "town/shop/storage/bag_page_slots_and_indicators.h"
#include "town/menu.h"

/* Shows or hides the two page indicators according to the current page and its limit. */
void refresh_carried_item_page_indicators(AlternateStorageOwner *menu) {
    ItemMenuInputObject *source;

    if (menu->source->groups[ITEM_MOVE_MENU_ITEMS].current > 0) {
        u32 flags;

        menu->parts[ITEM_PART_PREVIOUS_PAGE]->handler = menu_left_marker_commands;
        flags = menu->flags;
        flags &= ~SHOP_PAGE_IS_FIRST;
        menu->flags = flags;
    } else {
        menu->parts[ITEM_PART_PREVIOUS_PAGE]->handler = NULL;
        menu->flags |= SHOP_PAGE_IS_FIRST;
    }
    source = menu->source;
    if (source->groups[ITEM_MOVE_MENU_ITEMS].current < source->groups[ITEM_MOVE_MENU_ITEMS].last) {
        menu->flags &= ~SHOP_PAGE_IS_LAST;
        menu->parts[ITEM_PART_NEXT_PAGE]->handler = menu_right_marker_commands;
        return;
    }

    menu->parts[ITEM_PART_NEXT_PAGE]->handler = NULL;
    menu->flags |= SHOP_PAGE_IS_LAST;
}

/* Refresh the carried item page: its slots, its previous and next page indicators and the ten entries from part 26
 * on. */
void refresh_bag_page_slots_and_indicators(AlternateStorageOwner *menu) {
    fill_paged_menu_slots(menu);
    refresh_carried_item_page_indicators(menu);
    populate_carried_item_page_names(menu);
    fill_carried_item_page_labels(&menu->parts[ITEM_PART_LABEL_BASE], menu);
}
