#include "common.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"
#include "town/scene/money.h"



/* Check whether the stored value meets the minimum. */
s32 has_money_at_least(s32 minimum) {
    return town_scene_root->town_state->town_money >= minimum;
}
