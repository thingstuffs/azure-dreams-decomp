#include "common.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"
#include "shared/town_pointees.h"
#include "town/scene.h"


/* Set the scene position to X 0x560, Y 0x3E0. */
void set_scene_xy_to_fixed_far_spot(void) {
    town_scene_root->position->variables[TOWN_VAR_X] = 0x560;
    town_scene_root->position->variables[TOWN_VAR_Y] = 0x3E0;
}
