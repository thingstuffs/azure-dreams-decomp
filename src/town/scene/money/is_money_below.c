#include "common.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"
#include "town/scene/money.h"



/* Returns whether the stored value is below the threshold. */
s32 is_money_below(s32 threshold) {
    return town_scene_root->town_state->town_money < threshold;
}
