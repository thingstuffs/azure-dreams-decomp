#include "common.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"
#include "town/scene/money.h"



/* Returns whether the current record's value at offset 0x2D5C is at least 100. */
s32 has_money_at_least_100(void) {
    return town_scene_root->town_state->town_money >= 0x64U;
}
