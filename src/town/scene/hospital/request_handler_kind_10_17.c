#include "shared/item_ids.h"
#include "shared/town_building_ids.h"
#include "common.h"
#include "shared/record_ptrs.h"
#include "town/scene.h"
#include "shared/town_root.h"
#include "town/scene/service/price_threshold_data.h"
#include "shared/dungeon_item_entries.h"


/* Asks the town service for the hospital building's price, keeps it in scene_item_price and returns it to
 * the script. */
s32 query_scene_item_buy_price(void)
{
    DungeonItemEntry building;

    building.kind = ITEM_KIND_BUILDING;
    building.subtype = TOWN_BUILDING_HOSPITAL;
    building.amount = 0;
    building.flags = 0;
    return scene_item_price[0] = town_scene_root->services->get_item_buy_money(&building);
}

