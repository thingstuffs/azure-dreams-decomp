#include "common.h"
#include "shared/record_ptrs.h"
#include "town/scene.h"
#include "shared/town_root.h"



/* Pass the byte pair 0x12, 0x17 to the town callback and store its result. */
s32 store_scene_service_response(void) {
    s8 callback_args[2];

    callback_args[1] = 0x17;
    callback_args[0] = 0x12;
    return D_80017788 = town_scene_root->services->get_item_buy_money(callback_args);
}
