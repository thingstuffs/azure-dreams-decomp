#include "common.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"
#include "town/scene/money.h"



/* Return whether town money is below the threshold, compared as unsigned values. */
s32 is_money_below(s32 threshold) {
    return town_scene_root->town_state->town_money < threshold;
}
