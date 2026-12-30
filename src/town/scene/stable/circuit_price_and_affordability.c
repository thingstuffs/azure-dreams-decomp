/* Look up the Circuit building's purchase price and check whether the town has at least that much money. */
#include "shared/item_ids.h"
#include "shared/town_building_ids.h"
#include "town/scene/stable/get_scene_command_cost.h"
#include "town/scene.h"
#include "shared/dungeon_item_entries.h"


u32 get_circuit_building_price(s32 unused_query, s32 unused_param) {
    DungeonItemEntry building;

    building.kind = ITEM_KIND_BUILDING;
    building.subtype = TOWN_BUILDING_CIRCUIT;
    return town_scene_root->services->get_item_buy_money(&building);
}

s32 can_afford_circuit_building(s32 query_input, s32 query_param) {
    return town_scene_root->town_state->town_money >= get_circuit_building_price(query_input, query_param);
}
