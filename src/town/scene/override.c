#include "shared/item_ids.h"
#include "shared/town_building_ids.h"
#include "town/data.h"
#include "common.h"
#include "shared/record_ptrs.h"
#include "town/scene.h"
#include "shared/town_root.h"



/* Pass the byte pair 0x12, 0x17 to the town callback and store its result. */
s32 store_scene_service_response(void) {
    s8 callback_args[2];

    callback_args[1] = ITEM_KIND_BUILDING;
    callback_args[0] = TOWN_BUILDING_TEMPLE;
    return scene_item_buy_price = town_scene_root->services->get_item_buy_money(callback_args);
}
