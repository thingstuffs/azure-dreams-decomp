#include "common.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"
#include "town/scene/money.h"



/* Return whether town money is at least the supplied minimum, compared as unsigned values. */
s32 has_money_at_least(s32 minimum) {
    return town_scene_root->town_state->town_money >= minimum;
}
