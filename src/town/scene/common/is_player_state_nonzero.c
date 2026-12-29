#include "common.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"
#include "shared/town_pointees.h"
#include "town/scene.h"



/* Returns whether script_var_14 of the scene position is nonzero. */
s32 is_player_state_nonzero(void) {
    return town_scene_root->position->script_var_14 != 0;
}
