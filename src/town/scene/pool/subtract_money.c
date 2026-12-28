#include "common.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"
#include "town/scene/money.h"



void subtract_money(s32 amount) {
    GameState *record;

    record = town_scene_root->town_state;
    record->town_money -= amount;
}
