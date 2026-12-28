#include "common.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"
#include "town/scene/money.h"



s32 has_money_at_least_100(void) {
    return town_scene_root->town_state->town_money >= 0x64U;
}
