#include "shared/item_ids.h"
#include "shared/town_building_ids.h"
#include "town/scene.h"
#include "town/scene/service/selected_building_data.h"

#include "common.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"
#include "town/data.h"
#include "shared/dungeon_item_entries.h"

/* Chooses building 9 for the carpenter, asks the town service for its price and keeps the price. */
s32 select_carpenter_building_and_query_price(void) {
    DungeonItemEntry building_item = { TOWN_BUILDING_ARCADE, ITEM_KIND_BUILDING, 0, 0 };
    TownResourceContext *context;
    TownServiceTable *callback_table;

    context = town_scene_root;
    callback_table = context->services;
    carpenter_selected_building_id = TOWN_BUILDING_ARCADE;
    return carpenter_selected_building_price = callback_table->get_item_buy_money(&building_item);
}

/* Ask the price of the building chosen at the carpenter, save it in carpenter_selected_building_price and return it. */
s32 get_selected_building_price(void) {
    DungeonItemEntry building;
    void *building_id_ptr = &carpenter_selected_building_id;
    u8 *building_id_byte = building_id_ptr;

    building.kind = ITEM_KIND_BUILDING;
    building.subtype = *building_id_byte;
    return carpenter_selected_building_price = town_scene_root->services->get_item_buy_money(&building);
}
