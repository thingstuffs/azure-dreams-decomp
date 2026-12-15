#include "shared/town_pointees.h"
#include "common.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"
#include "town/scene.h"



/* Initialize the three context fields to 1, 11, and 3. */
void set_home_walk_in_target_one(void) {
    s32 *state = &town_scene_root->position->script_var_0;

    *state = 1;
    town_scene_root->position->x = 11;
    town_scene_root->position->y = 3;
}
