#include "common.h"
#include "shared/item_menu.h"
#include "town/shop/state.h"
#include "town/shop/item_menu_scene_state_data.h"
#include "town/shop/item.h"



/* Save the selected item for phase 5 and return request code 1. */
s32 set_item_menu_record_state_five(struct DungeonItemEntry *item) {
    item_menu_scene_state.item = item;
    item_menu_scene_state.phase = 5;
    return ITEM_REQUEST_RELEASE_CHILD;
}
