/* Cache scaled service result. */
#include "town/scene/service/cache_scaled_service_result_g00738.h"
#include "town/scene/service.h"
#include "shared/item_ids.h"
#include "town/shop/object.h"

/* Call the callback with fixed arguments and cache three quarters of its result. */
u32 invoke_state_callback(void) {
    s8 callback_args[4];
    u32 scaled_result;

    callback_args[1] = ITEM_KIND_HERB;
    callback_args[0] = ITEM_MEDICINAL_HERB;
    callback_args[2] = 0;
    callback_args[3] = 0;
    scaled_result = (u32) (town_scene_root->services->get_item_buy_money(callback_args) * 3) >> 2;
    scene_item_price_threshold[0] = scaled_result;
    return scaled_result;
}

/* Append one herb to the town item list. */
void give_herb_item(void) {
    DungeonItemEntry request;

    request.kind = ITEM_KIND_HERB;
    request.subtype = ITEM_MEDICINAL_HERB;
    request.amount = 0;
    request.flags = 0;
    append_town_item(&request);
}
