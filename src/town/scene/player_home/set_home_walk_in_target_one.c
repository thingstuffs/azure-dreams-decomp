#include "shared/town_pointees.h"
#include "common.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"
#include "town/scene.h"



/* Sets up the home walk-in target: script variable 0 is 1, position X 11 and Y 3. */
void set_home_walk_in_target_one(void) {
    s32 *script_var_0 = &town_scene_root->position->script_var_0;

    *script_var_0 = 1;
    town_scene_root->position->x = 11;
    town_scene_root->position->y = 3;
}
