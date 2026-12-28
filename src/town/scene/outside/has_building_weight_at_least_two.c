#include "common.h"
#include "town/player.h"
#include "town/scene.h"

/* Returns whether sum_enabled_building_weights reports a value of at least two. */
s32 has_building_weight_at_least_two(void) {
    return sum_enabled_building_weights() >= 2;
}
