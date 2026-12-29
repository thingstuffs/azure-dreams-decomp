#include "common.h"
#include "shared/item_menu.h"
#include "town/shop/item.h"
#include "town/shop/item_menu_scene_state_data.h"



/* Save the selected item for phase 7 and return request code 1. */
s32 set_item_menu_state_seven(struct DungeonItemEntry *item) {
    item_menu_scene_state.item = item;
    item_menu_scene_state.phase = 7;
    return ITEM_REQUEST_RELEASE_CHILD;
}
