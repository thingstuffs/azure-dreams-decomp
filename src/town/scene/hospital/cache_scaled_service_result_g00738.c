/* Cache scaled service result. */
#include "town/scene/service/cache_scaled_service_result_g00738.h"
#include "town/scene/service.h"
#include "shared/item_ids.h"
#include "town/shop/object.h"
#include "shared/dungeon_item_entries.h"

/* Returns three quarters of the Medicinal Herb's buy price and keeps it in scene_item_price. */
u32 cache_three_quarters_medicinal_herb_price(void) {
    DungeonItemEntry herb;
    u32 scaled_result;

    herb.kind = ITEM_KIND_HERB;
    herb.subtype = ITEM_MEDICINAL_HERB;
    herb.amount = 0;
    herb.flags = 0;
    scaled_result = (u32) (town_scene_root->services->get_item_buy_money(&herb) * 3) >> 2;
    scene_item_price[0] = scaled_result;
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
