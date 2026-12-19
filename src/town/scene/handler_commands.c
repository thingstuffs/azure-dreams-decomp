/* Handler state and command requests
 * Original-file evidence: inferred (adjacency/recipe/locality), inferred-strong - PD:town/ll34_5db800_80016000:80018340, PD:town/ll34_5db800_80016000:800183D0.
 * PD:town/ll34_5db800_80016000:80018340
 * PD:town/ll34_5db800_80016000:800183D0
 */
#include "town/scene.h"
#include "town/scene/service/selected_building_data.h"

/* Private declarations retained from the member sources. */
/* Handler state and command requests */
/* Original-file evidence: inferred (adjacency/recipe/locality), inferred-strong - PD:town/ll34_5db800_80016000:80018340, PD:town/ll34_5db800_80016000:800183D0. */

#include "common.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"
#include "town/data.h"

extern DungeonItemEntry D_80016020;

/* Set the state to 9 and cache the callback result using a copy of the global arguments. */
s32 request_handler_state_9(void) {
    DungeonItemEntry callback_args;
    Rec_D_80016000 *context;
    TownServiceTable *callback_table;

    callback_args = D_80016020;
    context = town_scene_root;
    callback_table = context->services;
    carpenter_selected_building_id = 9;
    return scene_command_result = callback_table->get_item_buy_money(&callback_args);
}

/* Submit the global value and command 0x17, and save the callback result. */
s32 request_handler_command_17(void) {
    s8 command_args[2];
    void *state_word = &carpenter_selected_building_id;
    u8 *state_byte = state_word;

    command_args[1] = 0x17;
    command_args[0] = *state_byte;
    return scene_command_result = town_scene_root->services->get_item_buy_money(command_args);
}
