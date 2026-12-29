#include "common.h"
#include "town/scene/counter_access.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"
#include "town/scene.h"

s16 get_snowball_best_score(void) {
    return town_scene_root->town_state->snowball_best_score;
}
