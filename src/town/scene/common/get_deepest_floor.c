#include "common.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"
#include "town/player.h"



/* Returns the deepest tower floor the player has reached. */
s32 get_deepest_floor(void) {
    return town_scene_root->town_state->deepest_floor;
}
