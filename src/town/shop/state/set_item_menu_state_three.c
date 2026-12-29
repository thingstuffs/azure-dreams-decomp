#include "common.h"
#include "shared/item_menu.h"
#include "town/shop/state.h"
#include "town/shop/item_menu_scene_state_data.h"
#include "town/shop/item.h"



/* Save the selected item for phase 3 and return request code 2. */
s32 set_item_menu_state_three(struct DungeonItemEntry *item) {
    item_menu_scene_state.item = item;
    item_menu_scene_state.phase = 3;
    return ITEM_REQUEST_RELEASE_MENU;
}
