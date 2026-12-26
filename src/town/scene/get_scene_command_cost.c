/* Submits a two-byte scene command and compares a stored value with the returned threshold. */
#include "shared/item_ids.h"
#include "shared/town_building_ids.h"
#include "town/scene/get_scene_command_cost.h"
#include "town/scene.h"


u32 get_scene_command_cost(s32 unused_query, s32 unused_param) {
    s8 command[2];

    command[1] = ITEM_KIND_BUILDING;
    command[0] = TOWN_BUILDING_CIRCUIT;
    return town_scene_root->services->get_item_buy_money(command);
}

s32 can_afford_scene_command(s32 query_input, s32 query_param) {
    return town_scene_root->town_state->town_money >= get_scene_command_cost(query_input, query_param);
}
