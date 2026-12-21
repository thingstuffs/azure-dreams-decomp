#include "common.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"
#include "town/scene.h"



extern s32 D_80019438;

/* Decrements the current state's counter by D_80019438. */
s32 subtract_scene_cost_from_money(s32 unused_0, s32 unused_1, s32 unused_2, s32 unused_3) {
    TownStateRecord *counter_state;

    counter_state = town_scene_root->town_state;
    counter_state->money = (s32) (((signed int)counter_state->money) - D_80019438);
    return counter_state->money;
}
