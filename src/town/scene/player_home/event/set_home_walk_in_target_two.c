#include "common.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"
#include "shared/town_pointees.h"
#include "town/scene/event.h"

/* Set the scene position record: state word 1, x = 0x15, y = 8. */
void set_home_walk_in_target_two(void) {
    s32 *script_var_0 = &town_scene_root->position->variables[0];

    *script_var_0 = 1;
    town_scene_root->position->variables[TOWN_VAR_X] = 0x15;
    town_scene_root->position->variables[TOWN_VAR_Y] = 8;
}
