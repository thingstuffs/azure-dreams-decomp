#include "common.h"
#include "town/shop.h"
#include "town/menu/alternate_page_records_g00619.h"

/* Shows or hides the previous/next page indicators (parts 38 and 39) and updates the edge flags. */
void update_storage_page_indicators(StorageOwner *control)
{
    ItemMenuInputObject *range_state;

    if (control->owner->groups[ITEM_MOVE_MENU_STORAGE].current > 0) {
        control->parts[ITEM_PART_PREVIOUS_PAGE]->handler = menu_left_marker_commands;
        control->edge_flags = control->edge_flags & ~SHOP_PAGE_IS_FIRST;
    } else {
        control->parts[ITEM_PART_PREVIOUS_PAGE]->handler = 0;
        control->edge_flags |= SHOP_PAGE_IS_FIRST;
    }

    range_state = control->owner;
    if (range_state->groups[ITEM_MOVE_MENU_STORAGE].current < range_state->groups[ITEM_MOVE_MENU_STORAGE].last) {
        control->edge_flags = control->edge_flags & ~SHOP_PAGE_IS_LAST;
        control->parts[ITEM_PART_NEXT_PAGE]->handler = menu_right_marker_commands;
    } else {
        control->edge_flags |= SHOP_PAGE_IS_LAST;
        control->parts[ITEM_PART_NEXT_PAGE]->handler = 0;
    }
}
