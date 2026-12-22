#include "common.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"
#include "town/scene.h"



/* Returns whether the referenced record's signed value at offset 0x35BE is at least 51. */
s32 is_state_counter_35be_at_least_51(void) {
    return town_scene_root->town_state->tako_best_score >= 0x33;
}
