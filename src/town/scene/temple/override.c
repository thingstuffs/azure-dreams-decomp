#include "shared/item_ids.h"
#include "shared/town_building_ids.h"
#include "town/data.h"
#include "common.h"
#include "shared/record_ptrs.h"
#include "town/scene.h"
#include "shared/town_root.h"
#include "shared/dungeon_item_entries.h"



/* Ask the town service for the temple building's price, keep it in scene_item_buy_price and return it. */
s32 store_temple_buy_price(void) {
    DungeonItemEntry building;

    building.kind = ITEM_KIND_BUILDING;
    building.subtype = TOWN_BUILDING_TEMPLE;
    return scene_item_buy_price = town_scene_root->services->get_item_buy_money(&building);
}
