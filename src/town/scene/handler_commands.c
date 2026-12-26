/* Handler state and command requests */
#include "shared/item_ids.h"
#include "shared/town_building_ids.h"
#include "town/scene.h"
#include "town/scene/service/selected_building_data.h"

/* Private declarations retained from the member sources. */
/* Handler state and command requests */

#include "common.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"
#include "town/data.h"

/* Chooses building 9 for the carpenter, asks the town service for its price and keeps the price. */
s32 select_carpenter_building_and_query_price(void) {
    DungeonItemEntry callback_args = { 9, 0x17, 0, 0 };
    TownResourceContext *context;
    TownServiceTable *callback_table;

    context = town_scene_root;
    callback_table = context->services;
    carpenter_selected_building_id = TOWN_BUILDING_ARCADE;
    return scene_command_result = callback_table->get_item_buy_money(&callback_args);
}

/* Submit the global value and command 0x17, and save the callback result. */
s32 request_handler_command_17(void) {
    s8 command_args[2];
    void *state_word = &carpenter_selected_building_id;
    u8 *state_byte = state_word;

    command_args[1] = ITEM_KIND_BUILDING;
    command_args[0] = *state_byte;
    return scene_command_result = town_scene_root->services->get_item_buy_money(command_args);
}
