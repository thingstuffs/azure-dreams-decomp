#include "common.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"
#include "town/scene.h"
#include "town/scene/money.h"




/* Take the scene cost total from the money and return what is left. */
s32 subtract_scene_cost_from_money(s32 unused_0, s32 unused_1, s32 unused_2, s32 unused_3) {
    GameState *counter_state;

    counter_state = town_scene_root->town_state;
    counter_state->town_money -= scene_shop_price_total;
    return counter_state->town_money;
}
